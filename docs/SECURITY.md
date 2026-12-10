# Security notes

- The companion service listens on 127.0.0.1 only.
- Never commit .env; it contains the Yandex Music token and local AIMP path.
- Do not send provider tokens in chat or issue trackers.
- The Yandex Music API client is unofficial and reverse-engineered; it may change or stop working.
- The play endpoint obtains short-lived provider stream URLs and passes them to AIMP. For a multi-track playlist, a temporary M3U8 file is written in the OS temp directory; it contains stream URLs only, not audio. Old Hub M3U8 files are cleaned up after one day.
- Playback must respect account access, regional availability, licensing and service terms. No DRM circumvention is implemented.
- Do not expose the local companion service to a LAN or the public internet.
