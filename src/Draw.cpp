#include "Draw.h"
#include <cstring>
#include <cstdio>

namespace draw {
    HWND hwnd = nullptr;
    int W = 0, H = 0;
    bool interactive = false;

    static HDC memDC = nullptr;
    static HBITMAP bmp = nullptr, oldBmp = nullptr;
    static HBRUSH keyBrush = nullptr;
    static HFONT fSmall = nullptr, fBig = nullptr;
    static const COLORREF keyColor = RGB(255, 0, 255);
    static bool prevClick = false;
    static int dragId = -1;

    static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
        return DefWindowProcW(h, m, w, l);
    }

    static void ensureBuffers() {
        HDC wdc = GetDC(hwnd);
        if (memDC) DeleteDC(memDC);
        if (bmp) DeleteObject(bmp);
        memDC = CreateCompatibleDC(wdc);
        bmp = CreateCompatibleBitmap(wdc, W, H);
        oldBmp = (HBITMAP)SelectObject(memDC, bmp);
        ReleaseDC(hwnd, wdc);
        SetBkMode(memDC, TRANSPARENT);
    }

    bool create() {
        WNDCLASSEXW wc{ sizeof(wc) };
        wc.lpfnWndProc = wndProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"rrgdi";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassExW(&wc);

        hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            L"rrgdi", L"rr", WS_POPUP, 0, 0, 64, 64, nullptr, nullptr, wc.hInstance, nullptr);
        if (!hwnd) return false;

        SetLayeredWindowAttributes(hwnd, keyColor, 0, LWA_COLORKEY);
        keyBrush = CreateSolidBrush(keyColor);

        fSmall = CreateFontA(-13, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, "Consolas");
        fBig = CreateFontA(-19, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, "Consolas");

        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        return true;
    }

    void destroy() {
        if (memDC) { SelectObject(memDC, oldBmp); DeleteDC(memDC); }
        if (bmp) DeleteObject(bmp);
        if (keyBrush) DeleteObject(keyBrush);
        if (fSmall) DeleteObject(fSmall);
        if (fBig) DeleteObject(fBig);
        if (hwnd) DestroyWindow(hwnd);
    }

    void setInteractive(bool on) {
        interactive = on;
        LONG_PTR st = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        st = on ? (st & ~WS_EX_TRANSPARENT) : (st | WS_EX_TRANSPARENT);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, st);
    }

    bool begin(HWND game) {
        RECT rc{};
        if (!game || IsIconic(game) || !GetClientRect(game, &rc)) return false;
        POINT tl{ 0, 0 };
        ClientToScreen(game, &tl);
        int w = rc.right, h = rc.bottom;
        if (w < 16 || h < 16) return false;
        if (w != W || h != H) { W = w; H = h; ensureBuffers(); }
        SetWindowPos(hwnd, HWND_TOPMOST, tl.x, tl.y, W, H, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        RECT all{ 0, 0, W, H };
        ::FillRect(memDC, &all, keyBrush);
        return true;
    }

    void end() {
        HDC wdc = GetDC(hwnd);
        BitBlt(wdc, 0, 0, W, H, memDC, 0, 0, SRCCOPY);
        ReleaseDC(hwnd, wdc);
    }

    void text(int x, int y, COLORREF c, const char* s) {
        int n = (int)strlen(s);
        SelectObject(memDC, fSmall);
        SetTextColor(memDC, RGB(0, 0, 0));
        TextOutA(memDC, x + 1, y + 1, s, n);
        SetTextColor(memDC, c);
        TextOutA(memDC, x, y, s, n);
    }

    void textBig(int x, int y, COLORREF c, const char* s) {
        SelectObject(memDC, fBig);
        SetTextColor(memDC, c);
        TextOutA(memDC, x, y, s, (int)strlen(s));
    }

    void rect(int l, int t, int r, int b, COLORREF c) {
        HPEN p = CreatePen(PS_SOLID, 1, c);
        HGDIOBJ op = SelectObject(memDC, p);
        HGDIOBJ ob = SelectObject(memDC, GetStockObject(NULL_BRUSH));
        Rectangle(memDC, l, t, r, b);
        SelectObject(memDC, op);
        SelectObject(memDC, ob);
        DeleteObject(p);
    }

    void fill(int l, int t, int r, int b, COLORREF c) {
        HBRUSH br = CreateSolidBrush(c);
        RECT rc{ l, t, r, b };
        ::FillRect(memDC, &rc, br);
        DeleteObject(br);
    }

    void line(int x1, int y1, int x2, int y2, COLORREF c) {
        HPEN p = CreatePen(PS_SOLID, 1, c);
        HGDIOBJ op = SelectObject(memDC, p);
        MoveToEx(memDC, x1, y1, nullptr);
        LineTo(memDC, x2, y2);
        SelectObject(memDC, op);
        DeleteObject(p);
    }

    void circle(int x, int y, int r, COLORREF c) {
        HPEN p = CreatePen(PS_SOLID, 1, c);
        HGDIOBJ op = SelectObject(memDC, p);
        HGDIOBJ ob = SelectObject(memDC, GetStockObject(NULL_BRUSH));
        Ellipse(memDC, x - r, y - r, x + r, y + r);
        SelectObject(memDC, op);
        SelectObject(memDC, ob);
        DeleteObject(p);
    }

    int mouseX() { POINT p{}; GetCursorPos(&p); ScreenToClient(hwnd, &p); return p.x; }
    int mouseY() { POINT p{}; GetCursorPos(&p); ScreenToClient(hwnd, &p); return p.y; }

    bool hit(int l, int t, int r, int b) {
        if (!interactive) return false;
        int x = mouseX(), y = mouseY();
        return x >= l && x <= r && y >= t && y <= b;
    }

    bool click() {
        bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        bool edge = down && !prevClick;
        prevClick = down;
        return edge;
    }

    bool checkbox(int x, int y, const char* label, bool& v) {
        rect(x, y, x + 13, y + 13, RGB(120, 120, 120));
        if (v) fill(x + 3, y + 3, x + 10, y + 10, RGB(0, 220, 130));
        text(x + 19, y - 1, RGB(230, 230, 230), label);
        bool c = hit(x, y, x + 220, y + 15) && click();
        if (c) v = !v;
        return c;
    }

    bool slider(int x, int y, int w, const char* label, float& v, float lo, float hi, int id) {
        char buf[96];
        snprintf(buf, sizeof(buf), "%s: %.1f", label, v);
        text(x, y - 16, RGB(200, 200, 200), buf);
        fill(x, y, x + w, y + 6, RGB(60, 60, 60));
        float f = (v - lo) / (hi - lo);
        if (f < 0) f = 0; if (f > 1) f = 1;
        fill(x, y, x + (int)(w * f), y + 6, RGB(0, 180, 110));
        if (hit(x - 2, y - 4, x + w + 2, y + 10) && click()) dragId = id;
        if (dragId == id) {
            if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) { dragId = -1; return false; }
            int mx = mouseX();
            float t = (float)(mx - x) / (float)w;
            if (t < 0) t = 0; if (t > 1) t = 1;
            v = lo + t * (hi - lo);
            return true;
        }
        return false;
    }

    bool sliderInt(int x, int y, int w, const char* label, int& v, int lo, int hi, int id) {
        char buf[96];
        snprintf(buf, sizeof(buf), "%s: %d", label, v);
        text(x, y - 16, RGB(200, 200, 200), buf);
        fill(x, y, x + w, y + 6, RGB(60, 60, 60));
        float f = (float)(v - lo) / (float)(hi - lo);
        fill(x, y, x + (int)(w * f), y + 6, RGB(0, 180, 110));
        if (hit(x - 2, y - 4, x + w + 2, y + 10) && click()) dragId = id;
        if (dragId == id) {
            if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) { dragId = -1; return false; }
            int mx = mouseX();
            float t = (float)(mx - x) / (float)w;
            if (t < 0) t = 0; if (t > 1) t = 1;
            v = lo + (int)(t * (hi - lo) + 0.5f);
            return true;
        }
        return false;
    }

    bool button(int x, int y, int w, int h, const char* label, bool active) {
        bool over = hit(x, y, x + w, y + h);
        fill(x, y, x + w, y + h, active ? RGB(0, 150, 90) : (over ? RGB(70, 70, 70) : RGB(45, 45, 45)));
        rect(x, y, x + w, y + h, RGB(90, 90, 90));
        text(x + 8, y + (h - 14) / 2, RGB(240, 240, 240), label);
        return over && click();
    }

} // namespace draw