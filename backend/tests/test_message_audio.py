from fastapi.testclient import TestClient

from backend.app import MAX_AUDIO_BYTES, Settings, create_app

DEVICE = {"Authorization": "Bearer device-token-test-123456"}
ADMIN = {"Authorization": "Bearer admin-token-test-1234567"}


def make(tmp_path, speech):
    client = TestClient(create_app(Settings(tmp_path / "m.db", "device-token-test-123456",
                                            "admin-token-test-1234567"), speech=speech))
    client.post("/admin/contacts", headers=ADMIN, json={"id": "me", "oa_uid": "u1"})
    for number in (1, 2):
        client.post("/admin/mock-incoming", headers=ADMIN, json={
            "event_id": f"e{number}", "contact_id": "me", "body": f"Tin số {number}"})
    return client


def get(client, after=0):
    return client.get(f"/v1/inbox/next-audio?after={after}", headers=DEVICE)


def test_messages_are_spoken_in_order_and_leave_the_queue_when_acked(tmp_path):
    spoken = []
    client = make(tmp_path, lambda text: spoken.append(text) or b"\x01\x00" * 8)
    assert client.get("/v1/inbox/next-audio").status_code == 401
    first = get(client)
    assert first.status_code == 200 and first.content == b"\x01\x00" * 8
    assert spoken == ["Tin nhắn từ me. Tin số 1"]
    seq = int(first.headers["x-message-seq"])
    second = get(client, seq)
    assert int(second.headers["x-message-seq"]) > seq
    assert get(client, int(second.headers["x-message-seq"])).status_code == 204
    # Fetching is not reading: only the acknowledgement removes a message.
    assert get(client).headers["x-message-id"] == first.headers["x-message-id"]
    client.post(f"/v1/inbox/{first.headers['x-message-id']}/ack", headers=DEVICE)
    assert get(client).headers["x-message-id"] == second.headers["x-message-id"]


def test_speech_failures_are_reported_without_the_message(tmp_path):
    def broken(text):
        raise RuntimeError(text)
    for number, speech in enumerate((None, broken, lambda text: b"", lambda text: b"x",
                                     lambda text: bytes(MAX_AUDIO_BYTES + 2))):
        folder = tmp_path / str(number)
        folder.mkdir()
        result = get(make(folder, speech))
        assert result.status_code == 503 and "Tin" not in result.text
