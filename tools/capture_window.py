import ctypes
import sys
import time
from ctypes import wintypes

from PIL import ImageGrab

user32 = ctypes.windll.user32


def find_windows(substr):
    result = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def enum_proc(hwnd, lparam):
        if not user32.IsWindowVisible(hwnd):
            return True
        n = user32.GetWindowTextLengthW(hwnd)
        if n <= 0:
            return True
        buf = ctypes.create_unicode_buffer(n + 1)
        user32.GetWindowTextW(hwnd, buf, n + 1)
        if substr.lower() in buf.value.lower():
            rect = wintypes.RECT()
            user32.GetWindowRect(hwnd, ctypes.byref(rect))
            result.append((hwnd, buf.value, rect))
        return True

    user32.EnumWindows(enum_proc, 0)
    return result


def main():
    substr = sys.argv[1] if len(sys.argv) > 1 else "Sprite Explorer"
    out = sys.argv[2] if len(sys.argv) > 2 else "shot.png"
    wins = find_windows(substr)
    for w in wins:
        print("window:", hex(w[0]), w[1], (w[2].left, w[2].top, w[2].right, w[2].bottom))
    if not wins:
        print("no window found")
        return 1
    # pick first visible with reasonable size
    hwnd, title, r = wins[0]
    user32.ShowWindow(hwnd, 9)
    user32.SetWindowPos(hwnd, -1, 0, 0, 0, 0, 0x0001 | 0x0002 | 0x0040)
    user32.SetForegroundWindow(hwnd)
    time.sleep(0.6)
    rect = wintypes.RECT()
    user32.GetWindowRect(hwnd, ctypes.byref(rect))
    img = ImageGrab.grab(bbox=(rect.left, rect.top, rect.right, rect.bottom))
    img.save(out)
    print("saved", out, img.size)
    return 0


if __name__ == "__main__":
    sys.exit(main())
