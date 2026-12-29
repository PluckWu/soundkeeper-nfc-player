from pathlib import Path
import secrets
p=Path(__file__).resolve().parents[1]/'SoundKeeper'/'keys.h'
if not p.exists():
 p.write_text('#pragma once\n#define BOX_PASS "'+secrets.token_hex(5)+'"\n#define MUSIC_KEY "'+secrets.token_hex(16)+'"\n','ascii')
