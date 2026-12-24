FROM ghcr.io/astral-sh/uv:python3.13-bookworm-slim
WORKDIR /srv
COPY backend/pyproject.toml backend/uv.lock /srv/backend/
RUN uv sync --project backend --frozen --no-dev
COPY backend /srv/backend
ENV PATH="/srv/backend/.venv/bin:${PATH}"
CMD ["uvicorn", "backend.main:app", "--host", "0.0.0.0", "--port", "8000"]
