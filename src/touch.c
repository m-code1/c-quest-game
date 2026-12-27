// Was the screen really touched? raylib reports a finger on a Windows touchscreen as a normal mouse click,
// so on Windows this asks the system. (No raylib.h here: it clashes with windows.h.)
#include <stdbool.h>
#ifdef _WIN32
#include <windows.h>

static bool touched;

// Windows marks mouse messages that come from a finger: 0xFF5157 in the top bytes, and bit 0x80 (a pen leaves it off)
static LRESULT CALLBACK on_mouse(int code, WPARAM msg, LPARAM info) {
    if (code >= 0) {
        ULONG_PTR from = ((MOUSEHOOKSTRUCT *)info)->dwExtraInfo;
        if ((from & 0xFFFFFF80) == 0xFF515780) touched = true;
    }
    return CallNextHookEx(NULL, code, msg, info);
}
bool touch_used(void) {
    static HHOOK hook;                                    // only sees this game's own mouse messages
    if (!hook) hook = SetWindowsHookEx(WH_MOUSE, on_mouse, NULL, GetCurrentThreadId());
    bool was = touched; touched = false; return was;
}
#else
int GetTouchPointCount(void);                             // from raylib
bool touch_used(void) { return GetTouchPointCount() > 1; }     // one point can also be the mouse
#endif
