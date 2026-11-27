"""DPI-aware windowed launcher for Project Eden RTX Remix (runs strictly out of runtime/)."""
import ctypes
import ctypes.wintypes as wt
import os
import subprocess
import sys
import time

TARGET_W = int(sys.argv[1]) if len(sys.argv) > 1 else 1920
TARGET_H = int(sys.argv[2]) if len(sys.argv) > 2 else 1080
EXTRA_ARGS = sys.argv[3:] if len(sys.argv) > 3 else ["-nomovies"]

user32 = ctypes.WinDLL("user32", use_last_error=True)

# Per-Monitor DPI Aware v2 so 1920x1080 is exact physical pixels on a 4K display
try:
    user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
except Exception:
    try:
        user32.SetProcessDPIAware()
    except Exception:
        pass

GWL_STYLE = -16
GWL_EXSTYLE = -20
SWP_NOZORDER = 0x0004
SWP_SHOWWINDOW = 0x0040

user32.FindWindowW.argtypes = [wt.LPCWSTR, wt.LPCWSTR]
user32.FindWindowW.restype = wt.HWND
user32.GetWindowThreadProcessId.argtypes = [wt.HWND, ctypes.POINTER(wt.DWORD)]
user32.GetWindowThreadProcessId.restype = wt.DWORD
user32.GetClientRect.argtypes = [wt.HWND, ctypes.POINTER(wt.RECT)]
user32.GetWindowLongW.argtypes = [wt.HWND, ctypes.c_int]
user32.GetWindowLongW.restype = wt.LONG
user32.AdjustWindowRectEx.argtypes = [ctypes.POINTER(wt.RECT), wt.DWORD, wt.BOOL, wt.DWORD]
user32.SetWindowPos.argtypes = [wt.HWND, wt.HWND, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, wt.UINT]
user32.IsWindow.argtypes = [wt.HWND]
user32.IsWindow.restype = wt.BOOL


def resize_hwnd(hwnd, target_w: int, target_h: int) -> bool:
    crect = wt.RECT()
    user32.GetClientRect(hwnd, ctypes.byref(crect))
    cw = crect.right - crect.left
    ch = crect.bottom - crect.top
    if cw == target_w and ch == target_h:
        return False
    style = user32.GetWindowLongW(hwnd, GWL_STYLE)
    exstyle = user32.GetWindowLongW(hwnd, GWL_EXSTYLE)
    rect = wt.RECT(0, 0, target_w, target_h)
    user32.AdjustWindowRectEx(ctypes.byref(rect), style, False, exstyle)
    win_w = rect.right - rect.left
    win_h = rect.bottom - rect.top
    user32.SetWindowPos(hwnd, None, 80, 60, win_w, win_h, SWP_NOZORDER | SWP_SHOWWINDOW)
    return True


def main() -> None:
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    runtime_dir = os.path.join(repo_root, "runtime")
    exe_path = os.path.join(runtime_dir, "Eden.exe")
    proc = subprocess.Popen([exe_path, *EXTRA_ARGS], cwd=runtime_dir)

    deadline = time.time() + 20.0
    hwnd_found = None
    resized_once = False
    while time.time() < deadline:
        if proc.poll() is not None:
            return
        hwnd = user32.FindWindowW("EDEN_WINDOW", None) or user32.FindWindowW(None, "Eden")
        if hwnd:
            pid = wt.DWORD(0)
            user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
            if pid.value == proc.pid:
                hwnd_found = hwnd
                if resize_hwnd(hwnd, TARGET_W, TARGET_H):
                    resized_once = True
                if resized_once and time.time() > deadline - 12.0:
                    break
        time.sleep(0.05)

    if hwnd_found and user32.IsWindow(hwnd_found):
        time.sleep(2.5)
        if user32.IsWindow(hwnd_found):
            resize_hwnd(hwnd_found, TARGET_W, TARGET_H)


if __name__ == "__main__":
    main()
