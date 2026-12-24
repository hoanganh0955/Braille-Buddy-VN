import json

import pytest

from backend.db import connect, initialize
from backend.provider import ProviderRejected
from backend.zalo_bot import ZaloBot, ZaloBotError, ZaloBotProvider, ingest

TOKEN = "123:secret-token"


def update(text="Xin chào", message_id="m1", chat_type="PRIVATE", event="message.text.received"):
    return {"event_name": event, "message": {
        "message_id": message_id, "date": 1750316131602, "message_type": "CHAT_TEXT",
        "from": {"id": "u1", "display_name": "Mẹ", "is_bot": False},
        "chat": {"id": "u1", "chat_type": chat_type}, "text": text}}


def replying(status, body, calls=None):
    def post(url, payload, timeout):
        if calls is not None:
            calls.append((url, payload))
        return status, body if isinstance(body, bytes) else json.dumps(body).encode()
    return ZaloBot(TOKEN, post)


def test_stranger_is_held_for_approval_then_messages_arrive_once(tmp_path):
    path = tmp_path / "z.db"
    initialize(path)
    assert ingest(path, "device-1", update("bí mật")) == "needs_approval"
    with connect(path) as db:
        assert db.execute("SELECT COUNT(*) FROM messages").fetchone()[0] == 0
        assert tuple(db.execute("SELECT enabled,display_name FROM contacts").fetchone()) == (0, "Mẹ")
        db.execute("UPDATE contacts SET enabled=1")
    assert ingest(path, "device-1", update("Con\nơi", "m2")) == "stored"
    assert ingest(path, "device-1", update("Con\nơi", "m2")) == "duplicate"
    assert ingest(path, "device-1", update(message_id="m3", event="message.image.received")) == "stored"
    assert ingest(path, "device-1", update("a" * 5000, "m4")) == "stored"
    with connect(path) as db:
        rows = [row[0] for row in db.execute("SELECT body FROM messages ORDER BY seq")]
    assert rows[0] == "Con ơi" and "hình ảnh" in rows[1] and len(rows[2]) == 2000


@pytest.mark.parametrize("bad", [{}, {"message": 1}, {"message": {"chat": {}, "from": {}}},
                                 update(chat_type="CHANNEL"), update(message_id="")])
def test_unusable_updates_are_ignored(tmp_path, bad):
    path = tmp_path / "z.db"
    initialize(path)
    assert ingest(path, "device-1", bad) == "ignored"


def test_updates_and_sending_follow_the_documented_api():
    calls = []
    assert replying(200, {"ok": True, "result": update()}, calls).next_update(5)["event_name"]
    assert calls == [(f"https://bot-api.zaloplatforms.com/bot{TOKEN}/getUpdates", {"timeout": "5"})]
    assert replying(408, {"ok": False, "error_code": 408}).next_update() is None
    calls.clear()
    sent = replying(200, {"ok": True, "result": {"message_id": "x9"}}, calls)
    assert ZaloBotProvider(sent).send_text("u1", "Chào") == "x9"
    assert calls[0][1] == {"chat_id": "u1", "text": "Chào"}


def test_refusals_differ_from_unknown_outcomes_and_never_leak_the_token():
    for code in (401, 422, 429):
        with pytest.raises(ProviderRejected) as caught:
            ZaloBotProvider(replying(code, {"ok": False, "error_code": code})).send_text("u1", "x")
        assert TOKEN not in str(caught.value)
    for reply in ((503, b"<html>"), (403, {"ok": False}), (200, b"not json")):
        with pytest.raises(ZaloBotError):
            ZaloBotProvider(replying(*reply)).send_text("u1", "x")

    def broken(url, payload, timeout):
        raise OSError(url)
    with pytest.raises(ZaloBotError) as caught:
        ZaloBot(TOKEN, broken).call("getUpdates", {})
    assert TOKEN not in str(caught.value) and caught.value.__cause__ is None


