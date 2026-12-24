"""Zalo Bot Platform adapter (https://bot.zaloplatforms.com/docs/, read 2026-12-23).

The bot token is part of the request URL, so no exception, log line or return value
here may contain a URL or an upstream error text.
"""
import hashlib
import json
from pathlib import Path
import sqlite3
from typing import Callable
import unicodedata
import urllib.error
import urllib.request

from .db import connect
from .provider import ProviderRejected

API = "https://bot-api.zaloplatforms.com"
MAX_BODY = 2000
# Codes documented as definite refusals. 403 is documented as an internal error, so
# like timeouts and 5xx its outcome is unknown and must not be retried blindly.
REJECTED = {400, 401, 404, 410, 422, 423, 429}
NOT_TEXT = "Đã gửi một nội dung không phải chữ."
OTHER_KINDS = {
    "message.image.received": "Đã gửi một hình ảnh.",
    "message.sticker.received": "Đã gửi một nhãn dán.",
    "message.file.received": "Đã gửi một tệp.",
    "message.link.received": "Đã gửi một đường dẫn.",
    "message.voice.received": "Đã gửi một tin thoại nhưng không tải được. Hãy nhờ người gửi nhắn bằng chữ.",
    "message.unsupported.received": "Đã gửi một nội dung mà Zalo không cho bot đọc.",
}
GROUP_PREFIX = "zalo-group-"  # a reply to such a contact is seen by the whole group
PART_BYTES = 45 * 32000  # 45 s of 16 kHz mono PCM16; with the introduction below 60 s
MAX_PARTS = 8
MAX_PENDING = 3  # latest messages kept per contact that waits for approval
PENDING_DAYS = 7
PENDING_VOICE = "Đã gửi một tin thoại trước khi được duyệt. Hãy nhờ người gửi gửi lại."


class ZaloBotError(Exception):
    def __init__(self, code: int) -> None:
        super().__init__(f"Zalo Bot error {code}")
        self.code = code


