# Roadmap

## Phase 0 — local foundation
- [x] Separate project repository
- [x] Local-only FastAPI companion service
- [x] Yandex Music search adapter (unofficial library)
- [x] Yandex-only search interface
- [x] Keep the Yandex token in local .env, excluded from Git

## Phase 1 — AIMP playback handoff
- [x] Add configurable path to portable AIMP.exe
- [x] Request temporary Yandex track stream URL
- [x] Pass stream URL to AIMP using /ADD_PLAY
- [ ] User-side test with actual AIMP 5.40 x64 Portable
- [ ] Improve error messages for unavailable tracks and account restrictions
- [ ] Verify queue behavior and repeated play requests

## Phase 2 — personal library
- [ ] User profile and subscription status where supported
- [ ] Likes / favorites
- [ ] Playlists and playlist tracks
- [ ] Search albums and artists
- [ ] Queue, next/previous and playback-state synchronization

## Phase 3 — native AIMP integration
- [ ] Inspect official AIMP SDK 5.40 headers and samples
- [ ] Build native x64 plugin
- [ ] Add a service panel inside AIMP
- [ ] Connect native plugin to the local companion service
- [ ] Test against a copy of the user's Portable AIMP folder

## Phase 4 — test and package
- [ ] Handle blocked, region-limited and preview-only tracks
- [ ] Add diagnostics and logs without exposing tokens or stream URLs
- [ ] Package setup and uninstall scripts
