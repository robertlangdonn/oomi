"""Stage an Oomi OTA manifest and its detached signature using an existing key."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import struct


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("firmware", type=Path)
    parser.add_argument("release", type=int, help="Increasing release counter")
    parser.add_argument("--key", type=Path, required=True, help="Private signing key")
    parser.add_argument("--output", type=Path, required=True, help="New staging directory")
    args = parser.parse_args()
    if not 0 < args.release <= 0xFFFFFFFF:
        parser.error("release must be a positive 32-bit integer")

    firmware = args.firmware.read_bytes()
    if not 24 <= len(firmware) <= 0x140000 or firmware[0] != 0xE9:
        parser.error("expected a standalone app image that fits Oomi's OTA slot")
    if int.from_bytes(firmware[12:14], "little") != 5 or firmware[32:36] != b"\x32\x54\xcd\xab":
        parser.error("expected an ESP32-C3 application image, not a bootloader or merged image")

    name = f"oomi-{args.release}.bin"
    public_key = subprocess.run(
        ["openssl", "pkey", "-in", str(args.key.resolve()), "-pubout", "-outform", "DER"],
        stdout=subprocess.PIPE, check=True,
    ).stdout
    p256_spki_prefix = bytes.fromhex("3059301306072a8648ce3d020106082a8648ce3d03010703420004")
    if len(public_key) != 91 or not public_key.startswith(p256_spki_prefix):
        parser.error("use an uncompressed P-256 EC signing key")
    manifest = (json.dumps({
        "target": "oomi-esp32-c3-ws29v2",
        "release": args.release,
        "length": len(firmware),
        "sha256": hashlib.sha256(firmware).hexdigest(),
        "path": name,
    }, separators=(",", ":")) + "\n").encode()
    signature = subprocess.run(
        ["openssl", "dgst", "-sha256", "-sign", str(args.key.resolve())],
        input=manifest, stdout=subprocess.PIPE, check=True,
    ).stdout
    local_header = struct.pack(">4sII32s", b"OOM1", args.release, len(firmware),
                               hashlib.sha256(firmware).digest())
    local_signature = subprocess.run(
        ["openssl", "dgst", "-sha256", "-sign", str(args.key.resolve())],
        input=local_header, stdout=subprocess.PIPE, check=True,
    ).stdout
    if not 0 < len(local_signature) <= 80:
        parser.error("unexpected P-256 signature length")
    args.output.mkdir()
    (args.output / "manifest.json").write_bytes(manifest)
    (args.output / "manifest.sig").write_bytes(signature)
    (args.output / name).write_bytes(firmware)
    (args.output / f"oomi-{args.release}.oomi").write_bytes(
        local_header + bytes([len(local_signature)]) + local_signature.ljust(80, b"\0") + firmware)


if __name__ == "__main__":
    main()