def _post(url: str, payload: dict, timeout: float) -> tuple[int, bytes]:
    request = urllib.request.Request(url, json.dumps(payload).encode(),
                                     {"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(request, timeout=timeout) as response:
            return response.status, response.read(65536)
    except urllib.error.HTTPError as error:
        return error.code, error.read(65536)


class ZaloBot:
    def __init__(self, token: str, post: Callable[[str, dict, float], tuple[int, bytes]] = _post) -> None:
        self._token, self._post = token, post

    def call(self, method: str, payload: dict, timeout: float = 15) -> dict:
        try:
            status, body = self._post(f"{API}/bot{self._token}/{method}", payload, timeout)
        except TimeoutError:
            raise ZaloBotError(408) from None
        except Exception:
            raise ZaloBotError(0) from None
        try:
            data = json.loads(body)
        except ValueError:
            raise ZaloBotError(status if status != 200 else 0) from None
        if not isinstance(data, dict) or data.get("ok") is not True:
            code = data.get("error_code", status) if isinstance(data, dict) else 0
            raise ZaloBotError(code if isinstance(code, int) else 0)
        result = data.get("result")
        return result if isinstance(result, dict) else {}

    def next_update(self, wait_seconds: int = 25) -> dict | None:
        try:
            return self.call("getUpdates", {"timeout": str(wait_seconds)}, wait_seconds + 10) or None
        except ZaloBotError as error:
            if error.code == 408:  # documented: no new event before the timeout
                return None
            raise


class ZaloBotProvider:
    def __init__(self, bot: ZaloBot) -> None:
        self.bot = bot

    def send_text(self, oa_uid: str, text: str) -> str:
        try:
            result = self.bot.call("sendMessage", {"chat_id": oa_uid, "text": text})
        except ZaloBotError as error:
            if error.code in REJECTED:
                raise ProviderRejected(str(error)) from None
            raise
        return str(result["message_id"])


def _clean(value: object, maximum: int) -> str:
    text = unicodedata.normalize("NFC", value if isinstance(value, str) else "")
    return "".join(c if ord(c) >= 32 else " " for c in text).strip()[:maximum]


def contact_id_for(chat: dict) -> str:
    prefix = GROUP_PREFIX if chat["chat_type"] == "GROUP" else "zalo-"
    return prefix + hashlib.sha256(chat["id"].encode()).hexdigest()[:12]


def purge_pending(path: Path) -> None:
    with connect(path) as db:
        db.execute("DELETE FROM pending_messages WHERE created_at<=datetime('now',?)",
                   (f"-{PENDING_DAYS} days",))


def approve(path: Path, device_id: str, contact_id: str, name: str | None = None) -> int | None:
    """Allow a contact and deliver what it wrote while waiting; None if unknown."""
    purge_pending(path)
    with connect(path) as db:
        db.execute("BEGIN IMMEDIATE")
        if not db.execute("UPDATE contacts SET enabled=1 WHERE id=?", (contact_id,)).rowcount:
            return None
        if name:
            db.execute("UPDATE contacts SET display_name=? WHERE id=?", (name, contact_id))
        rows = db.execute("SELECT event_id,body FROM pending_messages WHERE contact_id=? ORDER BY seq",
                          (contact_id,)).fetchall()
        for row in rows:
            db.execute("""INSERT OR IGNORE INTO messages
                (id,direction,device_id,contact_id,body,status,event_id)
                VALUES(?,'IN',?,?,?,'UNREAD',?)""",
                       (hashlib.sha256(row["event_id"].encode()).hexdigest()[:32], device_id,
                        contact_id, row["body"], row["event_id"]))
        db.execute("DELETE FROM pending_messages WHERE contact_id=?", (contact_id,))
    return len(rows)


def ingest(path: Path, device_id: str, update: dict,
           voice: Callable[[str], bytes] | None = None) -> str:
    """Store one update; return what happened, without any private content.

    voice downloads a voice note and returns PCM16. Long notes become several
    messages, because the device holds at most 60 s at a time.

    A stranger can write to a bot. They become a disabled contact, and their latest
    texts wait on this PC for the owner to review: nothing reaches the device or the
    speech service, and no attachment is downloaded, before approval.
    """
    message = update.get("message")
    if not isinstance(message, dict):
        return "ignored"
    chat, sender = message.get("chat"), message.get("from")
    if not isinstance(chat, dict) or not isinstance(sender, dict) or \
            chat.get("chat_type") not in ("PRIVATE", "GROUP") or sender.get("is_bot"):
        return "ignored"
    chat_id, message_id = chat.get("id"), message.get("message_id")
    if not all(isinstance(v, str) and 0 < len(v) <= 100 for v in (chat_id, message_id)):
        return "ignored"
    # Zalo passes on only group messages that mention the bot or answer it, and it
    # gives no group name, so the owner names the group when allowing it.
    group = chat["chat_type"] == "GROUP"
    contact_id = contact_id_for(chat)
    writer = _clean(sender.get("display_name"), 60)
    name = "Nhóm chat" if group else writer
    event = update.get("event_name")
    if event == "message.text.received":
        body = _clean(message.get("text"), MAX_BODY) or NOT_TEXT
    else:
        body = OTHER_KINDS.get(event, NOT_TEXT) if isinstance(event, str) else NOT_TEXT
        caption = _clean(message.get("caption"), MAX_BODY - 100)
        if caption and event in ("message.image.received", "message.link.received"):
            body += f" Kèm lời nhắn: {caption}"
    with connect(path) as db:
        db.execute("BEGIN IMMEDIATE")  # approval must not slip in before the text is held
        db.execute("""INSERT INTO contacts(id,oa_uid,enabled,display_name) VALUES(?,?,0,?)
            ON CONFLICT(id) DO UPDATE SET display_name=
                CASE WHEN ? THEN display_name ELSE excluded.display_name END""",
                   (contact_id, chat_id, name, group))
        if not db.execute("SELECT enabled FROM contacts WHERE id=?", (contact_id,)).fetchone()[0]:
            held = PENDING_VOICE if event == "message.voice.received" else body
            if group:
                held = f"{writer or 'Một thành viên'} nhắn: {held}"
            db.execute("INSERT OR IGNORE INTO pending_messages(contact_id,event_id,body) VALUES(?,?,?)",
                       (contact_id, "zalo-" + message_id, held))
            db.execute("""DELETE FROM pending_messages WHERE contact_id=? AND seq NOT IN
                (SELECT seq FROM pending_messages WHERE contact_id=? ORDER BY seq DESC LIMIT ?)""",
                       (contact_id, contact_id, MAX_PENDING))
            return "needs_approval"
        if db.execute("SELECT 1 FROM messages WHERE event_id=?", ("zalo-" + message_id,)).fetchone():
            return "duplicate"
    parts: list[tuple[str, bytes | None]] = [(body, None)]
    url, result = message.get("voice_url"), "stored"
    if event == "message.voice.received":
        result = "voice_failed"
        if voice and isinstance(url, str):
            try:
                pcm = voice(url)
            except Exception:  # the message must arrive even if its sound does not
                pcm = b""
            chunks = [pcm[n:n + PART_BYTES] for n in range(0, len(pcm), PART_BYTES)]
            if chunks:
                shown = chunks[:MAX_PARTS]
                parts = [(f"Phần {n} trên {len(shown)}." if len(shown) > 1 else "", chunk)
                         for n, chunk in enumerate(shown, 1)]
                if len(chunks) > MAX_PARTS:
                    parts.append(("Tin thoại còn dài, phần sau không được phát.", None))
                result = "voice_stored"
    if group:
        parts = [(f"{writer or 'Một thành viên'} nhắn: {text}", chunk) for text, chunk in parts]
    try:
        with connect(path) as db:
            db.execute("BEGIN IMMEDIATE")
            for number, (text, chunk) in enumerate(parts):
                suffix = f"-{number}" if number else ""
                row_id = hashlib.sha256(b"zalo" + (message_id + suffix).encode()).hexdigest()[:32]
                db.execute("""INSERT INTO messages
                    (id,direction,device_id,contact_id,body,status,event_id)
                    VALUES(?,'IN',?,?,?,'UNREAD',?)""",
                           (row_id, device_id, contact_id, text, "zalo-" + message_id + suffix))
                if chunk:
                    db.execute("INSERT INTO message_audio(message_id,pcm) VALUES(?,?)", (row_id, chunk))
    except sqlite3.IntegrityError:
        return "duplicate"
    return result
