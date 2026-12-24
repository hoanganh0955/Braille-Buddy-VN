"""Home-network HTTPS trial of the mock backend. Never sends a real Zalo message.

  uv run --no-project --python 3.13 --with fastapi --with uvicorn --with cryptography --with gTTS==2.5.4 python tools/lan_backend.py init
  ... python tools/lan_backend.py serve            (Ctrl+C to stop)
  ... python tools/lan_backend.py message "Xin chao"
Keys, tokens and the database stay in LocalAppData, outside the OneDrive project.
"""
import argparse
import ipaddress
import json
import os
import secrets
import shutil
import socket
import ssl
import subprocess
import sys
import urllib.request
from datetime import datetime, timedelta, timezone
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STATE = Path(os.environ.get("BB_LAN_STATE") or
             Path(os.environ["LOCALAPPDATA"]) / "BrailleBuddyVN/lan-backend")
PORT = 8443


class SameNetworkOnly:
    """Refuse any client outside the PC's own network, whatever the firewall says."""

    def __init__(self, app, network) -> None:
        self.app, self.network = app, network

    async def __call__(self, scope, receive, send) -> None:
        if scope["type"] == "http":
            client = scope.get("client")
            if not client or ipaddress.ip_address(client[0]) not in self.network:
                await send({"type": "http.response.start", "status": 403,
                            "headers": [(b"content-length", b"0")]})
                await send({"type": "http.response.body", "body": b""})
                return
        await self.app(scope, receive, send)


def local_network(address: str) -> ipaddress.IPv4Network:
    return ipaddress.ip_network(f"{address}/24", strict=False)


def lan_address(allow_unusual: bool = False) -> str:
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.connect(("192.0.2.1", 9))  # picks the default route; sends nothing
        address = probe.getsockname()[0]
    if not ipaddress.ip_address(address).is_private and not allow_unusual:
        raise RuntimeError("refusing a non-private address; see --allow-unusual-address")
    return address


def create_certificates(address: str, state: Path) -> None:
    from cryptography import x509
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.asymmetric import ec
    from cryptography.x509.oid import ExtendedKeyUsageOID, NameOID

    now = datetime.now(timezone.utc)

    def build(name, issuer, key, signer, extensions):
        builder = (x509.CertificateBuilder().subject_name(name).issuer_name(issuer)
                   .public_key(key.public_key()).serial_number(x509.random_serial_number())
                   .not_valid_before(now - timedelta(days=1)).not_valid_after(now + timedelta(days=90)))
        extensions = extensions + [
            (x509.SubjectKeyIdentifier.from_public_key(key.public_key()), False),
            (x509.AuthorityKeyIdentifier.from_issuer_public_key(signer.public_key()), False)]
        for extension, critical in extensions:
            builder = builder.add_extension(extension, critical=critical)
        return builder.sign(signer, hashes.SHA256())

    def usage(sign_certs):
        return x509.KeyUsage(digital_signature=not sign_certs, content_commitment=False,
                             key_encipherment=False, data_encipherment=False, key_agreement=False,
                             key_cert_sign=sign_certs, crl_sign=sign_certs,
                             encipher_only=False, decipher_only=False)

    ca_key, key = (ec.generate_private_key(ec.SECP256R1()) for _ in range(2))
    ca_name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, "BrailleBuddy LAN test CA")])
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, address)])
    ca = build(ca_name, ca_name, ca_key, ca_key,
               [(x509.BasicConstraints(ca=True, path_length=0), True), (usage(True), True)])
    leaf = build(name, ca_name, key, ca_key,
                 [(x509.BasicConstraints(ca=False, path_length=None), True), (usage(False), True),
                  (x509.ExtendedKeyUsage([ExtendedKeyUsageOID.SERVER_AUTH]), False),
                  (x509.SubjectAlternativeName([x509.IPAddress(ipaddress.ip_address(address))]), False)])
    pem = serialization.Encoding.PEM
    (state / "ca.pem").write_bytes(ca.public_bytes(pem))
    (state / "server.pem").write_bytes(leaf.public_bytes(pem))
    # The CA key is deliberately not kept: nothing else can be signed with it.
    (state / "server.key").write_bytes(key.private_bytes(
        pem, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))


def initialize(state: Path, address: str) -> None:
    state.mkdir(parents=True, exist_ok=True)
    create_certificates(address, state)
    (state / "admin.json").write_text(json.dumps({"admin_token": secrets.token_urlsafe(32)}), encoding="utf-8")
    (state / "device_profile.json").write_text(json.dumps({
        "kind": "backend", "url": f"https://{address}:{PORT}", "device_id": "device-1",
        "device_token": secrets.token_urlsafe(32),
        "ca_pem": (state / "ca.pem").read_text(encoding="ascii")}), encoding="utf-8")


