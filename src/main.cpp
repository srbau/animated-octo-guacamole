#include <windows.h>
#include <windowsx.h>
#include <string>

namespace {
constexpr wchar_t kClassName[] = L"RobloxShadeOverlayWindow";
constexpr int kPanelWidth = 310;
constexpr int kPanelHeight = 210;

HWND g_window = nullptr;
bool g_panelVisible = true;
bool g_overlayEnabled = true;
int g_preset = 0;
int g_strength = 55;

struct Tint { BYTE r, g, b; const wchar_t* name; };
constexpr Tint kTints[] = {
    {80, 145, 255, L"Blue"},
    {255, 185, 115, L"Warm"},
    {105, 225, 175, L"Mint"},
    {185, 135, 255, L"Violet"},
    {255, 205, 90, L"Amber"}
};

void SetOverlayState() {
    if (!g_window) return;
    ShowWindow(g_window, g_overlayEnabled ? SW_SHOWNOACTIVATE : SW_HIDE);
    SetWindowPos(g_window, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN), SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(g_window, nullptr, TRUE);
}

void DrawTextAt(HDC dc, int x, int y, const wchar_t* value, COLORREF color = RGB(235,235,242)) {
    SetTextColor(dc, color);
    TextOutW(dc, x, y, value, static_cast<int>(wcslen(value)));
}

void DrawPanel(HDC dc) {
    RECT panel{24, 24, 24 + kPanelWidth, 24 + kPanelHeight};
    HBRUSH bg = CreateSolidBrush(RGB(25, 27, 35));
    FillRect(dc, &panel, bg);
    DeleteObject(bg);

    HPEN border = CreatePen(PS_SOLID, 1, RGB(75, 80, 98));
    HGDIOBJ oldPen = SelectObject(dc, border);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    Rectangle(dc, panel.left, panel.top, panel.right, panel.bottom);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(border);

    DrawTextAt(dc, 42, 42, L"ROBLOXSHADE", RGB(125, 175, 255));
    DrawTextAt(dc, 42, 70, L"Color overlay  |  Home: show/hide");
    DrawTextAt(dc, 42, 98, L"Tint preset:");
    for (int i = 0; i < 5; ++i) {
        RECT swatch{42 + i * 48, 122, 78 + i * 48, 146};
        HBRUSH color = CreateSolidBrush(RGB(kTints[i].r, kTints[i].g, kTints[i].b));
        FillRect(dc, &swatch, color);
        DeleteObject(color);
        if (i == g_preset) {
            HPEN p = CreatePen(PS_SOLID, 2, RGB(255,255,255));
            HGDIOBJ old = SelectObject(dc, p);
            HGDIOBJ oldB = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
            Rectangle(dc, swatch.left - 2, swatch.top - 2, swatch.right + 2, swatch.bottom + 2);
            SelectObject(dc, old); SelectObject(dc, oldB); DeleteObject(p);
        }
    }
    DrawTextAt(dc, 42, 158, (std::wstring(L"Strength: ") + std::to_wstring(g_strength) + L"%").c_str());
    RECT track{130, 160, 264, 172};
    HBRUSH trackBrush = CreateSolidBrush(RGB(65, 68, 80));
    FillRect(dc, &track, trackBrush); DeleteObject(trackBrush);
    RECT fill = track; fill.right = fill.left + (track.right - track.left) * g_strength / 100;
    HBRUSH fillBrush = CreateSolidBrush(RGB(105, 160, 245));
    FillRect(dc, &fill, fillBrush); DeleteObject(fillBrush);
    DrawTextAt(dc, 42, 184, L"Click preset / strength  |  Right-click to hide");
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_HOTKEY:
        if (wp == 1) {
            g_panelVisible = !g_panelVisible;
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN),
                GetSystemMetrics(SM_CYSCREEN), SWP_NOACTIVATE | SWP_SHOWWINDOW);
            InvalidateRect(hwnd, nullptr, TRUE);
        }
        return 0;
    case WM_NCHITTEST: {
        POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        ScreenToClient(hwnd, &p);
        if (g_panelVisible && p.x >= 24 && p.x <= 24 + kPanelWidth &&
            p.y >= 24 && p.y <= 24 + kPanelHeight) return HTCLIENT;
        return HTTRANSPARENT;
    }
    case WM_LBUTTONDOWN: {
        POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        if (p.x >= 42 && p.x < 42 + 5 * 48 && p.y >= 120 && p.y <= 150) {
            g_preset = (p.x - 42) / 48;
        } else if (p.x >= 130 && p.x <= 264 && p.y >= 154 && p.y <= 180) {
            g_strength = (p.x - 130) * 100 / 134;
            if (g_strength < 0) g_strength = 0;
            if (g_strength > 100) g_strength = 100;
        }
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    }
    case WM_RBUTTONDOWN:
        g_panelVisible = false;
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT client; GetClientRect(hwnd, &client);
        HBRUSH clear = CreateSolidBrush(RGB(0,0,0));
        FillRect(dc, &client, clear); DeleteObject(clear);

        if (g_overlayEnabled) {
            const Tint& t = kTints[g_preset];
            BYTE alpha = static_cast<BYTE>(g_strength * 70 / 100);
            HBRUSH tint = CreateSolidBrush(RGB(t.r, t.g, t.b));
            BLENDFUNCTION blend{AC_SRC_OVER, 0, alpha, 0};
            HDC mem = CreateCompatibleDC(dc);
            HBITMAP bitmap = CreateCompatibleBitmap(dc, client.right, client.bottom);
            HGDIOBJ old = SelectObject(mem, bitmap);
            RECT all{0,0,client.right,client.bottom};
            FillRect(mem, &all, tint);
            AlphaBlend(dc, 0, 0, client.right, client.bottom, mem, 0, 0,
                client.right, client.bottom, blend);
            SelectObject(mem, old); DeleteObject(bitmap); DeleteDC(mem); DeleteObject(tint);
        }
        if (g_panelVisible) DrawPanel(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        UnregisterHotKey(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = kClassName;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    if (!RegisterClassW(&wc)) return 1;

    g_window = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT |
        WS_EX_TOOLWINDOW, kClassName, L"RobloxShade",
        WS_POPUP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
        nullptr, nullptr, instance, nullptr);
    if (!g_window) return 2;

    SetLayeredWindowAttributes(g_window, 0, 255, LWA_ALPHA);
    RegisterHotKey(g_window, 1, MOD_NOREPEAT, VK_HOME);
    ShowWindow(g_window, SW_SHOWNOACTIVATE);
    UpdateWindow(g_window);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
