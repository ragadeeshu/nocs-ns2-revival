#!/usr/bin/env python3
"""Listen-only UART capture for the NOCS NS2 LM3S800 boot log.

Usage:
  ./capture.py                      # 115200, log to logs/<timestamp>-115200.log
  ./capture.py -b 57600 -t aux      # tag the run
  ./capture.py --scan               # walk the baud list, power-cycle between each

Wiring (listen-only): adapter GND -> board GND, adapter RX -> board TXD.
Leave the adapter's 3.3V disconnected; the board powers itself.
"""
import argparse, datetime, os, re, sys, time
import serial

PORT = "/dev/cu.usbserial-0001"
BAUDS = [115200, 57600, 38400, 9600, 230400, 19200, 460800]
LOGDIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "logs")


def printable_ratio(data: bytes) -> float:
    if not data:
        return 0.0
    ok = sum(1 for b in data if 32 <= b < 127 or b in (9, 10, 13))
    return ok / len(data)


def render(chunk: bytes) -> str:
    return "".join(chr(b) if (32 <= b < 127 or b in (10, 13, 9)) else f"\\x{b:02x}"
                   for b in chunk)


def capture(port, baud, seconds, tag, quiet=False, ts=False):
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    base = os.path.join(LOGDIR, f"{stamp}-{baud}" + (f"-{tag}" if tag else ""))
    raw_path, txt_path = base + ".bin", base + ".log"
    total = bytearray()
    t0 = time.time()
    with serial.Serial(port, baud, timeout=0.1) as ser, \
         open(raw_path, "wb") as raw, open(txt_path, "w") as txt:
        ser.dtr = False
        ser.rts = False
        ser.reset_input_buffer()
        if not quiet:
            print(f"[listening @ {baud} 8N1 for {seconds}s -- power-cycle the board NOW]",
                  file=sys.stderr, flush=True)
        while time.time() - t0 < seconds:
            chunk = ser.read(4096)
            if not chunk:
                continue
            total += chunk
            raw.write(chunk); raw.flush()
            s = render(chunk)
            if ts:
                s = re.sub(r"(?<=\n)(?=.)", lambda m: f"[{time.time()-t0:7.2f}] ", s)
                if s and not s.startswith("["):
                    s = f"[{time.time()-t0:7.2f}] " + s
            txt.write(s); txt.flush()
            if not quiet:
                sys.stdout.write(s); sys.stdout.flush()
    if not total:
        os.remove(raw_path); os.remove(txt_path)
    return total, (raw_path if total else None)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-p", "--port", default=PORT)
    ap.add_argument("-b", "--baud", type=int, default=115200)
    ap.add_argument("-t", "--tag", default="")
    ap.add_argument("-s", "--seconds", type=float, default=20)
    ap.add_argument("--ts", action="store_true",
                    help="prefix each line with elapsed seconds since capture start")
    ap.add_argument("--scan", action="store_true",
                    help="try each baud in turn; power-cycle the board for each pass")
    a = ap.parse_args()
    os.makedirs(LOGDIR, exist_ok=True)

    if not a.scan:
        data, path = capture(a.port, a.baud, a.seconds, a.tag, ts=a.ts)
        print(f"\n--- {len(data)} bytes, printable {printable_ratio(data):.0%}"
              + (f", saved {path}" if path else ", nothing captured"), file=sys.stderr)
        return

    results = []
    for baud in BAUDS:
        input(f"\n>>> power OFF the board, then press Enter to listen @ {baud} ")
        data, _ = capture(a.port, baud, a.seconds, a.tag)
        r = printable_ratio(data)
        results.append((baud, len(data), r))
        print(f"\n--- {baud}: {len(data)} bytes, printable {r:.0%}", file=sys.stderr)
    print("\n=== summary ===", file=sys.stderr)
    for baud, n, r in sorted(results, key=lambda x: (-x[2] * (x[1] > 0), -x[1])):
        print(f"  {baud:>7} : {n:>6} bytes, printable {r:.0%}", file=sys.stderr)


if __name__ == "__main__":
    main()
