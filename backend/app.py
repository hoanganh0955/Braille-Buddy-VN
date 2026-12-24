"""Authenticated device API and explicitly mock-only OA message flow."""
from dataclasses import dataclass
import hmac
import os
from pathlib import Path
import sqlite3
from typing import Callable
import unicodedata
from uuid import uuid4

from fastapi import Depends, FastAPI, Header, HTTPException, Query, Response
from pydantic import BaseModel

from .db import connect, initialize
from .provider import MockZaloProvider, Provider
from .worker import process_one


@dataclass(frozen=True)
class Settings:
    db_path: Path
    device_token: str
    admin_token: str
    device_id: str = "device-1"

    @classmethod
    def from_env(cls) -> "Settings":
        return cls(Path(os.environ.get("BB_DB_PATH", "data/braillebuddy.db")),
                   os.environ.get("BB_DEVICE_TOKEN", ""),
                   os.environ.get("BB_ADMIN_TOKEN", ""),
                   os.environ.get("BB_DEVICE_ID", "device-1"))


class ContactIn(BaseModel):
    id: str
    oa_uid: str
    enabled: bool = True


class OutgoingIn(BaseModel):
    idempotency_key: str
    contact_id: str
    body: str


class SpeechIn(BaseModel):
    contact_id: str
    body: str
    confirm: bool = False


class MockIncomingIn(BaseModel):
    event_id: str
    contact_id: str
    body: str


def checked_text(value: str, *, maximum: int = 300) -> str:
    normalized = unicodedata.normalize("NFC", value)
    if not 1 <= len(normalized) <= maximum or any(
            ord(char) < 32 and char not in "\n\t" for char in normalized):
        raise HTTPException(422, "invalid text length or control character")
    return normalized


def checked_id(value: str) -> str:
    if not 1 <= len(value) <= 100 or not all(
            char.isascii() and (char.isalnum() or char in "-_.") for char in value):
        raise HTTPException(422, "invalid identifier")
    return value


MAX_SPOKEN = 600  # characters; keeps the speech below the audio limit
MAX_AUDIO_BYTES = 1_920_000  # 60 s of 16 kHz mono PCM16; the device limit


