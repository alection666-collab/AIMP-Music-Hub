import httpx
from app.config import SOUNDCLOUD_CLIENT_ID, SOUNDCLOUD_CLIENT_SECRET
TOKEN_URL = "https://secure.soundcloud.com/oauth/token"
API_BASE = "https://api.soundcloud.com"

class SoundCloudProvider:
    async def search_tracks(self, query: str, limit: int = 20):
        if not SOUNDCLOUD_CLIENT_ID or not SOUNDCLOUD_CLIENT_SECRET:
            return {"configured": False, "message": "Add SOUNDCLOUD_CLIENT_ID and SOUNDCLOUD_CLIENT_SECRET to .env", "items": []}
        async with httpx.AsyncClient(timeout=20) as client:
            token_response = await client.post(TOKEN_URL, data={"grant_type":"client_credentials"}, auth=(SOUNDCLOUD_CLIENT_ID,SOUNDCLOUD_CLIENT_SECRET), headers={"accept":"application/json"})
            token_response.raise_for_status()
            token = token_response.json()["access_token"]
            response = await client.get(f"{API_BASE}/tracks", params={"q":query,"access":"playable","limit":min(max(limit,1),50),"linked_partitioning":"true"}, headers={"Authorization":f"OAuth {token}","accept":"application/json"})
            response.raise_for_status()
            payload = response.json()
        collection = payload.get("collection", payload if isinstance(payload,list) else [])
        items=[]
        for track in collection:
            items.append({"provider":"soundcloud","id":track.get("urn") or str(track.get("id","")),"title":track.get("title","Unknown title"),"artist":(track.get("user") or {}).get("username","Unknown artist"),"duration_ms":track.get("duration"),"artwork_url":track.get("artwork_url"),"permalink_url":track.get("permalink_url"),"access":track.get("access"),"playable":track.get("access")=="playable"})
        return {"configured":True,"items":items}
