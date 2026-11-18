"""Run OpenOCD on the Raspberry Pi that is wired to the speaker's JTAG header (P210).

The Pi is reached over SSH: set NOCS_PI=user@host (default pi@raspberrypi.local). Each run
copies the OpenOCD config, a Tcl script and any data files into ~/nocs-jtag on the Pi and
runs OpenOCD there. The Pi needs `openocd` installed (`sudo apt install openocd`), and the
SSH user needs GPIO access (the default user on Raspberry Pi OS has it).
"""
import os, subprocess, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PI = os.environ.get("NOCS_PI", "pi@raspberrypi.local")
PI_DIR = "nocs-jtag"
CFG = os.path.join(HERE, "openocd-pi-lm3s800.cfg")
BACKUP = os.path.join(ROOT, "backup", "lm3s800-flash.bin")

# SHA-256 of 0x0000-0xFBFF (bootloader + application + DSP image) of the firmware this
# patch is written for: "nocs Firmware Version is vM1.0, Update Time is 2011-11-10".
# The settings page (0xFC00-0xFFFF) differs between units and is not included.
KNOWN_CODE_SHA256 = "4bc4c9ed9b93e63ab670334fdc5d1d2eaa0933e2e8da7c56fd32424e8779c417"
CODE_END = 0xFC00


def code_sha256(image: bytes) -> str:
    import hashlib
    return hashlib.sha256(image[:CODE_END]).hexdigest()


def _ssh(cmd: str, **kw):
    return subprocess.run(["ssh", "-o", "BatchMode=yes", PI, cmd], **kw)


def openocd(tcl: str, files: dict = None, timeout: int = 300) -> str:
    """Upload config + script (+ files) and run OpenOCD on the Pi; returns its output."""
    with tempfile.TemporaryDirectory() as td:
        paths = [CFG]
        script = os.path.join(td, "run.tcl")
        open(script, "w").write(tcl)
        paths.append(script)
        for name, data in (files or {}).items():
            p = os.path.join(td, name)
            open(p, "wb").write(data)
            paths.append(p)
        _ssh(f"mkdir -p {PI_DIR}", check=True)
        subprocess.run(["scp", "-q", "-o", "BatchMode=yes", *paths, f"{PI}:{PI_DIR}/"], check=True)
    r = _ssh(f"cd {PI_DIR} && openocd -f openocd-pi-lm3s800.cfg -f run.tcl 2>&1",
             capture_output=True, text=True, timeout=timeout)
    return r.stdout


def fetch(remote_name: str, local_path: str):
    subprocess.run(["scp", "-q", "-o", "BatchMode=yes", f"{PI}:{PI_DIR}/{remote_name}", local_path],
                   check=True)
