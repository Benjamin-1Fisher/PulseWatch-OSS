"""Integration tests scoped to the PulseWatch window created by this process."""
import ctypes as c
from ctypes import wintypes as wt
import subprocess
import sys
import time

ui = c.WinDLL("user32")
ui.FindWindowW.restype = wt.HWND
ui.SetProcessDPIAware()
app = subprocess.Popen([sys.argv[1]])
window = None


def title():
    buf = c.create_unicode_buffer(256)
    ui.GetWindowTextW(window, buf, len(buf))
    return buf.value


def press(key):
    ui.SendMessageW(window, 0x100, key, 0)


def click(x, y):
    rect = wt.RECT()
    ui.GetClientRect(window, c.byref(rect))
    pos = round(x * rect.right / 860) | (round(y * rect.bottom / 606) << 16)
    for message in (0x201, 0x202):
        ui.SendMessageW(window, message, 0, pos)


def capture(path):
    from PIL import Image
    gdi = c.WinDLL("gdi32")
    rect = wt.RECT()
    ui.GetClientRect(window, c.byref(rect))
    w, h = rect.right, rect.bottom
    dc = ui.GetDC(window)
    mem = gdi.CreateCompatibleDC(dc)
    bitmap = gdi.CreateCompatibleBitmap(dc, w, h)
    old = gdi.SelectObject(mem, bitmap)
    try:
        assert ui.PrintWindow(window, mem, 3)
        gdi.SelectObject(mem, old)
        header = (c.c_int * 12)(40, w, -h, 1 | (32 << 16))
        pixels = c.create_string_buffer(4*w*h)
        assert gdi.GetDIBits(mem, bitmap, 0, h, pixels, header, 0) == h
        im = Image.frombytes("RGB", (w, h), pixels.raw, "raw", "BGRX")
        assert im.getbbox()
        im.save(path)
    finally:
        gdi.DeleteObject(bitmap)
        gdi.DeleteDC(mem)
        ui.ReleaseDC(window, dc)


try:
    for _ in range(80):
        candidate = ui.FindWindowW("PulseWatch.Native.1", None)
        owner = wt.DWORD()
        if candidate:
            ui.GetWindowThreadProcessId(candidate, c.byref(owner))
            if owner.value == app.pid and ui.IsWindowVisible(candidate):
                window = candidate
                break
        if app.poll() is not None:
            break
        time.sleep(.1)
    assert window, "No test window. Exit existing PulseWatch instances first."
    if "Limit" not in title():
        click(610, 38)
    first = title()
    assert "Limit 80%" in first and "RAM" in first, first
    time.sleep(1.4)
    assert first != title()
    if "--screenshots" in sys.argv:
        time.sleep(12)
        capture("docs/windows.png")
    click(760, 40)
    frozen = title()
    assert "Paused" in frozen
    time.sleep(1.3)
    assert title() == frozen
    click(760, 40)
    press(0x24)
    assert "Alert" in title() and "Limit 0%" in title()
    click(610, 40)
    assert "התראה" in title()
    if "--screenshots" in sys.argv:
        capture("docs/hebrew.png")
    press(ord("L"))
    click(708, 490)
    assert "Limit 80%" in title()
    click(400, 490)
    assert "Limit 79%" in title()
    click(805, 490)
    assert "Limit 80%" in title()
    # CI runners may have no interactive Explorer shell.
    if "--tray" in sys.argv:
        class IconID(c.Structure):
            _fields_ = [("size", wt.DWORD), ("hwnd", wt.HWND), ("id", wt.UINT),
                        ("guid", c.c_byte * 16)]
        icon = IconID(c.sizeof(IconID), window, 1)
        rect = wt.RECT()
        result = c.windll.shell32.Shell_NotifyIconGetRect(c.byref(icon), c.byref(rect))
        assert result >= 0, result
        print("Shell tray icon registered", rect.left, rect.top, rect.right, rect.bottom)
        for visible in (False, True):
            ui.SendMessageW(window, 0x8001, 1, 0x202)
            assert bool(ui.IsWindowVisible(window)) == visible
    ui.ShowWindow(window, 6)
    time.sleep(.3)
    assert app.poll() is None
    assert subprocess.run([sys.argv[1]], timeout=4).returncode == 0
    assert ui.IsWindowVisible(window) and not ui.IsIconic(window)
    print("Native window, sampling, pause, alerts, language and restore passed")
finally:
    if window and app.poll() is None:
        ui.PostMessageW(window, 0x10, 0, 0)
    try:
        assert app.wait(timeout=4) == 0
    except subprocess.TimeoutExpired:
        app.kill()
        app.wait()
        raise
