#!/usr/bin/env python3
"""Hunt for a TI Stellaris serial bootloader / binary service protocol on the
LM3S800 UART.

Continuously sends the autobaud sync pattern (0x55 0x55) and watches for the
bootloader's single-byte ACK (0xCC) or NAK (0x33). If a sync is detected it follows
up with PING and GET_STATUS.

READ-ONLY BY DESIGN. Only these commands can ever be sent:
    PING       (0x20) - no side effects
    GET_STATUS (0x23) - no side effects
DOWNLOAD, SEND_DATA, ERASE, RUN and RESET are deliberately not implemented, so this
script cannot modify or erase the MCU's flash.
"""
import argparse, datetime, os, sys, time
import serial

PORT = "/dev/cu.usbserial-0001"
LOGDIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "logs")

SYNC = b"\x55\x55"
ACK, NAK = 0xCC, 0x33
CMD_PING, CMD_GET_STATUS = 0x20, 0x23


def packet(*data: int) -> bytes:
    """TI bootloader packet: [size][checksum][data...]"""
    body = bytes(data)
    size = len(body) + 2
    checksum = sum(body) & 0xFF
    return bytes([size, checksum]) + body


def is_texty(b: bytes) -> bool:
    """True if the chunk looks like the firmware's ASCII debug output.

    0x33 is ASCII '3' and 0xCC never appears in text, so a bare 0x33 inside a
    printable chunk (e.g. "Switch to MP3") is debug output, not a bootloader NAK.
    """
    if not b:
        return False
    printable = sum(1 for c in b if 32 <= c < 127 or c in (9, 10, 13))
    return printable / len(b) > 0.9


def render(b: bytes) -> str:
    return "".join(chr(c) if (32 <= c < 127 or c in (10, 13, 9)) else f"\\x{c:02x}"
                   for c in b)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-p", "--port", default=PORT)
    ap.add_argument("-b", "--baud", type=int, default=115200)
    ap.add_argument("-s", "--seconds", type=float, default=90)
    ap.add_argument("-t", "--tag", default="")
    ap.add_argument("--interval", type=float, default=0.02,
                    help="seconds between sync bursts")
    ap.add_argument("--wait-text", default="",
                    help="listen (sending nothing) until this string appears, then "
                         "start blasting. Proves the trigger action actually happened.")
    ap.add_argument("--wait-timeout", type=float, default=240)
    a = ap.parse_args()

    os.makedirs(LOGDIR, exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    path = os.path.join(LOGDIR, f"{stamp}-bl{('-' + a.tag) if a.tag else ''}.log")

    rx = bytearray()
    found_at = None
    t0 = time.time()

    with serial.Serial(a.port, a.baud, timeout=0) as ser, open(path, "w") as log:
        ser.dtr = False
        ser.rts = False
        ser.reset_input_buffer()
        if a.wait_text:
            print(f"[waiting up to {a.wait_timeout:.0f}s for {a.wait_text!r} -- "
                  f"do the trigger action now; nothing is being sent yet]", flush=True)
            seen = bytearray()
            deadline = time.time() + a.wait_timeout
            while time.time() < deadline:
                seen += ser.read(1024)
                if a.wait_text.encode() in seen:
                    break
                time.sleep(0.02)
            if a.wait_text.encode() not in seen:
                msg = (f"ABORT: never saw {a.wait_text!r} "
                       f"({len(seen)} bytes: {render(bytes(seen))!r}). "
                       f"The trigger did not happen, so a negative result would be "
                       f"meaningless. Nothing was sent.")
                print(msg); log.write(msg + "\n")
                return 1
            msg = f"[trigger confirmed: {render(bytes(seen))!r}]"
            print(msg, flush=True); log.write(msg + "\n")
            t0 = time.time()

        print(f"[blasting 0x55 0x55 @ {a.baud} for {a.seconds:.0f}s]", flush=True)

        while time.time() - t0 < a.seconds:
            ser.write(SYNC)
            time.sleep(a.interval)
            chunk = ser.read(1024)
            if not chunk:
                continue
            el = time.time() - t0
            rx += chunk
            line = f"[{el:7.2f}] {len(chunk):>4}B {render(chunk)!r}"
            print(line, flush=True); log.write(line + "\n"); log.flush()
            hit = ACK in chunk or (NAK in chunk and not is_texty(chunk))
            if found_at is None and hit:
                found_at = el
                tag = "ACK 0xCC" if ACK in chunk else "NAK 0x33"
                msg = f"*** {tag} at t={el:.2f}s -- possible bootloader, following up"
                print(msg, flush=True); log.write(msg + "\n")
                for name, cmd in (("PING", CMD_PING), ("GET_STATUS", CMD_GET_STATUS)):
                    ser.write(packet(cmd)); ser.flush()
                    time.sleep(0.4)
                    r = ser.read(1024)
                    out = f"    {name}: {render(r)!r}"
                    print(out, flush=True); log.write(out + "\n"); log.flush()

        summary = (f"\n{len(rx)} bytes received total. "
                   + (f"Sync response seen at t={found_at:.2f}s." if found_at
                      else "No 0xCC/0x33 seen -- no bootloader responding in this state."))
        print(summary); log.write(summary + "\n")
    print(f"saved {path}")


if __name__ == "__main__":
    sys.exit(main() or 0)
