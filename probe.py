#!/usr/bin/env python3
"""Probe the LM3S800 UART for an interactive console.

Sends only passive, non-destructive probes (bare newlines and help requests).
Nothing here writes config, resets, or erases anything.
"""
import argparse, datetime, os, sys, time
import serial

PORT = "/dev/cu.usbserial-0001"
LOGDIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "logs")

# (label, bytes to send). Deliberately limited to inert queries.
PROBES = [
    ("bare CR",        b"\r"),
    ("bare LF",        b"\n"),
    ("CRLF",           b"\r\n"),
    ("?",              b"?\r\n"),
    ("help",           b"help\r\n"),
    ("h",              b"h\r\n"),
    ("HELP",           b"HELP\r\n"),
    ("menu",           b"menu\r\n"),
    ("version",        b"version\r\n"),
    ("status",         b"status\r\n"),
    ("ESC",            b"\x1b\r\n"),
    ("ctrl-C",         b"\x03"),
    ("tab",            b"\t"),
]


def render(b: bytes) -> str:
    return "".join(chr(c) if (32 <= c < 127 or c in (10, 13, 9)) else f"\\x{c:02x}"
                   for c in b)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-p", "--port", default=PORT)
    ap.add_argument("-b", "--baud", type=int, default=115200)
    ap.add_argument("-w", "--wait", type=float, default=1.2,
                    help="seconds to listen after each probe")
    ap.add_argument("--settle", type=float, default=0.0,
                    help="seconds to listen before probing (catch a boot log first)")
    ap.add_argument("--wait-boot", type=float, default=0.0,
                    help="wait up to N s for a boot log, then probe once it goes quiet. "
                         "Aborts if no boot log arrives -- that means the RX path is broken.")
    a = ap.parse_args()

    os.makedirs(LOGDIR, exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    path = os.path.join(LOGDIR, f"{stamp}-probe.log")
    hits = []

    with serial.Serial(a.port, a.baud, timeout=0.1) as ser, open(path, "w") as log:
        ser.dtr = False
        ser.rts = False

        def listen(seconds):
            buf = bytearray()
            end = time.time() + seconds
            while time.time() < end:
                buf += ser.read(1024)
            return bytes(buf)

        if a.wait_boot:
            print(f"[waiting up to {a.wait_boot:.0f}s for a boot log -- "
                  f"power-cycle the board at the DC connector now]", flush=True)
            deadline = time.time() + a.wait_boot
            boot = bytearray()
            while time.time() < deadline and not boot:
                boot += ser.read(1024)
            if not boot:
                msg = ("ABORT: no boot log seen. The RX path is broken -- check the "
                       "adapter RX wire to board TXD and the GND connection. "
                       "Probe results would be meaningless, so nothing was sent.")
                print(msg); log.write(msg + "\n")
                return 1
            quiet = time.time() + 3.0
            while time.time() < quiet:
                chunk = ser.read(1024)
                if chunk:
                    boot += chunk
                    quiet = time.time() + 3.0
            msg = f"[boot log] {len(boot)} bytes:\n{render(bytes(boot))}"
            print(msg, flush=True); log.write(msg + "\n")
            print("[RX path confirmed -- starting probes]\n", flush=True)

        if a.settle:
            pre = listen(a.settle)
            msg = f"[settle {a.settle}s] {len(pre)} bytes: {render(pre)!r}"
            print(msg); log.write(msg + "\n")

        ser.reset_input_buffer()
        for label, payload in PROBES:
            ser.write(payload); ser.flush()
            resp = listen(a.wait)
            line = f"[{label:<9}] sent {payload!r:<12} -> {len(resp):>4} bytes: {render(resp)!r}"
            print(line, flush=True); log.write(line + "\n"); log.flush()
            if resp:
                hits.append((label, resp))

    print(f"\nsaved {path}")
    if hits:
        print(f"RESPONSES from {len(hits)} probe(s) -- the port is bidirectional:")
        for label, r in hits:
            print(f"  {label}: {render(r)!r}")
    else:
        print("No response to any probe. Either the pad is not the MCU's RX, "
              "the firmware never reads it, or there is no console.")


if __name__ == "__main__":
    sys.exit(main() or 0)
