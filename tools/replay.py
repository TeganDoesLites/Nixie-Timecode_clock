"""Replay a raw capture on the PC.

On the clock, send "raw" over USB serial and save the output to a file.
Then, from the project folder:  python tools/replay.py capture.log
"""
import os
import shutil
import subprocess
import sys
import tempfile

if len(sys.argv) != 2:
    sys.exit(__doc__)

values = []
with open(sys.argv[1], errors="replace") as log:
    for line in log:
        if line.startswith("e "):
            values += [v for v in line.split()[1:] if v.isdigit()]
if not values:
    sys.exit("no edge lines ('e ...') in that file")

with tempfile.NamedTemporaryFile("w", delete=False, suffix=".txt") as out:
    out.write("\n".join(values))

pio = shutil.which("pio") or os.path.expanduser("~/.platformio/penv/Scripts/pio.exe")
try:
    sys.exit(subprocess.call([pio, "test", "-e", "host", "-f", "test_replay", "-v"],
                             env=dict(os.environ, LTC_CAPTURE=out.name)))
finally:
    os.remove(out.name)
