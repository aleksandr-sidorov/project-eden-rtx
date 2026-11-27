"""Apply the 2-byte DirectInput 7 startup hang fix to RTX Remix 1.6.1 x86 d3d9.dll.

Upstream bug report: https://github.com/NVIDIAGameWorks/rtx-remix/issues/1136

Root cause:
  Remix 1.6.1's x86 bridge client calls IDirectInputDevice::GetDeviceData with
  cbObjectData = 20 (0x14, sizeof(DIDEVICEOBJECTDATA) for DX8), but Project Eden
  uses DirectInput 7 where sizeof(DIDEVICEOBJECTDATA) == 16 (0x10). dinput.dll
  returns DIERR_INVALIDPARAM in a tight retry loop (100% CPU hang on startup).

Patch (exact file offsets in official Remix 1.6.1 x86 d3d9.dll):
  - 0x59f62: 0x14 -> 0x10
  - 0x59f91: 0x14 -> 0x10
"""
import argparse
import hashlib
import os
import shutil
import sys

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_DLL = os.path.join(REPO_ROOT, "runtime", "d3d9.dll")
PATCH_OFFSETS = (0x59F62, 0x59F91)


def main() -> int:
    parser = argparse.ArgumentParser(description="Verify or apply the Remix 1.6.1 DirectInput 7 2-byte fix.")
    parser.add_argument("--dll", default=DEFAULT_DLL, help="Path to runtime\\d3d9.dll")
    parser.add_argument("--check-only", action="store_true", help="Only verify status without modifying")
    args = parser.parse_args()

    if not os.path.isfile(args.dll):
        print(f"[ERROR] File not found: {args.dll}", file=sys.stderr)
        return 1

    with open(args.dll, "rb") as f:
        data = bytearray(f.read())

    sha = hashlib.sha256(data).hexdigest()
    vals = [data[off] for off in PATCH_OFFSETS]
    print(f"Target:  {args.dll}")
    print(f"SHA-256: {sha}")
    print(f"Bytes at {[hex(o) for o in PATCH_OFFSETS]}: {[hex(v) for v in vals]}")

    if vals == [0x10, 0x10]:
        print("[OK] DirectInput 7 fix is ALREADY applied.")
        return 0

    if vals != [0x14, 0x14]:
        print("[ERROR] Unexpected bytes at patch offsets! This may not be RTX Remix 1.6.1 x86 d3d9.dll.", file=sys.stderr)
        return 2

    if args.check_only:
        print("[NEEDS PATCH] Unpatched Remix 1.6.1 d3d9.dll detected.")
        return 3

    bak = args.dll + ".orig"
    if not os.path.exists(bak):
        shutil.copy2(args.dll, bak)
        print(f"Backup saved to: {bak}")

    for off in PATCH_OFFSETS:
        data[off] = 0x10

    with open(args.dll, "wb") as f:
        f.write(data)

    print(f"[PATCHED] Applied DI7 fix successfully. New SHA-256: {hashlib.sha256(data).hexdigest()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
