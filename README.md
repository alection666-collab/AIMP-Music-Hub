# AIMP Music Hub

Target: AIMP 5.40 x64 Portable on Windows 11.

A local companion service for searching Yandex Music and handing an authorized, temporary track stream to AIMP. This is still a development build, not a compiled native AIMP plugin.

## Current status
- [x] Local FastAPI service bound to 127.0.0.1
- [x] Yandex Music search using the unofficial `yandex-music` Python library
- [x] Yandex-only interface with track artwork and search results
- [x] Initial play handoff: request a temporary stream URL and pass it to AIMP using its `/ADD_PLAY` command-line option
- [ ] Verify stream handoff with the user's AIMP installation and account
- [ ] Favorites, playlists, user library and queue management
- [ ] Native x64 AIMP plugin and in-player panel

## Requirements
- Windows 10/11 x64
- Python (the current local setup was tested by the user with Python 3.14)
- AIMP 5.40 x64 Portable
- Yandex Music token for the unofficial API
- Path to the portable `AIMP.exe`

## Install and run
Open PowerShell in the project folder:

```powershell
python -m venv .venv
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\.venv\Scripts\Activate.ps1
python -m pip install --upgrade pip
pip install -r requirements.txt
Copy-Item .env.example .env
```

Edit `.env` and set both values:

```env
YANDEX_MUSIC_TOKEN=your_token_here
AIMP_PATH=C:\\Path\\To\\AIMP\\AIMP.exe
```

Use the actual full path to your portable `AIMP.exe`. Do not paste the token into chat or commit the `.env` file.

Start the local service:

```powershell
python -m uvicorn app.main:app --host 127.0.0.1 --port 8765
```

Open http://127.0.0.1:8765. Keep the PowerShell window open while using the Hub. Stop the service with Ctrl+C.

## Playback notes
The play button asks Yandex Music for a short-lived direct stream URL and immediately passes it to AIMP. The URL is not stored by this service. A track may be unavailable because of account rights, region, licensing, or the provider response. This initial handoff has not yet been verified on every AIMP configuration.

The Yandex Music Python library is unofficial and reverse-engineered; its behavior can change. Playback must respect account access and service terms. No DRM circumvention or audio-file downloading is implemented.

## Native AIMP plugin
The native x64 plugin is not built yet. The next step is to inspect the official AIMP 5.40 SDK and implement an in-player panel using its exact interfaces.

Official SDK: https://aimp.ru/?cat=sdk&do=download&os=windows

## Security
The service binds to localhost only. Never expose it to a LAN or the public internet. Keep `.env` private; it is excluded from Git.
