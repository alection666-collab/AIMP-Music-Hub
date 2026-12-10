# Roadmap

## Phase 0 — scaffold
- [x] Separate project layout
- [x] Local-only FastAPI companion service
- [x] Dark search UI (initial UI file is included in the starter archive)
- [x] SoundCloud public search adapter
- [x] Yandex Music search adapter (unofficial library)
- [x] Keep credentials in local .env, excluded from Git

## Phase 1 — validate locally
- [ ] Install Python 3.11+
- [ ] Add SoundCloud app client ID
- [ ] Add Yandex Music token locally
- [ ] Verify search and inspect provider errors

## Phase 2 — account features
- [ ] SoundCloud OAuth 2.1 Authorization Code + PKCE
- [ ] User profile, likes, playlists
- [ ] Yandex user library, likes, playlists
- [ ] Secure local token storage and logout

## Phase 3 — AIMP integration
- [ ] Inspect official AIMP SDK 5.40
- [ ] Build native x64 plugin
- [ ] Add service panel inside AIMP
- [ ] Transfer only provider-authorized playable URLs to AIMP
- [ ] Queue, next/previous, playback-state synchronization

## Phase 4 — test & package
- [ ] Test with AIMP 5.40 x64 Portable copy
- [ ] Handle blocked/preview-only tracks
- [ ] Package install/uninstall scripts
