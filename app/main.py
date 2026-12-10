from pathlib import Path

from fastapi import FastAPI, HTTPException, Query
from fastapi.responses import HTMLResponse
from pydantic import BaseModel, Field

from app.config import AIMP_PATH, YANDEX_MUSIC_TOKEN
from app.providers.yandex import YandexProvider

BASE = Path(__file__).resolve().parent
app = FastAPI(title="AIMP Music Hub", version="0.3.0")
ym = YandexProvider()


class PlaylistCreate(BaseModel):
    title: str = Field(min_length=1, max_length=100)


class PlaylistTrackAdd(BaseModel):
    track_id: str = Field(min_length=1, max_length=30)
    album_id: str = Field(min_length=1, max_length=30)
    at: int = Field(default=0, ge=0)


def require_aimp():
    if not AIMP_PATH:
        raise HTTPException(status_code=409, detail="Не указан AIMP_PATH в .env.")
    if not Path(AIMP_PATH).is_file():
        raise HTTPException(status_code=404, detail="AIMP.exe не найден. Проверьте AIMP_PATH в .env.")


def provider_error(exc: Exception):
    return HTTPException(
        status_code=502,
        detail=f"Ошибка обращения к Яндекс Музыке ({type(exc).__name__}). Проверьте токен и доступ аккаунта.",
    )


@app.get("/api/health")
async def health():
    return {
        "ok": True,
        "app": "AIMP Music Hub",
        "version": "0.3.0",
        "provider": "yandex",
        "yandex_configured": bool(YANDEX_MUSIC_TOKEN),
        "aimp_configured": bool(AIMP_PATH and Path(AIMP_PATH).is_file()),
    }


@app.get("/api/search")
async def search(
    q: str = Query(..., min_length=1, max_length=160),
    limit: int = Query(20, ge=1, le=50),
):
    return await ym.search_tracks(q, limit)


@app.get("/api/search/albums")
async def search_albums(
    q: str = Query(..., min_length=1, max_length=160),
    limit: int = Query(30, ge=1, le=50),
):
    try:
        return {"items": await ym.search_albums(q, limit)}
    except Exception as exc:
        raise provider_error(exc)


@app.get("/api/search/artists")
async def search_artists(
    q: str = Query(..., min_length=1, max_length=160),
    limit: int = Query(30, ge=1, le=50),
):
    try:
        return {"items": await ym.search_artists(q, limit)}
    except Exception as exc:
        raise provider_error(exc)


@app.get("/api/albums/{album_id}")
async def album_tracks(album_id: str, limit: int = Query(200, ge=1, le=500)):
    if not album_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID альбома.")
    try:
        result = await ym.album_tracks(album_id, limit)
        if result is None:
            raise HTTPException(status_code=404, detail="Альбом не найден.")
        return result
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.get("/api/artists/{artist_id}")
async def artist_tracks(artist_id: str, limit: int = Query(100, ge=1, le=200)):
    if not artist_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID исполнителя.")
    try:
        return await ym.artist_tracks(artist_id, limit)
    except Exception as exc:
        raise provider_error(exc)


@app.get("/api/library/favorite-albums")
async def favorite_albums(limit: int = Query(200, ge=1, le=500)):
    try:
        return {"items": await ym.favorite_albums(limit)}
    except Exception as exc:
        raise provider_error(exc)


@app.get("/api/library/favorite-artists")
async def favorite_artists(limit: int = Query(200, ge=1, le=500)):
    try:
        return {"items": await ym.favorite_artists(limit)}
    except Exception as exc:
        raise provider_error(exc)


@app.post("/api/library/favorites/albums/{album_id}")
async def add_favorite_album(album_id: str):
    if not album_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID альбома.")
    try:
        if not await ym.set_album_favorite(album_id, True):
            raise HTTPException(status_code=502, detail="Яндекс Музыка не подтвердила добавление альбома.")
        return {"ok": True, "liked": True}
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.delete("/api/library/favorites/albums/{album_id}")
async def remove_favorite_album(album_id: str):
    if not album_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID альбома.")
    try:
        if not await ym.set_album_favorite(album_id, False):
            raise HTTPException(status_code=502, detail="Яндекс Музыка не подтвердила удаление альбома.")
        return {"ok": True, "liked": False}
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.post("/api/library/favorites/artists/{artist_id}")
async def add_favorite_artist(artist_id: str):
    if not artist_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID исполнителя.")
    try:
        if not await ym.set_artist_favorite(artist_id, True):
            raise HTTPException(status_code=502, detail="Яндекс Музыка не подтвердила добавление исполнителя.")
        return {"ok": True, "liked": True}
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.delete("/api/library/favorites/artists/{artist_id}")
async def remove_favorite_artist(artist_id: str):
    if not artist_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID исполнителя.")
    try:
        if not await ym.set_artist_favorite(artist_id, False):
            raise HTTPException(status_code=502, detail="Яндекс Музыка не подтвердила удаление исполнителя.")
        return {"ok": True, "liked": False}
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.get("/api/library/favorites")
async def favorites(limit: int = Query(200, ge=1, le=500)):
    try:
        return {"items": await ym.favorites(limit)}
    except Exception as exc:
        raise provider_error(exc)


