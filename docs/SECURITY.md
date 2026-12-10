# Security notes

- The companion service listens on 127.0.0.1 only.
- Never commit .env; it contains credentials.
- Do not send provider tokens in chat or issue trackers.
- Yandex Music API client is unofficial and reverse-engineered.
- SoundCloud API requires registered app credentials and follows its current OAuth/API rules.
- Playback must respect provider access flags and service terms. No DRM circumvention.
