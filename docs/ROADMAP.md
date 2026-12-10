# Roadmap

## Phase 0 — local foundation
- [x] Separate project repository
- [x] Local-only FastAPI companion service
- [x] Yandex Music search adapter (unofficial library)
- [x] Yandex-only search interface
- [x] Keep the Yandex token in local .env, excluded from Git

## Phase 1 — AIMP playback handoff
- [x] Configurable path to AIMP.exe
- [x] Request temporary Yandex track stream URL
- [x] Pass stream URL to AIMP using /ADD_PLAY
- [x] User confirmed single-track playback on AIMP 5.40 x64
- [x] Add AIMP command-line transport controls
- [x] Implement M3U8 handoff for playlist playback and queueing
- [ ] Verify queue behavior and playlist playback on the user's installation

## Phase 2 — personal library
- [x] List/add/remove liked tracks
- [x] List personal playlists and load playlist tracks
- [x] Create private playlists
- [x] Add a searched track to a playlist
- [x] Send a track or playlist to AIMP playback
- [x] Add a track or playlist to the AIMP queue
- [ ] Verify library operations against the user's Yandex account
- [x] Search albums and artists and browse their track lists
- [ ] Show account/subscription status where supported

## Phase 3 — native AIMP integration
- [x] Inspect AIMP SDK 5.40 headers and menu/action sample
- [x] Add first native x64 menu-plugin source
- [ ] Compile and load the native plugin on Windows x64
- [ ] Add a dockable embedded panel inside AIMP
- [ ] Test against the user's AIMP 5.40 installation

## Phase 4 — test and package
- [ ] Handle blocked, region-limited and preview-only tracks with clear per-track results
- [ ] Add diagnostics and logs without exposing tokens or stream URLs
- [ ] Add setup and uninstall scripts
- [ ] Package a tested release
