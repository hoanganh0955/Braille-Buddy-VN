"""Zalo OA provider boundary. Only the mock is implemented so far."""
from typing import Protocol
from uuid import uuid4


class Provider(Protocol):
    def send_text(self, oa_uid: str, text: str) -> str:
        """Return upstream acceptance ID, not delivery/read confirmation."""


class ProviderRejected(Exception):
    """Definitive rejection before a message can be accepted upstream."""


class MockZaloProvider:
    """Local test provider; its result is never evidence of Zalo delivery."""

    def __init__(self) -> None:
        self.sent: list[tuple[str, str]] = []

    def send_text(self, oa_uid: str, text: str) -> str:
        self.sent.append((oa_uid, text))
        return f"mock-{uuid4().hex}"
