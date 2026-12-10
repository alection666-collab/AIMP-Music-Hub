import asyncio
import subprocess
from pathlib import Path

from app.config import YANDEX_MUSIC_TOKEN


class YandexProvider:
    @staticmethod
    def _client():
        from yandex_music import Client
        return Client(token=YANDEX_MUSIC_TOKEN).init()

    async def search_tracks(self, query: str, limit: int = 20):
        if not YANDEX_MUSIC_TOKEN:
            return {"configured": False, "message": "Добавьте YANDEX_MUSIC_TOKEN в .env", "items": []}

        def do_search():
            client = self._client()
            result = client.search(query)
            tracks = getattr(getattr(result, "tracks", None), "results", None) or []
            output = []
            for track in tracks[:limit]:
                artists = getattr(track, "artists", None) or []
                artist_names = ", ".join(getattr(a, "name", "") for a in artists) or "Неизвестный исполнитель"
                albums = getattr(track, "albums", None) or []
                cover = None
                if albums and getattr(albums[0], "cover_uri", None):
                    cover = "https://" + albums[0].cover_uri.replace("%%", "400x400")
                output.append({
                    "provider": "yandex",
                    "id": str(getattr(track, "id", "")),
                    "title": getattr(track, "title", "Без названия"),
                    "artist": artist_names,
                    "duration_ms": getattr(track, "duration_ms", None),
                    "artwork_url": cover,
                    "playable": None,
                })
            return output

        try:
            return {"configured": True, "items": await asyncio.to_thread(do_search)}
        except Exception as exc:
            return {"configured": True, "items": [], "error": f"Ошибка Яндекс Музыки: {type(exc).__name__}"}

    async def play_in_aimp(self, track_id: str, aimp_path: str):
        if not YANDEX_MUSIC_TOKEN:
            return {"ok": False, "message": "Не настроен токен Яндекс Музыки."}

        def do_play():
            executable = Path(aimp_path).expanduser()
            if not executable.is_file():
                raise FileNotFoundError(str(executable))

            client = self._client()
            variants = client.tracks_download_info(int(track_id), get_direct_links=False) or []
            if not variants:
                return {"ok": False, "message": "Для этого трека Яндекс Музыка не вернула доступный поток."}

            # Prefer MP3 and avoid preview variants where possible.
            variants = sorted(
                variants,
                key=lambda item: (
                    getattr(item, "preview", False),
                    getattr(item, "codec", "") != "mp3",
                    -int(getattr(item, "bitrate_in_kbps", 0) or 0),
                ),
            )
            stream_url = None
            last_error = None
            for variant in variants:
                try:
                    stream_url = variant.get_direct_link()
                    if stream_url:
                        break
                except Exception as exc:
                    last_error = exc
            if not stream_url:
                if last_error:
                    raise last_error
                return {"ok": False, "message": "Не удалось получить временную ссылку на поток."}

            # AIMP accepts file/URL objects through /ADD_PLAY. The URL is short-lived;
            # it is passed straight to AIMP and is never saved by this service.
            subprocess.Popen(
                [str(executable), "/ADD_PLAY", stream_url],
                close_fds=True,
                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            )
            return {"ok": True, "message": "Команда воспроизведения передана в AIMP."}

        return await asyncio.to_thread(do_play)