@app.post("/api/library/favorites/{track_id}")
async def add_favorite(track_id: str):
    if not track_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID трека.")
    try:
        if not await ym.set_favorite(track_id, True):
            raise HTTPException(status_code=502, detail="Яндекс Музыка не подтвердила добавление в избранное.")
        return {"ok": True, "liked": True}
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.delete("/api/library/favorites/{track_id}")
async def remove_favorite(track_id: str):
    if not track_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID трека.")
    try:
        if not await ym.set_favorite(track_id, False):
            raise HTTPException(status_code=502, detail="Яндекс Музыка не подтвердила удаление из избранного.")
        return {"ok": True, "liked": False}
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.get("/api/library/playlists")
async def playlists(limit: int = Query(100, ge=1, le=300)):
    try:
        return {"items": await ym.playlists(limit)}
    except Exception as exc:
        raise provider_error(exc)


@app.get("/api/library/playlists/{uid}/{kind}")
async def playlist_tracks(
    uid: str,
    kind: str,
    limit: int = Query(200, ge=1, le=500),
):
    if not uid.isdigit() or not kind.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный идентификатор плейлиста.")
    try:
        result = await ym.playlist_tracks(uid, kind, limit)
        if result is None:
            raise HTTPException(status_code=404, detail="Плейлист не найден.")
        return result
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.post("/api/library/playlists")
async def create_playlist(payload: PlaylistCreate):
    try:
        result = await ym.create_playlist(payload.title)
        if result is None:
            raise HTTPException(status_code=502, detail="Не удалось создать плейлист.")
        return {"ok": True, "playlist": result}
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.post("/api/library/playlists/{uid}/{kind}/tracks")
async def add_track_to_playlist(uid: str, kind: str, payload: PlaylistTrackAdd):
    if not uid.isdigit() or not kind.isdigit() or not payload.track_id.isdigit() or not payload.album_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID пользователя, плейлиста, трека или альбома.")
    try:
        ok = await ym.add_track_to_playlist(uid, kind, payload.track_id, payload.album_id, payload.at)
        if not ok:
            raise HTTPException(status_code=502, detail="Яндекс Музыка не подтвердила добавление трека.")
        return {"ok": True}
    except HTTPException:
        raise
    except Exception as exc:
        raise provider_error(exc)


@app.post("/api/play/{track_id}")
async def play_track(track_id: str):
    if not track_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID трека.")
    require_aimp()
    try:
        result = await ym.play_in_aimp(track_id, AIMP_PATH)
    except FileNotFoundError:
        raise HTTPException(status_code=404, detail="AIMP.exe не найден.")
    except Exception as exc:
        raise provider_error(exc)
    if not result.get("ok"):
        raise HTTPException(status_code=502, detail=result.get("message", "Не удалось запустить воспроизведение."))
    return result


@app.post("/api/queue/{track_id}")
async def queue_track(track_id: str):
    if not track_id.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный ID трека.")
    require_aimp()
    try:
        result = await ym.play_in_aimp(track_id, AIMP_PATH, mode="queue")
    except FileNotFoundError:
        raise HTTPException(status_code=404, detail="AIMP.exe не найден.")
    except Exception as exc:
        raise provider_error(exc)
    if not result.get("ok"):
        raise HTTPException(status_code=502, detail=result.get("message", "Не удалось добавить трек в очередь."))
    return result


@app.post("/api/library/playlists/{uid}/{kind}/play")
async def play_playlist(uid: str, kind: str, limit: int = Query(100, ge=1, le=200)):
    if not uid.isdigit() or not kind.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный идентификатор плейлиста.")
    require_aimp()
    try:
        result = await ym.send_playlist_to_aimp(uid, kind, AIMP_PATH, mode="play", limit=limit)
    except FileNotFoundError:
        raise HTTPException(status_code=404, detail="AIMP.exe не найден.")
    except Exception as exc:
        raise provider_error(exc)
    if not result.get("ok"):
        raise HTTPException(status_code=502, detail=result.get("message", "Не удалось передать плейлист в AIMP."))
    return result


@app.post("/api/library/playlists/{uid}/{kind}/queue")
async def queue_playlist(uid: str, kind: str, limit: int = Query(100, ge=1, le=200)):
    if not uid.isdigit() or not kind.isdigit():
        raise HTTPException(status_code=400, detail="Некорректный идентификатор плейлиста.")
    require_aimp()
    try:
        result = await ym.send_playlist_to_aimp(uid, kind, AIMP_PATH, mode="queue", limit=limit)
    except FileNotFoundError:
        raise HTTPException(status_code=404, detail="AIMP.exe не найден.")
    except Exception as exc:
        raise provider_error(exc)
    if not result.get("ok"):
        raise HTTPException(status_code=502, detail=result.get("message", "Не удалось добавить плейлист в очередь AIMP."))
    return result


@app.post("/api/aimp/control/{command}")
async def control_aimp(command: str):
    require_aimp()
    try:
        return await ym.control_aimp(AIMP_PATH, command)
    except FileNotFoundError:
        raise HTTPException(status_code=404, detail="AIMP.exe не найден.")
    except ValueError as exc:
        raise HTTPException(status_code=400, detail=str(exc))
    except Exception as exc:
        raise HTTPException(status_code=502, detail=f"Не удалось отправить команду AIMP ({type(exc).__name__}).")


@app.get("/", response_class=HTMLResponse)
async def home():
    return (BASE / "index.html").read_text(encoding="utf-8")
