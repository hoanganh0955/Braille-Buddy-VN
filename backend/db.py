"""SQLite persistence for the backend foundation."""
import sqlite3
from contextlib import contextmanager
from pathlib import Path
from typing import Iterator


@contextmanager
def connect(path: Path) -> Iterator[sqlite3.Connection]:
    path.parent.mkdir(parents=True, exist_ok=True)
    db = sqlite3.connect(path, timeout=5, isolation_level=None)
    db.row_factory = sqlite3.Row
    db.execute("PRAGMA foreign_keys=ON")
    db.execute("PRAGMA busy_timeout=5000")
    db.execute("PRAGMA journal_mode=WAL")
    try:
        yield db
        if db.in_transaction:
            db.commit()
    except Exception:
        if db.in_transaction:
            db.rollback()
        raise
    finally:
        db.close()


def initialize(path: Path) -> None:
    with connect(path) as db:
        db.executescript("""
            CREATE TABLE IF NOT EXISTS contacts (
              id TEXT PRIMARY KEY,
              oa_uid TEXT NOT NULL UNIQUE,
              enabled INTEGER NOT NULL CHECK(enabled IN (0,1))
            );
            CREATE TABLE IF NOT EXISTS messages (
              seq INTEGER PRIMARY KEY AUTOINCREMENT,
              id TEXT NOT NULL UNIQUE,
              direction TEXT NOT NULL CHECK(direction IN ('IN','OUT')),
              device_id TEXT NOT NULL,
              contact_id TEXT NOT NULL REFERENCES contacts(id),
              body TEXT NOT NULL,
              status TEXT NOT NULL,
              idempotency_key TEXT,
              event_id TEXT UNIQUE,
              provider_id TEXT,
              acked_at TEXT,
              created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
              UNIQUE(device_id,idempotency_key)
            );
            CREATE TABLE IF NOT EXISTS message_audio (
              message_id TEXT PRIMARY KEY REFERENCES messages(id),
              pcm BLOB NOT NULL
            );
            CREATE TABLE IF NOT EXISTS pending_messages (
              seq INTEGER PRIMARY KEY AUTOINCREMENT,
              contact_id TEXT NOT NULL REFERENCES contacts(id),
              event_id TEXT NOT NULL UNIQUE,
              body TEXT NOT NULL,
              created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
            );
            CREATE INDEX IF NOT EXISTS messages_inbox ON messages(device_id,direction,seq);
            CREATE INDEX IF NOT EXISTS messages_queue ON messages(direction,status,seq);
        """)
        if "display_name" not in {row["name"] for row in db.execute("PRAGMA table_info(contacts)")}:
            db.execute("ALTER TABLE contacts ADD COLUMN display_name TEXT NOT NULL DEFAULT ''")
