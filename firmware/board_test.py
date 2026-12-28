"""Ask the board test (board_test.yaml) to run one test and show its answer.

usage: board_test.py PORT LETTER      (./launch.sh board does this for you)
exit code: 0 pass, 1 fail, 2 look and decide, 3 no answer, 4 port error, 5 the board restarted
"""
import re
import sys
import time

import serial

LINE = re.compile(r"\[I\]\[test:\d+\]: (.*)")
ANSI = re.compile(r"\x1b\[[0-9;]*m")
LONGEST = 45  # seconds: the button test may take 30


def main():
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    except AttributeError:
        pass
    port_name, key = sys.argv[1], sys.argv[2]
    port = serial.Serial()
    port.port, port.baudrate, port.timeout = port_name, 115200, 0.1
    port.dtr = port.rts = False  # on other adapters these lines reset the ESP32
    try:
        port.open()
    except (serial.SerialException, OSError) as err:
        print(f"     {err}")
        return 4

    buf = b""

    def lines(seconds):
        """Test lines from the board until the time is up."""
        nonlocal buf
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            buf += port.read(256)
            while b"\n" in buf:
                raw, buf = buf.split(b"\n", 1)
                m = LINE.search(ANSI.sub("", raw.decode("utf-8", "replace")))
                if m:
                    yield m.group(1).rstrip()

    try:
        # is the board test there? (it may still be starting)
        for _ in range(5):
            port.write(b"h")
            if any(text.startswith("READY") for text in iter_until(lines(1.2), "READY")):
                break
        else:
            return 3
        if key == "h":
            return 0
        port.write(key.encode())
        for text in lines(LONGEST):
            if text == "BOOT":
                return 5
            if text.startswith("READY"):
                continue
            if text.startswith(f"DONE {key} "):
                return {"PASS": 0, "FAIL": 1}.get(text.split()[-1], 2)
            print(f"     {text}")
        return 3
    except KeyboardInterrupt:
        try:
            port.write(b"x")  # stop motors, servos and buzzer
        except (serial.SerialException, OSError):
            pass
        print("     stopped")
        return 6
    except (serial.SerialException, OSError) as err:
        print(f"     {err}")
        return 5
    finally:
        port.close()


def iter_until(texts, start):
    for text in texts:
        yield text
        if text.startswith(start):
            return


if __name__ == "__main__":
    sys.exit(main())
