# AIMP Music Hub — starter project

Target: AIMP 5.40 x64 Portable on Windows 11.

This is the first development scaffold, not a finished AIMP plugin. It contains a local FastAPI companion service, a dark web UI, provider adapters, and a plan for a native plugin based on the official AIMP SDK.

## Current status
- Local service and search UI scaffold: included.
- SoundCloud public search adapter: implemented; requires valid app credentials.
- Yandex Music search adapter: implemented using the unofficial `yandex-music` Python library and a user token.
- Favorites, playlists, user OAuth, audio handoff into AIMP, and the compiled native x64 plugin: not yet implemented.
- No DRM bypass or protected-stream extraction.

## Requirements
- Windows 10/11 x64
- Python 3.11+
- AIMP 5.40 x64 Portable
- Optional SoundCloud API app credentials
- Optional Yandex Music token (unofficial API; may break)

## Run
Open PowerShell in the project folder:

```powershell
py -3.11 -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
Copy-Item .env.example .env
```

Add credentials to the local `.env` file, then start:

```powershell
uvicorn app.main:app --host 127.0.0.1 --port 8765
```

Open http://127.0.0.1:8765. The service binds to localhost only; do not expose it to your LAN or the internet.

## Configuration
- `SOUNDCLOUD_CLIENT_ID` and `SOUNDCLOUD_CLIENT_SECRET`: credentials from a registered SoundCloud developer app.
- `YANDEX_MUSIC_TOKEN`: token for the unofficial Yandex Music API. Treat it as a password.
- `.env` is excluded from Git.

## Next milestones
1. Validate local startup and provider search.
2. Add account OAuth and user-specific library endpoints, respecting provider scopes and terms.
3. Download the official AIMP 5.40 SDK: https://aimp.ru/?cat=sdk&do=download&os=windows.
4. Implement and compile the native x64 plugin against the exact SDK headers.
5. Test against a copy of the user's Portable AIMP folder.

## Security and limitations
Never paste tokens into chat or GitHub, and never commit `.env`. The Yandex API library is unofficial and reverse-engineered. SoundCloud tracks may be preview-only or blocked for off-platform playback. Playback must respect provider access flags and service terms.
