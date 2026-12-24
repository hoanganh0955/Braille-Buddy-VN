"""ASGI entry point. Refuses startup without distinct environment tokens."""
from .app import Settings, create_app

app = create_app(Settings.from_env())
