import asyncio
import subprocess
import tempfile
from pathlib import Path
from datetime import datetime

from app.config import YANDEX_MUSIC_TOKEN


class YandexProvider:
    @staticmethod
    def _cover_url(value):
        """Normalize Yandex cover fields across API model versions."""
        if value is None:
            return None
        if isinstance(value, (list, tuple)):
            for item in value:
                result = YandexProvider._cover_url(item)
                if result:
                    return result
            return None
        if isinstance(value, dict):
            value = value.get("uri") or value.get("items_uri") or value.get("url")
        elif not isinstance(value, str):
            value = (
                getattr(value, "uri", None)
                or getattr(value, "items_uri", None)
                or getattr(value, "url", None)
            )
        if not isinstance(value, str) or not value.strip():
            return None
        value = value.strip().replace("%%", "400x400")
        if value.startswith("//"):
            return "https:" + value
        if value.startswith("http://") or value.startswith("https://"):
            return value
        return "https://" + value.lstrip("/")

    @staticmethod
    def _client():
        from yandex_music import Client
        return Client(token=YANDEX_MUSIC_TOKEN).init()

    @staticmethod
    def _items(value):
        if value is None:
            return []
        for attr in ("tracks", "items"):
            candidate = getattr(value, attr, None)
            if candidate is not None:
                return list(candidate)
        try:
            return list(value)
        except TypeError:
            return []

    @staticmethod
    def _track_data(entry):
        track = getattr(entry, "track", None) or entry
        artists = getattr(track, "artists", None) or []
        artist_names = ", ".join(getattr(a, "name", "") for a in artists) or "Неизвестный исполнитель"
        albums = getattr(track, "albums", None) or []
        album = albums[0] if albums else None
        cover_uri = getattr(album, "cover_uri", None) if album else None
        cover = YandexProvider._cover_url(cover_uri)
        return {
            "id": str(getattr(track, "id", getattr(entry, "id", ""))),
            "title": getattr(track, "title", "Без названия"),
            "artist": artist_names,
            "duration_ms": getattr(track, "duration_ms", None),
            "artwork_url": cover,
            "album_id": str(getattr(album, "id", "")) if album else "",
        }

    @staticmethod
    def _playlist_data(playlist):
        cover = YandexProvider._cover_url(getattr(playlist, "cover", None))
        if not cover:
            cover = YandexProvider._cover_url(getattr(playlist, "cover_uri", None))
        return {
            "uid": str(getattr(playlist, "uid", "")),
            "kind": str(getattr(playlist, "kind", "")),
            "title": getattr(playlist, "title", "Без названия"),
            "track_count": getattr(playlist, "track_count", None),
            "artwork_url": cover,
            "revision": getattr(playlist, "revision", None),
        }

    async def _run(self, fn):
        if not YANDEX_MUSIC_TOKEN:
            raise RuntimeError("Не настроен YANDEX_MUSIC_TOKEN в .env")
        return await asyncio.to_thread(fn)

    async def search_tracks(self, query: str, limit: int = 20):
        if not YANDEX_MUSIC_TOKEN:
            return {"configured": False, "message": "Добавьте YANDEX_MUSIC_TOKEN в .env", "items": []}

        def do_search():
            client = self._client()
            result = client.search(query)
            tracks = getattr(getattr(result, "tracks", None), "results", None) or []
            return [self._track_data(track) for track in tracks[:limit]]

        try:
            return {"configured": True, "items": await self._run(do_search)}
        except Exception as exc:
            return {"configured": True, "items": [], "error": f"Ошибка Яндекс Музыки: {type(exc).__name__}"}

    async def search_albums(self, query: str, limit: int = 30):
        def search():
            client = self._client()
            result = client.search(query, type_="album")
            albums = getattr(getattr(result, "albums", None), "results", None) or []
            output = []
            for album in albums[:limit]:
                artists = getattr(album, "artists", None) or []
                artist_names = ", ".join(getattr(a, "name", "") for a in artists) or "Неизвестный исполнитель"
                uri = getattr(album, "cover_uri", None)
                cover = self._cover_url(uri)
                output.append({
                    "id": str(getattr(album, "id", "")),
                    "title": getattr(album, "title", "Без названия"),
                    "artist": artist_names,
                    "year": getattr(album, "year", None),
                    "track_count": getattr(album, "track_count", None),
                    "artwork_url": cover,
                })
            return output
        return await self._run(search)

    async def search_artists(self, query: str, limit: int = 30):
        def search():
            client = self._client()
            result = client.search(query, type_="artist")
            artists = getattr(getattr(result, "artists", None), "results", None) or []
            output = []
            for artist in artists[:limit]:
                cover_uri = getattr(artist, "cover", None)
                uri = getattr(cover_uri, "uri", None) if cover_uri else None
                if not uri:
                    uri = getattr(artist, "og_image", None)
                cover = ("https://" + uri.replace("%%", "400x400").lstrip("/")) if uri else None
                output.append({
                    "id": str(getattr(artist, "id", "")),
                    "name": getattr(artist, "name", "Неизвестный исполнитель"),
                    "genres": getattr(artist, "genres", None) or [],
                    "artwork_url": cover,
                })
            return output
        return await self._run(search)

    async def album_tracks(self, album_id: str, limit: int = 200):
        def load():
            client = self._client()
            result = client.albums_with_tracks(int(album_id))
            album = result[0] if isinstance(result, list) and result else result
            if album is None:
                return None
            volumes = getattr(album, "volumes", None) or []
            tracks = [track for volume in volumes for track in (volume or [])]
            if not tracks:
                tracks = self._items(getattr(album, "tracks", None))
            return {
                "album": {
                    "id": str(getattr(album, "id", album_id)),
                    "title": getattr(album, "title", "Без названия"),
                    "artwork_url": self._cover_url(getattr(album, "cover_uri", None)),
                },
                "items": [self._track_data(track) for track in tracks[:limit]],
            }
        return await self._run(load)

    async def artist_tracks(self, artist_id: str, limit: int = 100):
        def load():
            client = self._client()
            artist_info = client.artists([int(artist_id)]) or []
            artist = artist_info[0] if artist_info else None
            result = client.artists_tracks(int(artist_id), page=0, page_size=min(limit, 100))
            tracks = self._items(result)
            if not tracks and result is not None:
                tracks = self._items(getattr(result, "tracks", None))
            return {
                "artist": {
                    "id": artist_id,
                    "name": getattr(artist, "name", "Исполнитель"),
                    "artwork_url": None,
                },
                "items": [self._track_data(track) for track in tracks[:limit]],
            }
        return await self._run(load)

    @staticmethod
    def _album_data(album):
        artists = getattr(album, "artists", None) or []
        uri = getattr(album, "cover_uri", None)
        return {
            "id": str(getattr(album, "id", "")),
            "title": getattr(album, "title", "Без названия"),
            "artist": ", ".join(getattr(a, "name", "") for a in artists) or "Неизвестный исполнитель",
            "year": getattr(album, "year", None),
            "track_count": getattr(album, "track_count", None),
            "artwork_url": YandexProvider._cover_url(uri),
        }

    @staticmethod
    def _artist_data(artist):
        cover = getattr(artist, "cover", None)
        uri = getattr(cover, "uri", None) if cover else None
        if not uri:
            uri = getattr(artist, "og_image", None)
        return {
            "id": str(getattr(artist, "id", "")),
            "name": getattr(artist, "name", "Неизвестный исполнитель"),
            "genres": getattr(artist, "genres", None) or [],
            "artwork_url": ("https://" + uri.replace("%%", "400x400").lstrip("/")) if uri else None,
        }

    async def favorites(self, limit: int = 200):
        def load():
            client = self._client()
            result = client.users_likes_tracks()
            entries = self._items(result)[:limit]

            # Resolve TrackShort entries in batches instead of making one
            # network request per favorite. Keep the original playlist order.
            ids = []
            seen = set()
            for entry in entries:
                track = getattr(entry, "track", None) or entry
                track_id = getattr(track, "id", None) or getattr(entry, "id", None)
                if track_id is not None and str(track_id) not in seen:
                    ids.append(str(track_id))
                    seen.add(str(track_id))

            resolved = {}
            for offset in range(0, len(ids), 100):
                batch = ids[offset:offset + 100]
                for track in (client.tracks(batch) or []):
                    track_id = getattr(track, "id", None)
                    if track_id is not None:
                        resolved[str(track_id)] = track

            tracks = []
            for entry in entries:
                track = getattr(entry, "track", None) or entry
                track_id = getattr(track, "id", None) or getattr(entry, "id", None)
                full_track = resolved.get(str(track_id)) if track_id is not None else None
                if full_track is None:
                    # Compatibility fallback for unusual/incomplete API responses.
                    fetch = getattr(entry, "fetch_track", None)
                    full_track = fetch() if callable(fetch) else track
                if full_track is not None:
                    tracks.append(self._track_data(full_track))
            return tracks
        return await self._run(load)

    async def favorite_albums(self, limit: int = 200):
        def load():
            client = self._client()
            likes = client.users_likes_albums() or []
            return [self._album_data(getattr(item, "album", None) or item) for item in likes[:limit]]
        return await self._run(load)

    async def favorite_artists(self, limit: int = 200):
        def load():
            client = self._client()
            likes = client.users_likes_artists() or []
            return [self._artist_data(getattr(item, "artist", None) or item) for item in likes[:limit]]
        return await self._run(load)

    async def set_album_favorite(self, album_id: str, liked: bool):
        def update():
            client = self._client()
            method = client.users_likes_albums_add if liked else client.users_likes_albums_remove
            return bool(method(album_id))
        return await self._run(update)

    async def set_artist_favorite(self, artist_id: str, liked: bool):
        def update():
            client = self._client()
            method = client.users_likes_artists_add if liked else client.users_likes_artists_remove
            return bool(method(artist_id))
        return await self._run(update)

    async def set_favorite(self, track_id: str, liked: bool):
        def update():
            client = self._client()
            if liked:
                ok = client.users_likes_tracks_add(track_id)
            else:
                ok = client.users_likes_tracks_remove(track_id)
            return bool(ok)
        return await self._run(update)

    async def playlists(self, limit: int = 100):
        def load():
            client = self._client()
            items = client.users_playlists_list() or []
            return [self._playlist_data(item) for item in list(items)[:limit]]
        return await self._run(load)

    async def playlist_tracks(self, uid: str, kind: str, limit: int = 200):
        def load():
            client = self._client()
            playlist = client.users_playlists(int(kind), user_id=int(uid))
            if playlist is None:
                return None
            tracks = self._items(getattr(playlist, "tracks", None))
            if not tracks and hasattr(playlist, "fetch_tracks"):
                fetched = playlist.fetch_tracks()
                tracks = self._items(fetched) or self._items(getattr(playlist, "tracks", None))
            return {
                "playlist": self._playlist_data(playlist),
                "items": [self._track_data(track) for track in tracks[:limit]],
            }
        return await self._run(load)

    async def create_playlist(self, title: str):
        def create():
            client = self._client()
            playlist = client.users_playlists_create(title.strip(), visibility="private")
            return self._playlist_data(playlist) if playlist else None
        return await self._run(create)

    async def add_track_to_playlist(self, uid: str, kind: str, track_id: str, album_id: str, at: int = 0):
        def add():
            client = self._client()
            playlist = client.users_playlists(int(kind), user_id=int(uid))
            revision = getattr(playlist, "revision", 1) if playlist else 1
            result = client.users_playlists_insert_track(
                int(kind), int(track_id), int(album_id), at=max(0, at),
                revision=int(revision or 1), user_id=int(uid)
            )
            return result is not None
        return await self._run(add)

    def _stream_url(self, client, track_id: str):
        variants = client.tracks_download_info(int(track_id), get_direct_links=False) or []
        variants = sorted(
            variants,
            key=lambda item: (
                getattr(item, "preview", False),
                getattr(item, "codec", "") != "mp3",
                -int(getattr(item, "bitrate_in_kbps", 0) or 0),
            ),
        )
        last_error = None
        for variant in variants:
            try:
                url = variant.get_direct_link()
                if url:
                    return url
            except Exception as exc:
                last_error = exc
        if last_error:
            raise last_error
        return None

    @staticmethod
    def _write_m3u(tracks):
        """Write stream URLs with EXTINF metadata so AIMP displays track names."""
        folder = Path(tempfile.gettempdir()) / "AIMP-Music-Hub"
        folder.mkdir(parents=True, exist_ok=True)
        cutoff = datetime.now().timestamp() - 86400
        for old_file in folder.glob("hub-*.m3u8"):
            try:
                if old_file.stat().st_mtime < cutoff:
                    old_file.unlink()
            except OSError:
                pass
        lines = ["#EXTM3U"]
        for item in tracks:
            url = item.get("url")
            if not url:
                continue
            artist = str(item.get("artist") or "Неизвестный исполнитель")
            title = str(item.get("title") or "Без названия")
            # EXTINF is the standard M3U display metadata understood by AIMP.
            display_name = f"{artist} - {title}".replace("\\r", " ").replace("\\n", " ")
            lines.extend([f"#EXTINF:-1,{display_name}", url])
        path = folder / f"hub-{datetime.now().strftime('%Y%m%d-%H%M%S-%f')}.m3u8"
        path.write_text("\\n".join(lines) + "\\n", encoding="utf-8")
        return path

    @staticmethod
    def _send_to_aimp(aimp_path: str, command: str, target: str):
        executable = Path(aimp_path).expanduser()
        if not executable.is_file():
            raise FileNotFoundError(str(executable))
        subprocess.Popen(
            [str(executable), command, target],
            close_fds=True,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )

    async def play_in_aimp(self, track_id: str, aimp_path: str, mode: str = "play"):
        def do_play():
            client = self._client()
            stream_url = self._stream_url(client, track_id)
            if not stream_url:
                return {"ok": False, "message": "Для этого трека Яндекс Музыка не вернула доступный поток."}
            resolved = client.tracks([int(track_id)]) or []
            metadata = self._track_data(resolved[0]) if resolved else {
                "title": "Без названия", "artist": "Неизвестный исполнитель"
            }
            m3u = self._write_m3u([{
                "url": stream_url,
                "title": metadata.get("title"),
                "artist": metadata.get("artist"),
            }])
            self._send_to_aimp(aimp_path, "/QUEUE" if mode == "queue" else "/ADD_PLAY", str(m3u))
            return {"ok": True, "message": "Команда передана в AIMP."}
        return await asyncio.to_thread(do_play)

    async def send_playlist_to_aimp(self, uid: str, kind: str, aimp_path: str, mode: str = "play", limit: int = 100):
        def send():
            client = self._client()
            playlist = client.users_playlists(int(kind), user_id=int(uid))
            if playlist is None:
                return {"ok": False, "message": "Плейлист не найден."}
            # Playlist objects may contain only a partial/empty TrackShort list.
            # Fetch the actual playlist contents before resolving streaming URLs.
            tracks = self._items(getattr(playlist, "tracks", None))
            fetch_tracks = getattr(playlist, "fetch_tracks", None)
            if callable(fetch_tracks):
                fetched = fetch_tracks()
                fetched_tracks = self._items(fetched)
                if fetched_tracks:
                    tracks = fetched_tracks
                else:
                    tracks = self._items(getattr(playlist, "tracks", None)) or tracks

            tracks = tracks[:limit]
            playlist_entries = []
            failed = 0
            for entry in tracks:
                track = getattr(entry, "track", None) or entry
                if getattr(track, "id", None) is None:
                    fetch_track = getattr(entry, "fetch_track", None)
                    if callable(fetch_track):
                        track = fetch_track() or track
                track_id = getattr(track, "id", None)
                if track_id is None:
                    failed += 1
                    continue
                try:
                    url = self._stream_url(client, str(track_id))
                    if url:
                        full_tracks = client.tracks([int(track_id)]) or []
                        metadata = self._track_data(full_tracks[0] if full_tracks else track)
                        playlist_entries.append({
                            "url": url,
                            "title": metadata.get("title"),
                            "artist": metadata.get("artist"),
                        })
                    else:
                        failed += 1
                except Exception:
                    failed += 1
            if not playlist_entries:
                return {"ok": False, "message": "Не удалось получить потоки треков этого плейлиста."}
            m3u = self._write_m3u(playlist_entries)
            self._send_to_aimp(aimp_path, "/QUEUE" if mode == "queue" else "/ADD_PLAY", str(m3u))
            return {
                "ok": True,
                "queued": len(playlist_entries),
                "skipped": failed,
                "message": f"В AIMP передано треков: {len(playlist_entries)}.",
            }
        return await asyncio.to_thread(send)

    async def control_aimp(self, aimp_path: str, command: str):
        allowed = {
            "play": "/PLAY", "pause": "/PAUSE", "playpause": "/PLAYPAUSE",
            "stop": "/STOP", "next": "/NEXT", "prev": "/PREV", "mute": "/MUTE",
        }
        if command not in allowed:
            raise ValueError("Неизвестная команда управления AIMP")
        def send():
            executable = Path(aimp_path).expanduser()
            if not executable.is_file():
                raise FileNotFoundError(str(executable))
            subprocess.Popen(
                [str(executable), allowed[command]],
                close_fds=True,
                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            )
            return {"ok": True, "command": command}
        return await asyncio.to_thread(send)