def create_app(settings: Settings, provider: Provider | None = None,
               speech: Callable[[str], bytes] | None = None) -> FastAPI:
    """speech turns text into 16 kHz mono PCM16; without it messages stay silent."""
    if len(settings.device_token) < 16 or len(settings.admin_token) < 16:
        raise ValueError("device/admin tokens must be configured and at least 16 chars")
    if hmac.compare_digest(settings.device_token, settings.admin_token):
        raise ValueError("device and admin tokens must differ")
    initialize(settings.db_path)
    provider = provider or MockZaloProvider()
    app = FastAPI(title="BrailleBuddy VN backend foundation")

    def require_device(authorization: str | None = Header(default=None)) -> None:
        expected = f"Bearer {settings.device_token}"
        if not hmac.compare_digest(authorization or "", expected):
            raise HTTPException(401, "unauthorized")

    def require_admin(authorization: str | None = Header(default=None)) -> None:
        expected = f"Bearer {settings.admin_token}"
        if not hmac.compare_digest(authorization or "", expected):
            raise HTTPException(401, "unauthorized")

    def spoken(text: str, headers: dict[str, str] | None = None) -> Response:
        if speech is None:
            raise HTTPException(503, "speech is not configured")
        try:
            pcm = speech(text)
        except Exception:  # never echo provider errors: they may quote the text
            raise HTTPException(503, "speech failed") from None
        if not pcm or len(pcm) % 2 or len(pcm) > MAX_AUDIO_BYTES:
            raise HTTPException(503, "speech has an unsupported length")
        return Response(pcm, media_type="application/octet-stream",
                        headers={"Cache-Control": "no-store", **(headers or {})})

    @app.get("/health")
    def health() -> dict:
        return {"status": "ok", "provider": "MOCK ONLY"}

    @app.post("/admin/contacts", dependencies=[Depends(require_admin)])
    def upsert_contact(item: ContactIn) -> dict:
        contact_id, uid = checked_id(item.id), checked_id(item.oa_uid)
        try:
            with connect(settings.db_path) as db:
                db.execute("""INSERT INTO contacts(id,oa_uid,enabled) VALUES(?,?,?)
                    ON CONFLICT(id) DO UPDATE SET oa_uid=excluded.oa_uid,
                    enabled=excluded.enabled""",
                           (contact_id, uid, int(item.enabled)))
        except sqlite3.IntegrityError:
            raise HTTPException(409, "OA UID already mapped") from None
        return {"id": contact_id, "enabled": item.enabled}

    @app.get("/v1/contacts", dependencies=[Depends(require_device)])
    def list_contacts(limit: int = Query(default=20, ge=1, le=50)) -> dict:
        with connect(settings.db_path) as db:
            rows = db.execute("""SELECT id FROM contacts WHERE enabled=1
                ORDER BY id LIMIT ?""", (limit,)).fetchall()
        return {"contacts": [{"id": row["id"]} for row in rows]}

    @app.get("/v1/contacts/speech", dependencies=[Depends(require_device)])
    def contact_speech(index: int = Query(default=0, ge=-40000, le=40000), hint: bool = False) -> Response:
        """Read one allowed contact's name; the list wraps around at both ends."""
        with connect(settings.db_path) as db:
            rows = db.execute("""SELECT id,COALESCE(NULLIF(display_name,''),id) AS name
                FROM contacts WHERE enabled=1 ORDER BY name,id""").fetchall()
        if not rows:
            return Response(status_code=204)
        position = index % len(rows)
        text = f"{rows[position]['name']}. Người {position + 1} trên {len(rows)}."
        if hint:
            text = (f"Chọn người nhận. {text} Bấm nút Gửi để chọn. "
                    "Bấm nút Học để nghe người kế tiếp.")
        return spoken(text, {"X-Contact-Id": rows[position]["id"]})

    @app.get("/v1/inbox/unread-count", dependencies=[Depends(require_device)])
    def unread_count() -> dict:
        with connect(settings.db_path) as db:
            count = db.execute("""SELECT COUNT(*) FROM messages WHERE
                device_id=? AND direction='IN' AND status='UNREAD'""",
                               (settings.device_id,)).fetchone()[0]
        return {"unread": count}

    @app.post("/v1/messages", dependencies=[Depends(require_device)])
    def create_outgoing(item: OutgoingIn) -> dict:
        key = checked_id(item.idempotency_key)
        contact_id = checked_id(item.contact_id)
        body = checked_text(item.body)
        with connect(settings.db_path) as db:
            db.execute("BEGIN IMMEDIATE")
            prior = db.execute("""SELECT id,contact_id,body,status FROM messages
                WHERE device_id=? AND idempotency_key=?""",
                               (settings.device_id, key)).fetchone()
            if prior:
                db.execute("COMMIT")
                if prior["contact_id"] != contact_id or prior["body"] != body:
                    raise HTTPException(409, "idempotency key reused with different message")
                return {"message_id": prior["id"], "status": prior["status"]}
            contact = db.execute("SELECT enabled FROM contacts WHERE id=?",
                                 (contact_id,)).fetchone()
            if not contact or not contact["enabled"]:
                db.execute("ROLLBACK")
                raise HTTPException(404, "contact not allowed")
            message_id = uuid4().hex
            db.execute("""INSERT INTO messages
                (id,direction,device_id,contact_id,body,status,idempotency_key)
                VALUES(?,'OUT',?,?,?,'QUEUED',?)""",
                       (message_id, settings.device_id, contact_id, body, key))
            db.execute("COMMIT")
        return {"message_id": message_id, "status": "QUEUED"}

    @app.get("/v1/messages/{message_id}", dependencies=[Depends(require_device)])
    def outgoing_status(message_id: str) -> dict:
        with connect(settings.db_path) as db:
            row = db.execute("""SELECT id,status FROM messages WHERE id=? AND
                device_id=? AND direction='OUT'""", (message_id, settings.device_id)).fetchone()
        if not row:
            raise HTTPException(404, "message not found")
        return {"message_id": row["id"], "status": row["status"]}

    @app.get("/v1/inbox", dependencies=[Depends(require_device)])
    def inbox(cursor: int = Query(default=0, ge=0), limit: int = Query(default=20, ge=1, le=50)) -> dict:
        with connect(settings.db_path) as db:
            rows = db.execute("""SELECT seq,id,contact_id,body,status FROM messages
                WHERE device_id=? AND direction='IN' AND seq>? ORDER BY seq LIMIT ?""",
                              (settings.device_id, cursor, limit)).fetchall()
        return {"messages": [dict(row) for row in rows],
                "cursor": rows[-1]["seq"] if rows else cursor}

    @app.get("/v1/inbox/next-audio", dependencies=[Depends(require_device)])
    def next_audio(after: int = Query(default=0, ge=0)) -> Response:
        with connect(settings.db_path) as db:
            row = db.execute("""SELECT m.seq,m.id,m.body,m.contact_id,
                COALESCE(NULLIF(c.display_name,''),c.id) AS sender,a.pcm
                FROM messages m JOIN contacts c ON c.id=m.contact_id
                LEFT JOIN message_audio a ON a.message_id=m.id
                WHERE m.device_id=? AND m.direction='IN' AND m.status='UNREAD' AND m.seq>?
                ORDER BY m.seq LIMIT 1""", (settings.device_id, after)).fetchone()
        if not row:
            return Response(status_code=204)
        if speech is None:
            raise HTTPException(503, "speech is not configured")
        try:
            body = row["body"]
            if len(body) > MAX_SPOKEN:
                body = body[:MAX_SPOKEN] + ". Tin còn dài, phần sau không được đọc."
            if row["pcm"]:  # a voice note: the sender's own voice after a short introduction
                pcm = speech(f"Tin nhắn thoại từ {row['sender']}. {body}") + row["pcm"]
            else:
                pcm = speech(f"Tin nhắn từ {row['sender']}. {body}")
        except Exception:  # never echo provider errors: they may quote the message
            raise HTTPException(503, "speech failed") from None
        if not pcm or len(pcm) % 2 or len(pcm) > MAX_AUDIO_BYTES:
            raise HTTPException(503, "speech has an unsupported length")
        return Response(pcm, media_type="application/octet-stream", headers={
            "X-Message-Id": row["id"], "X-Message-Seq": str(row["seq"]),
            "X-Contact-Id": row["contact_id"],
            "Cache-Control": "no-store"})

    @app.post("/v1/speech", dependencies=[Depends(require_device)])
    def draft_speech(item: SpeechIn) -> Response:
        """Read a draft back. Nothing is stored or sent to the contact."""
        text = f"Bản nháp: {checked_text(item.body)}."
        if item.confirm:
            with connect(settings.db_path) as db:
                row = db.execute("""SELECT COALESCE(NULLIF(display_name,''),id) FROM contacts
                    WHERE id=? AND enabled=1""", (checked_id(item.contact_id),)).fetchone()
            if not row:
                raise HTTPException(404, "contact not allowed")
            text = (f"Gửi tới {row[0]}. Nội dung: {item.body}. "
                    "Bấm nút Gửi để gửi. Giữ nút Luyện tập để hủy.")
        return spoken(text)

    @app.post("/v1/inbox/{message_id}/ack", dependencies=[Depends(require_device)])
    def ack(message_id: str) -> dict:
        with connect(settings.db_path) as db:
            row = db.execute("""SELECT id FROM messages WHERE id=? AND
                device_id=? AND direction='IN'""", (message_id, settings.device_id)).fetchone()
            if not row:
                raise HTTPException(404, "message not found")
            db.execute("UPDATE messages SET acked_at=COALESCE(acked_at,CURRENT_TIMESTAMP),"
                       "status='ACKED' WHERE id=?", (message_id,))
            db.execute("DELETE FROM message_audio WHERE message_id=?", (message_id,))
        return {"message_id": message_id, "status": "ACKED"}

    @app.post("/admin/mock-incoming", dependencies=[Depends(require_admin)])
    def mock_incoming(item: MockIncomingIn) -> dict:
        event_id, contact_id = checked_id(item.event_id), checked_id(item.contact_id)
        body = checked_text(item.body)
        with connect(settings.db_path) as db:
            db.execute("BEGIN IMMEDIATE")
            contact = db.execute("SELECT enabled FROM contacts WHERE id=?",
                                 (contact_id,)).fetchone()
            if not contact or not contact["enabled"]:
                db.execute("ROLLBACK")
                raise HTTPException(404, "contact not allowed")
            prior = db.execute("SELECT id,body,contact_id FROM messages WHERE event_id=?",
                               (event_id,)).fetchone()
            if prior:
                db.execute("COMMIT")
                if prior["body"] != body or prior["contact_id"] != contact_id:
                    raise HTTPException(409, "event ID collision")
                return {"message_id": prior["id"], "deduplicated": True}
            message_id = uuid4().hex
            db.execute("""INSERT INTO messages
                (id,direction,device_id,contact_id,body,status,event_id)
                VALUES(?,'IN',?,?,?,'UNREAD',?)""",
                       (message_id, settings.device_id, contact_id, body, event_id))
            db.execute("COMMIT")
        return {"message_id": message_id, "deduplicated": False}

    @app.post("/admin/process-once", dependencies=[Depends(require_admin)])
    def process_mock_queue() -> dict:
        message_id = process_one(settings.db_path, provider)
        return {"message_id": message_id, "provider": "MOCK ONLY"}

    @app.post("/webhooks/zalo")
    def unavailable_zalo_webhook() -> None:
        raise HTTPException(503, "Zalo webhook validation is not configured")

    return app