def load(state: Path) -> tuple[dict, str]:
    return (json.loads((state / "device_profile.json").read_text(encoding="utf-8")),
            json.loads((state / "admin.json").read_text(encoding="utf-8"))["admin_token"])


@lru_cache(maxsize=32)
def gtts_speech(text: str) -> bytes:
    """16 kHz mono PCM16. gTTS sends the text to Google: mock messages only, unless
    the owner has separately agreed for real ones. Kept in memory, never on disk."""
    import io
    from gtts import gTTS
    mp3 = io.BytesIO()
    gTTS(text, lang="vi", timeout=8).write_to_fp(mp3)
    return subprocess.run(
        [shutil.which("ffmpeg") or "ffmpeg", "-v", "error", "-i", "pipe:0",
         "-af", "loudnorm=I=-20:TP=-2", "-ar", "16000", "-ac", "1", "-f", "s16le", "pipe:1"],
        input=mp3.getvalue(), stdout=subprocess.PIPE, check=True, timeout=15).stdout


def download_voice(url: str) -> bytes:
    """Fetch a voice note from Zalo and turn it into 16 kHz mono PCM16. The original
    is deleted at once. The bot token is not sent; nothing goes to Google."""
    import tempfile
    if not url.startswith("https://"):
        raise ValueError("voice address must use https")
    with urllib.request.urlopen(url, timeout=20) as response:
        if not response.geturl().startswith("https://"):
            raise ValueError("voice address must use https")
        data = response.read(16_000_001)
    if not data or len(data) > 16_000_000:
        raise ValueError("unsupported voice size")
    with tempfile.TemporaryDirectory() as folder:
        source = Path(folder) / "voice"
        source.write_bytes(data)
        return subprocess.run(
            [shutil.which("ffmpeg") or "ffmpeg", "-v", "error", "-nostdin",
             "-protocol_whitelist", "file", "-i", str(source), "-vn", "-t", "420",
             "-af", "loudnorm=I=-20:TP=-2", "-ar", "16000", "-ac", "1", "-f", "s16le", "pipe:1"],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=True, timeout=60).stdout


def read_zalo_token(state: Path) -> str:
    """Decrypt what tools/set_zalo_token.ps1 stored for this Windows account."""
    import ctypes
    from ctypes import wintypes

    class Blob(ctypes.Structure):
        _fields_ = [("size", wintypes.DWORD), ("data", ctypes.POINTER(ctypes.c_char))]
    raw = bytes.fromhex((state / "zalo_token.dpapi").read_text(encoding="ascii").strip())
    source, result = Blob(len(raw), ctypes.create_string_buffer(raw, len(raw))), Blob()
    if not ctypes.windll.crypt32.CryptUnprotectData(
            ctypes.byref(source), None, None, None, None, 0, ctypes.byref(result)):
        raise RuntimeError("cannot decrypt the Zalo token")
    try:
        return ctypes.string_at(result.data, result.size).decode("utf-16-le").strip()
    finally:
        ctypes.windll.kernel32.LocalFree(result.data)


def receive_zalo(state: Path, device_id: str) -> None:
    """Receive only. Sending is separate and needs --zalo-send."""
    import time
    sys.path.insert(0, str(ROOT))
    from backend.zalo_bot import ZaloBot, ZaloBotError, contact_id_for, ingest, purge_pending
    bot = ZaloBot(read_zalo_token(state))
    while True:
        try:
            update = bot.next_update()
            purge_pending(state / "trial.db")
            if update:
                result = ingest(state / "trial.db", device_id, update, download_voice)
                print("ZALO", result, flush=True)
                if result == "needs_approval":  # who, but not what: see the contacts command
                    message = update["message"]
                    who = str(message["from"].get("display_name") or "")[:60]
                    print("  CHO DUYET:", contact_id_for(message["chat"]), "|", printable(who), flush=True)
        except ZaloBotError as error:
            print(error, flush=True)
            if error.code == 401:
                return
            time.sleep(10)
        except Exception as error:
            print("ZALO receive failed:", type(error).__name__, flush=True)
            time.sleep(10)


def send_queue(state: Path, real: bool) -> None:
    """Send what the user confirmed on the device; without real, only pretend to."""
    import time
    sys.path.insert(0, str(ROOT))
    from backend.provider import MockZaloProvider
    from backend.worker import process_one
    from backend.zalo_bot import ZaloBot, ZaloBotProvider
    provider = ZaloBotProvider(ZaloBot(read_zalo_token(state))) if real else MockZaloProvider()
    while True:
        try:
            if process_one(state / "trial.db", provider):
                print("SEND processed", "REAL" if real else "MOCK", flush=True)
                continue
        except Exception as error:
            print("SEND queue error:", type(error).__name__, flush=True)
        time.sleep(0.5)


