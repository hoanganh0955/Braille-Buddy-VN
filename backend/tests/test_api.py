from fastapi.testclient import TestClient
import pytest

from backend.app import Settings, create_app
from backend.db import connect
from backend.provider import MockZaloProvider
from backend.worker import process_one, recover_inflight

DEVICE = {"Authorization": "Bearer device-token-test-123456"}
ADMIN = {"Authorization": "Bearer admin-token-test-1234567"}


def make_client(tmp_path, provider=None):
    settings = Settings(tmp_path / "messages.db", "device-token-test-123456",
                        "admin-token-test-1234567")
    return TestClient(create_app(settings, provider)), settings


def contact(client):
    result = client.post("/admin/contacts", headers=ADMIN,
                         json={"id": "friend", "oa_uid": "oa-user-1"})
    assert result.status_code == 200


def test_auth_allowlist_idempotency_and_mock_send(tmp_path):
    provider = MockZaloProvider()
    client, _ = make_client(tmp_path, provider)
    assert client.get("/health").json()["provider"] == "MOCK ONLY"
    assert client.post("/v1/messages", json={}).status_code == 401
    payload = {"idempotency_key": "key-0001", "contact_id": "friend", "body": "Xin chào"}
    assert client.post("/v1/messages", headers=DEVICE, json=payload).status_code == 404
    contact(client)
    first = client.post("/v1/messages", headers=DEVICE, json=payload)
    assert first.status_code == 200 and first.json()["status"] == "QUEUED"
    second = client.post("/v1/messages", headers=DEVICE, json=payload)
    assert second.json() == first.json()
    altered = {**payload, "body": "Khác"}
    assert client.post("/v1/messages", headers=DEVICE, json=altered).status_code == 409
    assert client.post("/admin/process-once", headers=DEVICE).status_code == 401
    processed = client.post("/admin/process-once", headers=ADMIN)
    assert processed.json()["provider"] == "MOCK ONLY"
    message_id = first.json()["message_id"]
    status = client.get(f"/v1/messages/{message_id}", headers=DEVICE).json()
    assert status["status"] == "MOCK_ACCEPTED"
    assert provider.sent == [("oa-user-1", "Xin chào")]


def test_mock_incoming_dedup_cursor_and_ack(tmp_path):
    client, _ = make_client(tmp_path)
    contact(client)
    payload = {"event_id": "event-1", "contact_id": "friend", "body": "Chào bạn"}
    first = client.post("/admin/mock-incoming", headers=ADMIN, json=payload)
    duplicate = client.post("/admin/mock-incoming", headers=ADMIN, json=payload)
    assert first.json()["deduplicated"] is False
    assert duplicate.json()["deduplicated"] is True
    assert duplicate.json()["message_id"] == first.json()["message_id"]
    inbox = client.get("/v1/inbox", headers=DEVICE).json()
    assert len(inbox["messages"]) == 1
    assert inbox["messages"][0]["body"] == "Chào bạn"
    assert client.get(f"/v1/inbox?cursor={inbox['cursor']}", headers=DEVICE).json()["messages"] == []
    message_id = first.json()["message_id"]
    for _ in range(2):
        assert client.post(f"/v1/inbox/{message_id}/ack", headers=DEVICE).json()["status"] == "ACKED"
    assert client.post("/webhooks/zalo", json=payload).status_code == 503


def test_unknown_upstream_is_not_retried(tmp_path):
    class TimeoutProvider:
        def send_text(self, oa_uid, text):
            raise TimeoutError("uncertain upstream result")

    client, settings = make_client(tmp_path, TimeoutProvider())
    contact(client)
    first = client.post("/v1/messages", headers=DEVICE,
                        json={"idempotency_key": "key-0002", "contact_id": "friend",
                              "body": "Một tin"}).json()
    process_one(settings.db_path, TimeoutProvider())
    assert client.get(f"/v1/messages/{first['message_id']}", headers=DEVICE).json()["status"] == "UNKNOWN"
    assert process_one(settings.db_path, TimeoutProvider()) is None
    with connect(settings.db_path) as db:
        db.execute("UPDATE messages SET status='SUBMITTING' WHERE id=?", (first["message_id"],))
    assert recover_inflight(settings.db_path) == 1
    assert client.get(f"/v1/messages/{first['message_id']}", headers=DEVICE).json()["status"] == "UNKNOWN"


def test_input_limits_and_missing_tokens(tmp_path):
    client, _ = make_client(tmp_path)
    contact(client)
    result = client.post("/v1/messages", headers=DEVICE,
                         json={"idempotency_key": "key-0003", "contact_id": "friend",
                               "body": "x" * 301})
    assert result.status_code == 422
    assert client.get("/v1/inbox", headers={"Authorization": "Bearer wrong"}).status_code == 401


def test_startup_requires_distinct_configured_tokens(tmp_path):
    for device, admin in (("", "admin-token-test-1234567"),
                          ("same-token-123456", "same-token-123456")):
        with pytest.raises(ValueError):
            create_app(Settings(tmp_path / "invalid.db", device, admin))


def test_disabled_contact_blocks_queue_processing(tmp_path):
    provider = MockZaloProvider()
    client, settings = make_client(tmp_path, provider)
    contact(client)
    item = {"idempotency_key": "key-disabled", "contact_id": "friend", "body": "Xin chao"}
    message_id = client.post("/v1/messages", headers=DEVICE, json=item).json()["message_id"]
    assert client.post("/admin/contacts", headers=ADMIN,
                       json={"id": "friend", "oa_uid": "oa-user-1", "enabled": False}).status_code == 200
    assert process_one(settings.db_path, provider) is None
    assert provider.sent == []
    assert client.get(f"/v1/messages/{message_id}", headers=DEVICE).json()["status"] == "QUEUED"
    assert client.post("/v1/messages", headers=DEVICE,
                       json={**item, "idempotency_key": "key-new"}).status_code == 404


def test_device_contact_list_and_unread_count(tmp_path):
    client, _ = make_client(tmp_path)
    assert client.get("/v1/contacts").status_code == 401
    assert client.get("/v1/inbox/unread-count").status_code == 401
    assert client.get("/v1/contacts?limit=0", headers=DEVICE).status_code == 422
    contact(client)
    assert client.post("/admin/contacts", headers=ADMIN,
                       json={"id": "hidden", "oa_uid": "oa-hidden", "enabled": False}).status_code == 200
    assert client.get("/v1/contacts", headers=DEVICE).json() == {"contacts": [{"id": "friend"}]}
    assert client.get("/v1/inbox/unread-count", headers=DEVICE).json() == {"unread": 0}
    incoming = client.post("/admin/mock-incoming", headers=ADMIN,
                           json={"event_id": "event-unread", "contact_id": "friend", "body": "Chao"})
    assert incoming.status_code == 200
    assert client.get("/v1/inbox/unread-count", headers=DEVICE).json() == {"unread": 1}
    message_id = incoming.json()["message_id"]
    assert client.post(f"/v1/inbox/{message_id}/ack", headers=DEVICE).status_code == 200
    assert client.get("/v1/inbox/unread-count", headers=DEVICE).json() == {"unread": 0}
