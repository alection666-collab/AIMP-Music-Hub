# Security notes

- The companion service listens on 127.0.0.1 only.
- Never commit .env; it contains the Yandex Music token and local AIMP path.
- Do not send provider tokens in chat or issue trackers.
- The Yandex Music API client is unofficial and reverse-engineered; it may change or stop working.
- The play endpoint obtains a short-lived provider stream URL and passes it directly to AIMP. The service does not save audio files or persist stream URLs.
- Playback must respect account access, regional availability, licensing and service terms. No DRM circumvention is implemented.
- Do not expose the local companion service to a LAN or the public internet.
