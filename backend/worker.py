"""Durable mock send queue. Unknown upstream outcomes are not retried."""
from pathlib import Path

from .db import connect
from .provider import MockZaloProvider, Provider, ProviderRejected


def recover_inflight(path: Path) -> int:
    """Call once before starting a worker after process restart."""
    with connect(path) as db:
        result = db.execute("UPDATE messages SET status='UNKNOWN' "
                            "WHERE direction='OUT' AND status='SUBMITTING'")
        return result.rowcount


def expire_queued(path: Path) -> int:
    """Call once at start: a message left over from an earlier run must not go out
    long after the user confirmed it."""
    with connect(path) as db:
        return db.execute("UPDATE messages SET status='FAILED' "
                          "WHERE direction='OUT' AND status='QUEUED'").rowcount


def process_one(path: Path, provider: Provider) -> str | None:
    with connect(path) as db:
        db.execute("BEGIN IMMEDIATE")
        row = db.execute("""
            SELECT m.id,m.body,c.oa_uid FROM messages m
            JOIN contacts c ON c.id=m.contact_id
            WHERE m.direction='OUT' AND m.status='QUEUED' AND c.enabled=1
            ORDER BY m.seq LIMIT 1
        """).fetchone()
        if row is None:
            db.execute("COMMIT")
            return None
        db.execute("UPDATE messages SET status='SUBMITTING' WHERE id=?", (row["id"],))
        db.execute("COMMIT")
    try:
        provider_id = provider.send_text(row["oa_uid"], row["body"])
        status = "MOCK_ACCEPTED" if isinstance(provider, MockZaloProvider) else "OA_ACCEPTED"
    except ProviderRejected:
        provider_id = None
        status = "FAILED"
    except Exception:
        provider_id = None
        status = "UNKNOWN"
    with connect(path) as db:
        db.execute("UPDATE messages SET status=?,provider_id=? WHERE id=? "
                   "AND status='SUBMITTING'", (status, provider_id, row["id"]))
    return row["id"]
