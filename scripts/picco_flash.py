#!/usr/bin/env python3
"""Install an application image on a BOOX Picco over USB, application slot only.

    python3 scripts/picco_flash.py .pio/build/picco/firmware.bin          # checks only
    python3 scripts/picco_flash.py .pio/build/picco/firmware.bin --write  # checks, then writes

The Picco keeps its vendor bootloader, partition table, otadata, NVS and the
`safeboot` recovery image: this writes the stock `app` slot and nothing else.
It refuses to write unless the device is an ESP32-S3 whose partition table has
that slot where partitions_picco.csv says it is, and the image is a Picco build
that fits.

The device's USB link drops on long transfers, so the image goes in pieces,
each one retried on its own, and the result is checked against the file by a
hash computed on the device.

Reaching the device: from the stock firmware, System Recovery (hold Power and
Volume Up for about ten seconds); from this firmware, plug it in while it is
awake, or hold both volume keys while it starts to return to that recovery.
"""
import argparse
import glob
import hashlib
import os
import struct
import subprocess
import sys
import tempfile
import time

APP_OFFSET = 0xE0000
APP_SIZE = 0xE70000
TABLE_OFFSET = 0x8000
PIECE = 0x40000  # 256 KiB, a multiple of the 4 KiB erase sector
TRIES = 12
BOARD_TAG = b"CROSSPOINT-BOARD-V1:picco;"
ESP32S3_CHIP_ID = 9


def find_port(wanted):
    if wanted:
        return wanted
    ports = sorted(glob.glob("/dev/cu.usbmodem*"))
    return ports[0] if ports else None


def esptool(port, *args, timeout=180):
    return subprocess.run(
        ["esptool", "--chip", "esp32s3", "--port", port, "--after", "no-reset", *args],
        capture_output=True, text=True, timeout=timeout,
    )


def retried(what, wanted_port, run, ok):
    """Runs `run(port)` until `ok(result)`; the port can change name between tries."""
    last = ""
    for attempt in range(1, TRIES + 1):
        port = find_port(wanted_port)
        if not port:
            last = "no serial port"
            time.sleep(3)
            continue
        try:
            result = run(port)
        except subprocess.TimeoutExpired:
            last = "timed out"
            continue
        if ok(result):
            if attempt > 1:
                print(f"  {what}: ok on try {attempt}", flush=True)
            return result
        lines = (result.stdout + result.stderr).strip().splitlines()
        last = lines[-1][:140] if lines else "no output"
        time.sleep(1.5)
    sys.exit(f"{what}: gave up after {TRIES} tries ({last})")


def check_image(path):
    data = open(path, "rb").read()
    if len(data) < 24 or data[0] != 0xE9:
        sys.exit("image: not an ESP application image (bad magic)")
    chip_id = struct.unpack("<H", data[12:14])[0]
    if chip_id != ESP32S3_CHIP_ID:
        sys.exit(f"image: built for chip id {chip_id}, the Picco is an ESP32-S3 ({ESP32S3_CHIP_ID})")
    if BOARD_TAG not in data:
        sys.exit("image: no Picco board tag in it; this is a build for another device")
    if len(data) > APP_SIZE:
        sys.exit(f"image: {len(data)} bytes does not fit the {APP_SIZE} byte app slot")
    return data


def parse_table(raw):
    entries = []
    for at in range(0, len(raw), 32):
        entry = raw[at:at + 32]
        if entry[:2] != b"\xAA\x50":
            break
        kind, subtype, offset, size = struct.unpack("<BBII", entry[2:12])
        label = entry[12:28].split(b"\0")[0].decode("ascii", "replace")
        entries.append((label, kind, subtype, offset, size))
    return entries


def check_device(wanted_port, work):
    result = retried("flash id", wanted_port, lambda p: esptool(p, "flash-id"),
                     lambda r: r.returncode == 0 and "Detected flash size" in r.stdout)
    if "ESP32-S3" not in result.stdout:
        sys.exit("device: not an ESP32-S3")
    if "Detected flash size: 16MB" not in result.stdout:
        sys.exit("device: flash is not 16 MB")
    table_file = os.path.join(work, "table.bin")
    retried("partition table", wanted_port,
            lambda p: esptool(p, "read-flash", hex(TABLE_OFFSET), "0x1000", table_file),
            lambda r: r.returncode == 0 and os.path.exists(table_file) and os.path.getsize(table_file) == 0x1000)
    entries = parse_table(open(table_file, "rb").read())
    for label, kind, subtype, offset, size in entries:
        print(f"  {label:<9} type {kind} subtype {subtype:#04x}  {offset:#08x}  {size:#08x}")
    app = [e for e in entries if e[1] == 0 and e[2] == 0x10]
    if len(app) != 1 or app[0][3] != APP_OFFSET or app[0][4] != APP_SIZE:
        sys.exit("device: its partition table does not have the stock Picco app slot; nothing written")
    if not any(e[1] == 0 and e[2] == 0x00 for e in entries):
        sys.exit("device: no factory recovery partition in its table; nothing written")


def write_image(wanted_port, data, work):
    total = len(data)
    for start in range(0, total, PIECE):
        piece = data[start:start + PIECE]
        piece_file = os.path.join(work, f"piece-{start:08x}.bin")
        open(piece_file, "wb").write(piece)
        address = APP_OFFSET + start
        retried(f"write {address:#08x}", wanted_port,
                lambda p: esptool(p, "write-flash", "--flash-mode", "keep", "--flash-freq", "keep", "--flash-size",
                                  "keep", hex(address), piece_file),
                lambda r: r.returncode == 0 and "Hash of data verified" in r.stdout)
        done = min(start + PIECE, total)
        print(f"  {done * 100 // total:3d}%  {done}/{total} bytes", flush=True)


def verify_image(wanted_port, path):
    retried("verify", wanted_port,
            lambda p: esptool(p, "verify-flash", hex(APP_OFFSET), path, timeout=300),
            lambda r: r.returncode == 0 and "Verification successful" in r.stdout)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("image")
    parser.add_argument("--port")
    parser.add_argument("--write", action="store_true", help="write the image (default: checks only)")
    args = parser.parse_args()

    data = check_image(args.image)
    print(f"image: {len(data)} bytes, sha256 {hashlib.sha256(data).hexdigest()[:16]}, Picco build")
    with tempfile.TemporaryDirectory() as work:
        print("device:")
        check_device(args.port, work)
        if not args.write:
            print("checks passed; nothing written (pass --write to install)")
            return
        print(f"writing the app slot at {APP_OFFSET:#x}:")
        write_image(args.port, data, work)
        print("verifying:")
        verify_image(args.port, args.image)
    print("done. The device is still in its loader: hold Power to restart it.")


if __name__ == "__main__":
    main()
