# AIMP Music Hub

Target: AIMP 5.40 x64 on Windows 11.

A local companion app that connects a Yandex Music account to AIMP. The local service runs only on `127.0.0.1`; the Yandex token stays in the user's `.env` file.

## Implemented

- [x] Local FastAPI service bound to 127.0.0.1
- [x] Yandex Music search with cover art
- [x] Stream handoff to AIMP using `/ADD_PLAY` (confirmed working by the user)
- [x] Favorites: list, add and remove liked tracks
- [x] Personal playlists: list, view tracks and create a private playlist
- [x] Search albums and artists and open their track lists
- [x] Add a searched track to a Yandex playlist
- [x] Send a track or playlist to AIMP playback
- [x] Add a track or playlist to the AIMP playback queue
- [x] AIMP transport commands: play/pause, stop, previous, next and mute
- [x] Native x64 AIMP plugin source that adds a menu item to open the local Hub
- [ ] Verify favorites, playlist editing and queue behavior with the user's account
- [ ] Compile and test the native plugin on the user's Windows installation
- [ ] Implement a dockable embedded panel inside AIMP (the current native plugin opens the local UI in the browser)

## Requirements

- Windows 10/11 x64
- Python 3.10+ (the current user setup is Python 3.14)
- AIMP 5.40 x64
- Yandex Music token for the unofficial `yandex-music` Python library
- Full path to `AIMP.exe`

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

Set your values in `.env`:

```env
YANDEX_MUSIC_TOKEN=your_token_here
AIMP_PATH=C:\\Path\\To\\AIMP\\AIMP.exe
```

Do not paste the token into chat or commit the `.env` file. The `.env` file is excluded from Git.

Start the local service:

```powershell
python -m uvicorn app.main:app --host 127.0.0.1 --port 8765
```

Open http://127.0.0.1:8765 and keep the PowerShell window open while using the Hub. Stop the service with Ctrl+C.

## AIMP queue and temporary playlists

Single tracks are sent as temporary stream URLs. A playlist is resolved into a temporary M3U8 file containing short-lived stream URLs, then handed to AIMP with `/ADD_PLAY` or `/QUEUE`. The service does not download or store audio files. Temporary M3U8 files are placed in the system temp directory and old files are cleaned up after one day.

The command-line switches for play/pause, stop, next/previous, adding and queueing objects are documented in AIMP's command-line reference. Queue and playlist behavior still needs user-side verification with this specific installation.

## Native AIMP menu plugin

The `native-plugin` folder contains a Visual Studio/CMake x64 plugin source. It adds **Common Utilities → AIMP Music Hub — открыть**, which opens the local Hub in the default browser. It is not a dockable embedded browser panel and no compiled DLL is committed.

Build instructions and the official SDK requirement are in [native-plugin/README.md](native-plugin/README.md). Obtain AIMP SDK v5.40 from the [official AIMP SDK download page](https://aimp.ru/?cat=sdk&do=download&os=windows). SDK headers are not redistributed in this repository.

## Playback and account notes

The Yandex Music Python library is unofficial and reverse-engineered; its behavior can change. A track may be unavailable because of account rights, region, licensing, or provider response. No DRM circumvention or audio-file downloading is implemented. Use the service in accordance with account access and applicable service terms.

## Security

The service binds to localhost only. Never expose it to a LAN or the public internet. Keep `.env` private; it is excluded from Git.
