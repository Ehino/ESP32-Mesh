"""Необязательная озвучка событий одной ESP32 на компьютере с Linux."""
import argparse
import subprocess
from pathlib import Path

import serial

AUDIO = Path(__file__).resolve().parents[1] / "audio"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="например, /dev/ttyUSB0")
    args = parser.parse_args()
    previous = "OFF"
    player = None
    try:
        with serial.Serial(args.port, 115200, timeout=1, exclusive=True) as port:
            while True:
                line = port.readline().decode(errors="replace").strip()
                if not line:
                    continue
                print(line, flush=True)
                fields = line.split()
                if fields[0] == "[STALE]":
                    clip = "da.wav"
                elif fields[0] == "[LED]" and len(fields) >= 3 and fields[2] != previous:
                    previous = fields[2]
                    clip = "da.wav" if previous == "OFF" else "double-u.wav"
                else:
                    continue
                if player is not None and player.poll() is None:
                    player.terminate()
                    player.wait()
                player = subprocess.Popen(["aplay", "-q", str(AUDIO / clip)])
    except KeyboardInterrupt:
        pass
    finally:
        if player is not None:
            player.wait()


if __name__ == "__main__":
    main()
