"""Mock-only queue worker for local/integration testing."""
import time

from .app import Settings
from .db import initialize
from .provider import MockZaloProvider
from .worker import process_one, recover_inflight


def main() -> None:
    settings = Settings.from_env()
    if len(settings.device_token) < 16 or len(settings.admin_token) < 16:
        raise RuntimeError("backend tokens are required")
    initialize(settings.db_path)
    recover_inflight(settings.db_path)
    provider = MockZaloProvider()
    while True:
        processed = process_one(settings.db_path, provider)
        if processed is None:
            time.sleep(2)


if __name__ == "__main__":
    main()
