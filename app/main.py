from pathlib import Path

from fastapi import FastAPI, HTTPException, Query
from fastapi.responses import HTMLResponse

from app.config import AIMP_PATH
from app.providers.yandex import YandexProvider

BASE = Path(__file__).resolve().parent
app = FastAPI(title="AIMP Music Hub", version="0.2.0")
ym = YandexProvider()


@app.get("/api/health")
async def health():
    return {
        "ok": True,
        "app": "AIMP Music Hub",
        "version": "0.2.0",
        "provider": "yandex",
        "aimp_configured": bool(AIMP_PATH),
    }


@app.get("/api/search")
async def search(
    q: str = Query(..., min_length=1, max_length=160),
    limit: int = Query(20, ge=1, le=50),
):
    return await ym.search_tracks(q, limit)


@app.post("/api/play/{track_id}")
async def play_track(track_id: str):
    if not track_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID трека")
    if not AIMP_PATH:
        raise HTTPException(
            status_code=409,
            detail="Не указан путь к AIMP.exe. Добавьте AIMP_PATH в .env и перезапустите модуль.",
        )
    try:
        result = await ym.play_in_aimp(track_id, AIMP_PATH)
    except FileNotFoundError:
        raise HTTPException(status_code=404, detail="AIMP.exe не найден. Проверьте AIMP_PATH в .env.")
    except Exception as exc:
        raise HTTPException(
            status_code=502,
            detail=f"Не удалось передать трек в AIMP ({type(exc).__name__}). Проверьте доступность трека и подписку.",
        )
    if not result.get("ok"):
        raise HTTPException(status_code=502, detail=result.get("message", "Не удалось запустить воспроизведение"))
    return result


@app.get("/", response_class=HTMLResponse)
async def home():
    return (BASE / "index.html").read_text(encoding="utf-8")