def printable(text: str) -> str:
    """Strangers choose these characters: keep terminal control codes out."""
    return "".join(c if c.isprintable() else " " for c in text)


def contacts(state: Path, allow: str | None = None, name: str | None = None) -> None:
    sys.path.insert(0, str(ROOT))
    from backend.db import connect, initialize
    from backend.zalo_bot import GROUP_PREFIX, approve, purge_pending
    path = state / "trial.db"
    initialize(path)
    purge_pending(path)
    if allow:
        if name and allow.startswith(GROUP_PREFIX) and not name.lower().startswith("nhóm"):
            name = "Nhóm " + name  # must always be heard: everybody there reads the reply
        delivered = approve(path, load(state)[0]["device_id"], allow, name[:60] if name else None)
        if delivered is None:
            raise SystemExit("unknown contact")
        print(f"Đã duyệt {allow}. Chuyển {delivered} tin đang chờ tới thiết bị.")
    with connect(path) as db:
        for row in db.execute("SELECT id,display_name,enabled FROM contacts ORDER BY id"):
            print(row["id"], "|", printable(row["display_name"]), "|",
                  "ALLOWED" if row["enabled"] else "WAITING")
            if row["enabled"]:
                continue
            for held in db.execute("""SELECT datetime(created_at,'localtime') AS at,body
                    FROM pending_messages WHERE contact_id=? ORDER BY seq""", (row["id"],)):
                text = printable(held["body"])
                print(f'    {held["at"]}  "{text[:300]}{"..." if len(text) > 300 else ""}"')


def make_app(state: Path):
    sys.path.insert(0, str(ROOT))
    from backend.app import Settings, create_app
    profile, admin = load(state)
    return create_app(Settings(state / "trial.db", profile["device_token"], admin, profile["device_id"]),
                      speech=gtts_speech)


def call(state: Path, path: str, body: dict | None = None, admin: bool = False) -> dict:
    profile, admin_token = load(state)
    request = urllib.request.Request(profile["url"] + path, method="POST" if body else "GET",
                                     data=json.dumps(body).encode() if body else None)
    request.add_header("Authorization", "Bearer " + (admin_token if admin else profile["device_token"]))
    request.add_header("Content-Type", "application/json")
    context = ssl.create_default_context(cafile=str(state / "ca.pem"))
    with urllib.request.urlopen(request, timeout=5, context=context) as response:
        return json.loads(response.read())


def add_message(state: Path, text: str) -> int:
    call(state, "/admin/contacts", {"id": "demo", "oa_uid": "mock-demo"}, admin=True)
    call(state, "/admin/mock-incoming", {"event_id": secrets.token_hex(8), "contact_id": "demo",
                                         "body": text}, admin=True)
    return call(state, "/v1/inbox/unread-count")["unread"]


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=("init", "serve", "message", "contacts", "allow"))
    parser.add_argument("text", nargs="?", default="Tin nhan thu")
    parser.add_argument("--name", help="with allow: the name to read out, needed for groups")
    parser.add_argument("--allow-unusual-address", action="store_true",
                        help="for a router that uses a non-private range inside the home")
    parser.add_argument("--zalo", action="store_true", help="also receive real Zalo Bot messages")
    parser.add_argument("--zalo-send", action="store_true",
                        help="send confirmed replies to real people; needs the owner's consent")
    sys.stdout.reconfigure(encoding="utf-8")  # names are Vietnamese; Windows may default to cp1252
    args = parser.parse_args()
    if args.command == "init":
        address = lan_address(args.allow_unusual_address)
        initialize(STATE, address)
        print(f"READY https://{address}:{PORT} (secrets kept in {STATE})")
    elif args.command == "message":
        print("unread", add_message(STATE, args.text))
    elif args.command in ("contacts", "allow"):
        contacts(STATE, args.text if args.command == "allow" else None, args.name)
    else:
        import uvicorn
        address = lan_address(args.allow_unusual_address)
        if load(STATE)[0]["url"] != f"https://{address}:{PORT}":
            raise SystemExit("The PC address changed: run init and provision the device again.")
        app = make_app(STATE)
        import threading
        from backend.worker import expire_queued, recover_inflight
        recover_inflight(STATE / "trial.db")
        expire_queued(STATE / "trial.db")
        threading.Thread(target=send_queue, args=(STATE, args.zalo_send), daemon=True).start()
        if args.zalo:
            threading.Thread(target=receive_zalo, args=(STATE, load(STATE)[0]["device_id"]),
                             daemon=True).start()
        uvicorn.run(SameNetworkOnly(app, local_network(address)), host=address, port=PORT, ssl_certfile=str(STATE / "server.pem"),
                    ssl_keyfile=str(STATE / "server.key"), timeout_keep_alive=30)


if __name__ == "__main__":
    main()
