from fastapi import FastAPI, Query
from fastapi.responses import HTMLResponse
from pathlib import Path
from app.providers.soundcloud import SoundCloudProvider
from app.providers.yandex import YandexProvider

BASE = Path(__file__).resolve().parent
app = FastAPI(title="AIMP Music Hub", version="0.1.0")
sc = SoundCloudProvider()
ym = YandexProvider()

@app.get("/api/health")
async def health():
    return {"ok": True, "app": "AIMP Music Hub", "version": "0.1.0"}

@app.get("/api/search")
async def search(provider: str = Query(..., pattern="^(soundcloud|yandex)$"), q: str = Query(..., min_length=1, max_length=160), limit: int = Query(20, ge=1, le=50)):
    if provider == "soundcloud":
        return await sc.search_tracks(q, limit)
    return await ym.search_tracks(q, limit)

@app.get("/", response_class=HTMLResponse)
async def home():
    return (BASE / "index.html").read_text(encoding="utf-8")
