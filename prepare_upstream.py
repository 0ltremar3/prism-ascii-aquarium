"""Make the upstream sketch available to the adapter at its pinned revision."""

from pathlib import Path
from urllib.request import urlopen

Import("env")

revision = "ea7d01b33e04c1af5149996f84414aa44f9c0e38"
filename = "ASCII_Aquarium_CYD_2.39.ino"
source_dir = Path(env.subst("$PROJECT_DIR")) / ".pio" / "upstream" / revision
source_dir.mkdir(parents=True, exist_ok=True)
original = source_dir / filename
if not original.exists():
    url = f"https://raw.githubusercontent.com/POWER-PILL/ASCII-Aquarium/{revision}/ASCII_Aquarium_CYD/{filename}"
    with urlopen(url, timeout=30) as response:
        original.write_bytes(response.read())

source = original.read_text(encoding="utf-8")
source = source.replace("int PHYSICAL_SCREEN_W = 320;", "int PHYSICAL_SCREEN_W = 240;")
source = source.replace("int SCREEN_W = 320;", "int SCREEN_W = 240;")
source = source.replace("SPIClass sdSPI(VSPI);", "SPIClass sdSPI(FSPI);")
# The adapter supplies setup, loop and backlight. The CYD lighting routine uses Arduino-ESP32 3.x.
source = source.split("// ------------------------------ Setup / Loop ---------------------------------", 1)[0]
source = source.replace("return ledcAttach(pin, BACKLIGHT_PWM_FREQ, BACKLIGHT_PWM_BITS);", "return false;")
adapted = source_dir / "ascii_aquarium_240.inc"
if not adapted.exists() or adapted.read_text(encoding="utf-8") != source:
    adapted.write_text(source, encoding="utf-8")
env.Append(CPPPATH=[str(source_dir)])
