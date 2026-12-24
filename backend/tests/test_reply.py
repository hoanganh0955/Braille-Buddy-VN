import json

from fastapi.testclient import TestClient

from backend.app import Settings, create_app
from backend.db import connect
from backend.worker import expire_queued, process_one
from backend.zalo_bot import ZaloBot, ZaloBotProvider

DEVICE = {"Authorization": "Bearer device-token-test-123456"}
ADMIN = {"Authorization": "Bearer admin-token-test-1234567"}


def make(tmp_path, spoken):
    path = tmp_path / "r.db"
    client = TestClient(create_app(Settings(path, "device-token-test-123456", "admin-token-test-1234567"),
                                   speech=lambda text: spoken.append(text) or b"\x01\x00"))
    client.post("/admin/contacts", headers=ADMIN, json={"id": "zalo-1", "oa_uid": "chat-1"})
    client.post("/admin/contacts", headers=ADMIN, json={"id": "blocked", "oa_uid": "chat-2", "enabled": False})
    with connect(path) as db:
        db.execute("UPDATE contacts SET display_name='Lan' WHERE id='zalo-1'")
    return client, path


def test_reply_goes_once_to_the_sender_of_the_message(tmp_path):
    spoken, posted = [], []
    client, path = make(tmp_path, spoken)
    client.post("/admin/mock-incoming", headers=ADMIN,
                json={"event_id": "e1", "contact_id": "zalo-1", "body": "chào"})
    contact = client.get("/v1/inbox/next-audio", headers=DEVICE).headers["x-contact-id"]
    draft = {"contact_id": contact, "body": "xin chao"}
    assert client.post("/v1/speech", headers=DEVICE, json={**draft, "confirm": True}).status_code == 200
    assert spoken[-1].startswith("Gửi tới Lan. Nội dung: xin chao.")
    with connect(path) as db:  # reading back does not queue anything
        assert db.execute("SELECT COUNT(*) FROM messages WHERE direction='OUT'").fetchone()[0] == 0

    def post(url, payload, timeout):
        posted.append(payload)
        return 200, json.dumps({"ok": True, "result": {"message_id": "z1"}}).encode()
    first, again = (client.post("/v1/messages", headers=DEVICE, json={**draft, "idempotency_key": "k1"}).json()
                    for _ in range(2))
    assert first == again and first["status"] == "QUEUED"
    provider = ZaloBotProvider(ZaloBot("t", post))
    assert process_one(path, provider) and process_one(path, provider) is None
    assert posted == [{"chat_id": "chat-1", "text": "xin chao"}]
    assert client.get(f"/v1/messages/{first['message_id']}", headers=DEVICE).json()["status"] == "OA_ACCEPTED"


def test_speech_checks_login_contact_and_text(tmp_path):
    spoken = []
    client, _ = make(tmp_path, spoken)
    body = {"contact_id": "blocked", "body": "a", "confirm": True}
    assert client.post("/v1/speech", json=body).status_code == 401
    assert client.post("/v1/speech", headers=DEVICE, json=body).status_code == 404
    assert client.post("/v1/speech", headers=DEVICE, json={"contact_id": "", "body": "a" * 301}).status_code == 422
    assert spoken == []
    assert client.post("/v1/speech", headers=DEVICE, json={"contact_id": "", "body": "a b"}).status_code == 200
    assert spoken == ["Bản nháp: a b."]


def test_a_leftover_message_is_not_sent_after_a_restart(tmp_path):
    client, path = make(tmp_path, [])
    client.post("/v1/messages", headers=DEVICE, json={
        "idempotency_key": "k", "contact_id": "zalo-1", "body": "cu"})
    assert expire_queued(path) == 1
    assert process_one(path, ZaloBotProvider(ZaloBot("t", lambda *a: 1 / 0))) is None


def test_contacts_are_read_by_name_and_wrap_around(tmp_path):
    spoken = []
    client, path = make(tmp_path, spoken)
    client.post("/admin/contacts", headers=ADMIN, json={"id": "zalo-3", "oa_uid": "chat-3"})
    with connect(path) as db:
        db.execute("UPDATE contacts SET display_name='An' WHERE id='zalo-3'")

    def contact(index):
        return client.get(f"/v1/contacts/speech?index={index}", headers=DEVICE).headers["x-contact-id"]
    assert client.get("/v1/contacts/speech").status_code == 401
    assert [contact(i) for i in (0, 1, 2, -1)] == ["zalo-3", "zalo-1", "zalo-3", "zalo-1"]
    assert spoken[:2] == ["An. Người 1 trên 2.", "Lan. Người 2 trên 2."]
    with connect(path) as db:
        db.execute("UPDATE contacts SET enabled=0")
    assert client.get("/v1/contacts/speech", headers=DEVICE).status_code == 204
