from app.config import YANDEX_MUSIC_TOKEN

class YandexProvider:
    async def search_tracks(self, query: str, limit: int = 20):
        if not YANDEX_MUSIC_TOKEN:
            return {"configured": False, "message": "Add YANDEX_MUSIC_TOKEN to .env", "items": []}
        import asyncio
        def do_search():
            from yandex_music import Client
            client = Client(token=YANDEX_MUSIC_TOKEN).init()
            result = client.search(query)
            tracks = getattr(getattr(result, "tracks", None), "results", None) or []
            output = []
            for track in tracks[:limit]:
                artists = getattr(track, "artists", None) or []
                artist_names = ", ".join(getattr(a, "name", "") for a in artists) or "Unknown artist"
                albums = getattr(track, "albums", None) or []
                cover = None
                if albums and getattr(albums[0], "cover_uri", None):
                    cover = "https://" + albums[0].cover_uri.replace("%%", "200x200")
                output.append({"provider":"yandex","id":str(getattr(track,"id","")),"title":getattr(track,"title","Unknown title"),"artist":artist_names,"duration_ms":getattr(track,"duration_ms",None),"artwork_url":cover,"permalink_url":None,"playable":None})
            return output
        try:
            return {"configured": True, "items": await asyncio.to_thread(do_search)}
        except Exception as exc:
            return {"configured": True, "items": [], "error": f"Yandex API request failed: {type(exc).__name__}"}
