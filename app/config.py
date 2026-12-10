import os
from dotenv import load_dotenv

load_dotenv()

YANDEX_MUSIC_TOKEN = os.getenv("YANDEX_MUSIC_TOKEN", "").strip()
AIMP_PATH = os.getenv("AIMP_PATH", "").strip().strip('"')