def test_old_database_gains_the_name_column(tmp_path):
    path = tmp_path / "old.db"
    with connect(path) as db:
        db.execute("CREATE TABLE contacts (id TEXT PRIMARY KEY, oa_uid TEXT NOT NULL UNIQUE,"
                   " enabled INTEGER NOT NULL)")
        db.execute("INSERT INTO contacts VALUES('demo','x',1)")
    initialize(path)
    initialize(path)
    with connect(path) as db:
        assert db.execute("SELECT display_name FROM contacts").fetchone()[0] == ""


def test_voice_notes_play_in_parts_and_are_deleted_when_heard(tmp_path):
    from fastapi.testclient import TestClient
    from backend.app import MAX_AUDIO_BYTES, Settings, create_app
    from backend.zalo_bot import PART_BYTES
    path, fetched, spoken = tmp_path / "v.db", [], []
    device = {"Authorization": "Bearer device-token-test-123456"}
    client = TestClient(create_app(Settings(path, "device-token-test-123456", "admin-token-test-1234567"),
                                   speech=lambda text: spoken.append(text) or b"\x01\x00"))

    def voice(url):
        fetched.append(url)
        return b"\x02\x00" * (PART_BYTES // 2 + 5)

    def note(message_id):
        item = update(message_id=message_id, event="message.voice.received")
        item["message"]["voice_url"] = "https://example.invalid/v"
        return item
    assert ingest(path, "device-1", note("v1"), voice) == "needs_approval" and fetched == []
    with connect(path) as db:
        db.execute("UPDATE contacts SET enabled=1")
    assert ingest(path, "device-1", note("v1"), voice) == "voice_stored"
    assert ingest(path, "device-1", note("v1"), voice) == "duplicate" and len(fetched) == 1
    assert client.get("/v1/inbox/unread-count", headers=device).json() == {"unread": 2}
    first = client.get("/v1/inbox/next-audio", headers=device)
    assert len(first.content) == PART_BYTES + 2 < MAX_AUDIO_BYTES
    assert spoken == ["Tin nhắn thoại từ Mẹ. Phần 1 trên 2."]
    client.post(f"/v1/inbox/{first.headers['x-message-id']}/ack", headers=device)
    second = client.get("/v1/inbox/next-audio", headers=device)
    assert second.content == b"\x01\x00" + b"\x02\x00" * 5
    with connect(path) as db:
        assert db.execute("SELECT COUNT(*) FROM message_audio").fetchone()[0] == 1

    def broken(url):
        raise OSError(url)
    assert ingest(path, "device-1", note("v2"), broken) == "voice_failed"
    with connect(path) as db:
        assert "không tải được" in db.execute("SELECT body FROM messages ORDER BY seq DESC").fetchone()[0]


def test_group_is_one_contact_named_by_the_owner(tmp_path):
    path = tmp_path / "g.db"
    initialize(path)

    def said(who, text, message_id):
        item = update(text, message_id, "GROUP")
        item["message"]["chat"]["id"] = "group-1"
        item["message"]["from"] = {"id": who, "display_name": who, "is_bot": False}
        return ingest(path, "device-1", item)
    assert said("Lan", "bí mật", "g1") == "needs_approval"
    with connect(path) as db:
        contact, name = db.execute("SELECT id,display_name FROM contacts").fetchone()
        assert contact.startswith("zalo-group-") and name == "Nhóm chat"
        db.execute("UPDATE contacts SET enabled=1,display_name='Nhóm gia đình'")
    assert said("Lan", "@Bot chào", "g2") == said("Minh", "ừ", "g3") == "stored"
    with connect(path) as db:
        assert [tuple(r) for r in db.execute("SELECT id,oa_uid,display_name FROM contacts")] == \
            [(contact, "group-1", "Nhóm gia đình")]
        assert [r[0] for r in db.execute("SELECT body FROM messages ORDER BY seq")] == \
            ["Lan nhắn: @Bot chào", "Minh nhắn: ừ"]
