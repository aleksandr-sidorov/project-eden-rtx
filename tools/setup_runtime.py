"""Set up the isolated runtime/ workspace using NTFS junctions & hardlinks.

Keeps the vanilla GOG Project Eden folder 100% untouched:
- Read-only game asset dirs (Levels, Images, Sounds, Movies) -> NTFS directory junctions (zero extra disk space, no admin needed)
- Eden.exe, title.edf -> NTFS file hardlinks (same drive D:, no admin needed; Windows loads Remix DLLs from runtime/)
- SAVED GAMES -> separate runtime/SAVED GAMES directory so Remix test saves never touch vanilla saves
- runtime/rtx-remix/mods/eden_base -> NTFS junction directly to repo mod/ (live-synced with Git & Remix Toolkit)
- runtime/rtx.conf -> NTFS hardlink directly to repo config/rtx.conf
- runtime/.trex/bridge.conf -> NTFS hardlink directly to repo config/bridge.conf
"""
import argparse
import os
import shutil
import subprocess
import sys

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUNTIME_DIR = os.path.join(REPO_ROOT, "runtime")

VANILLA_DIRS = ["Levels", "Images", "Sounds", "Movies"]
VANILLA_FILES = ["Eden.exe", "title.edf"]


def make_junction(link_path: str, target_path: str) -> None:
    if os.path.lexists(link_path):
        # Remove existing junction/symlink safely without deleting target contents
        if os.path.isdir(link_path) and os.path.islink(link_path):
            os.rmdir(link_path)
        else:
            try:
                # Windows directory junction check via rmdir (only removes junction reparse point, never recurses)
                os.rmdir(link_path)
            except OSError:
                print(f"  [SKIP] {link_path} already exists as a non-empty directory")
                return
    os.makedirs(os.path.dirname(link_path), exist_ok=True)
    r = subprocess.run(["cmd", "/c", "mklink", "/J", link_path, target_path], capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f"mklink /J failed: {r.stderr or r.stdout}")
    print(f"  [JUNCTION] {link_path} -> {target_path}")


def make_hardlink(link_path: str, target_path: str) -> None:
    os.makedirs(os.path.dirname(link_path), exist_ok=True)
    if os.path.lexists(link_path):
        try:
            if os.path.samefile(link_path, target_path):
                print(f"  [OK]       {link_path} already hardlinked")
                return
        except OSError:
            pass
        os.remove(link_path)
    try:
        os.link(target_path, link_path)
        print(f"  [HARDLINK] {link_path} -> {target_path}")
    except OSError as exc:
        # Cross-volume fallback (e.g. if GOG is on another drive): copy file
        shutil.copy2(target_path, link_path)
        print(f"  [COPY]     {link_path} <- {target_path} (cross-volume fallback: {exc})")


def main() -> int:
    parser = argparse.ArgumentParser(description="Wire up isolated runtime/ folder for Project Eden RTX Remix.")
    parser.add_argument("--gog-dir", default=r"D:\GOGGames\Project Eden", help="Path to untouched vanilla GOG Project Eden install")
    args = parser.parse_args()

    gog_dir = os.path.abspath(args.gog_dir)
    if not os.path.isfile(os.path.join(gog_dir, "Eden.exe")):
        print(f"[ERROR] Eden.exe not found in: {gog_dir}", file=sys.stderr)
        return 1

    print(f"Setting up isolated runtime at: {RUNTIME_DIR}")
    print(f"Linking read-only game data from: {gog_dir}")
    os.makedirs(RUNTIME_DIR, exist_ok=True)
    os.makedirs(os.path.join(RUNTIME_DIR, "SAVED GAMES"), exist_ok=True)
    os.makedirs(os.path.join(RUNTIME_DIR, "rtx-remix", "captures"), exist_ok=True)
    os.makedirs(os.path.join(RUNTIME_DIR, "rtx-remix", "logs"), exist_ok=True)
    os.makedirs(os.path.join(RUNTIME_DIR, "rtx-remix", "mods"), exist_ok=True)

    for d in VANILLA_DIRS:
        src = os.path.join(gog_dir, d)
        if os.path.isdir(src):
            make_junction(os.path.join(RUNTIME_DIR, d), src)

    for f in VANILLA_FILES:
        src = os.path.join(gog_dir, f)
        if os.path.isfile(src):
            make_hardlink(os.path.join(RUNTIME_DIR, f), src)

    # Link repo mod/ and configs directly into runtime/
    make_junction(os.path.join(RUNTIME_DIR, "rtx-remix", "mods", "eden_base"), os.path.join(REPO_ROOT, "mod"))
    make_hardlink(os.path.join(RUNTIME_DIR, "rtx.conf"), os.path.join(REPO_ROOT, "config", "rtx.conf"))

    trex_dir = os.path.join(RUNTIME_DIR, ".trex")
    if os.path.isdir(trex_dir):
        make_hardlink(os.path.join(trex_dir, "bridge.conf"), os.path.join(REPO_ROOT, "config", "bridge.conf"))
    else:
        print("  [NOTE] runtime\\.trex not found yet — extract official RTX Remix 1.6.1 x86 into runtime\\, then re-run.")

    # Status check of required Remix runtime binaries
    missing = [b for b in ["d3d8.dll", "d3d8to9.dll", "d3d9.dll", "NvRemixLauncher32.exe", os.path.join(".trex", "d3d9.dll")]
               if not os.path.isfile(os.path.join(RUNTIME_DIR, b))]
    if missing:
        print("\nMissing binaries in runtime/:")
        for m in missing:
            print(f"  - {m}")
        print("Build d3d8.dll via src\\d3d8_shim\\build.bat and extract RTX Remix 1.6.1 x86 into runtime\\.")
    else:
        print("\nAll required Remix runtime binaries are present! Launch with Launch_Remix.bat.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
