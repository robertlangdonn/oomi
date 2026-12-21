"""Embed the dashboard and postcard page as deterministic gzip assets."""
import gzip
from pathlib import Path
import re

Import("env")

root = Path(env.subst("$PROJECT_DIR"))
output = Path(env.subst("$BUILD_DIR")) / "generated"
output.mkdir(parents=True, exist_ok=True)

for filename, source, delimiter in (
    ("air_page_gzip.h", "include/air_page.h", "AIR"),
    ("postcard_page_gzip.h", "src/postcard_server.cpp", "HTML"),
):
    match = re.search(r'R"' + delimiter + r'\((.*?)\)' + delimiter + '"',
                      (root / source).read_text(encoding="utf-8"), re.S)
    if not match:
        raise ValueError(f"No {delimiter} page found in {source}")
    data = gzip.compress(match[1].encode("utf-8"), mtime=0)
    lines = [", ".join(f"0x{byte:02x}" for byte in data[i:i + 16]) + ","
             for i in range(0, len(data), 16)]
    header = "#pragma once\nstatic const uint8_t kPageGzip[] PROGMEM = {\n"
    header += "\n".join(lines) + "\n};\n"
    target = output / filename
    if not target.exists() or target.read_text() != header:
        target.write_text(header)
    print(f"{source}: {len(match[1].encode('utf-8'))} → {len(data)} bytes")

env.Append(CPPPATH=[str(output)])

icon = (root / "docs/previews/oomi-single-o.svg").read_text(encoding="utf-8")
target = output / "oomi_icon.h"
header = '#pragma once\nstatic const char kOomiIcon[] PROGMEM = R"ICON(' + icon + ')ICON";\n'
if not target.exists() or target.read_text() != header:
    target.write_text(header)
