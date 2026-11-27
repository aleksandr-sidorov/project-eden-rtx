"""Clean temporary RTX Remix files out of the vanilla GOG install and restore authentic vanilla registry settings.

Run this ONLY after Eden.exe is closed and Remix runtime binaries have been copied to D:\\Projects\\project-eden-rtx\\runtime\\.
"""
import argparse
import os
import shutil
import sys
import winreg

REMIX_FILES_IN_GOG = [
    "d3d8.dll",
    "d3d8to9.dll",
    "d3d9.dll",
    "d3d9.dll.off",
    "NvRemixLauncher32.exe",
    "rtx.conf",
    "Eden.dxvk-cache",
    "ThirdPartyLicenses-bridge.txt",
    "ThirdPartyLicenses-d3d8to9.txt",
    "ThirdPartyLicenses-dxvk.txt",
    "Diagnose_And_Kill_Eden.bat",
    "Kill_Eden.bat",
    "Launch_Eden_GfxSettings.bat",
    "Launch_Eden_NoMovies.bat",
    "Test_NoRemix.bat",
    "metrics.txt",
]

REMIX_DIRS_IN_GOG = [
    ".trex",
    "rtx-remix",
    "_tools",
]

# Authentic vanilla 2001 Project Eden graphics settings (with modern 1920x1080x32 + Hor+ widescreen + full-res textures!)
# Remix overrides DrawFog=0, TEXTURE_LIGHTMAP=0, etc. strictly in memory via d3d8.dll, so vanilla can keep its real lighting & fog!
VANILLA_REGISTRY_VALUES = {
    "Width": 1920,
    "Height": 1080,
    "Pixel": 32,
    "HWTNL": 1,
    "OPTIONAL_DYNAMICLIGHTS": 1,
    "LastFrameEffects": 1,
    "TEXTURE_LIGHTMAP": 1,
    "TEXTURE_BUMP": 1,
    "TEXTURE_ENVIROMENT": 1,
    "TEXTURE_CHARACTER_BUMP": 1,
    "TEXTURE_CHARACTER_ENVIROMENT": 1,
    "LEVELS": 0,
    "Aspect_16_9": 0,
    "CharacterReduction": 65535,
    "DrawFog": 1,
}


def restore_vanilla_registry() -> None:
    base_path = r"Software\Core Design\Project Eden\1.0\GfxHardware"
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, base_path) as hw_key:
            idx = 0
            while True:
                try:
                    guid = winreg.EnumKey(hw_key, idx)
                    idx += 1
                except OSError:
                    break
                hal_path = f"{base_path}\\{guid}\\HAL 888"
                try:
                    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, hal_path, 0, winreg.KEY_SET_VALUE) as hal_key:
                        for name, val in VANILLA_REGISTRY_VALUES.items():
                            winreg.SetValueEx(hal_key, name, 0, winreg.REG_DWORD, val)
                        print(f"  [REG] Restored authentic vanilla settings in HKCU\\{hal_path}")
                except OSError:
                    pass
    except OSError as exc:
        print(f"  [REG] Could not open HKCU\\{base_path}: {exc}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Restore vanilla GOG Project Eden folder and registry.")
    parser.add_argument("--gog-dir", default=r"D:\GOGGames\Project Eden")
    parser.add_argument("--skip-registry", action="store_true")
    args = parser.parse_args()

    gog_dir = os.path.abspath(args.gog_dir)
    if not os.path.isfile(os.path.join(gog_dir, "Eden.exe")):
        print(f"[ERROR] Eden.exe not found in {gog_dir}", file=sys.stderr)
        return 1

    print(f"Cleaning Remix files from vanilla GOG install: {gog_dir}")
    for fn in REMIX_FILES_IN_GOG:
        p = os.path.join(gog_dir, fn)
        if os.path.lexists(p):
            os.remove(p)
            print(f"  [DEL FILE] {fn}")

    for dn in REMIX_DIRS_IN_GOG:
        p = os.path.join(gog_dir, dn)
        if os.path.isdir(p):
            shutil.rmtree(p)
            print(f"  [DEL DIR]  {dn}\\")

    # Leave one clean vanilla -nomovies launcher for Win11 (bypasses broken 2001 MPEG-1 FMVs without touching GOG files)
    bat_path = os.path.join(gog_dir, "Launch_Vanilla_NoMovies.bat")
    with open(bat_path, "w", encoding="ascii") as f:
        f.write('@echo off\r\ncd /d "%~dp0"\r\nstart "" "%~dp0Eden.exe" -nomovies\r\n')
    print(f"  [WRITE]    Launch_Vanilla_NoMovies.bat")

    if not args.skip_registry:
        restore_vanilla_registry()

    print("Vanilla GOG Project Eden restored cleanly!")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
