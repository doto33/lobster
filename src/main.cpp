#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

enum class Block : uint8_t { Air, Grass, Dirt, Stone, Wood, Brick, Glass, Water, Ice, Clay, Metal, Concrete };

struct World {
    static constexpr int W = 48, H = 18, D = 48;
    std::vector<Block> data{W * H * D, Block::Air};
    int index(int x, int y, int z) const { return (y * D + z) * W + x; }
    Block get(int x, int y, int z) const {
        if (x < 0 || x >= W || y < 0 || y >= H || z < 0 || z >= D) return Block::Air;
        return data[index(x, y, z)];
    }
    void set(int x, int y, int z, Block b) {
        if (x >= 0 && x < W && y >= 0 && y < H && z >= 0 && z < D) data[index(x, y, z)] = b;
    }
    void generate() {
        for (int x = 0; x < W; ++x) for (int z = 0; z < D; ++z) {
            int h = 4 + int(2.2 * std::sin(x * .23) + 1.8 * std::cos(z * .19));
            h = std::clamp(h, 1, H - 2);
            for (int y = 0; y <= h; ++y) set(x, y, z, y == h ? Block::Grass : y > h - 3 ? Block::Dirt : Block::Stone);
            if ((x * 17 + z * 11) % 37 == 0 && h + 3 < H) {
                for (int y = h + 1; y < h + 4; ++y) set(x, y, z, Block::Wood);
            }
        }
    }
};

static COLORREF color(Block b) {
    switch (b) {
        case Block::Grass: return RGB(75, 175, 75); case Block::Dirt: return RGB(125, 82, 43);
        case Block::Stone: return RGB(115, 120, 130); case Block::Wood: return RGB(145, 90, 38);
        case Block::Brick: return RGB(170, 65, 48); case Block::Glass: return RGB(120, 210, 235);
        case Block::Water: return RGB(45, 125, 220); case Block::Ice: return RGB(170, 225, 245);
        case Block::Clay: return RGB(190, 120, 100); case Block::Metal: return RGB(155, 165, 175);
        case Block::Concrete: return RGB(180, 180, 180); default: return RGB(0, 0, 0);
    }
}

static World g_world; static int g_camX = 0, g_camZ = 0, g_selected = 1;
static constexpr int CELL = 24;

static void draw(HDC dc, RECT rc) {
    HBRUSH sky = CreateSolidBrush(RGB(75, 150, 220)); FillRect(dc, &rc, sky); DeleteObject(sky);
    int ox = rc.right / 2 - (World::W * CELL) / 2 + g_camX;
    int oy = 70 + g_camZ;
    for (int y = World::H - 1; y >= 0; --y) for (int z = 0; z < World::D; ++z) for (int x = 0; x < World::W; ++x) {
        Block b = g_world.get(x, y, z); if (b == Block::Air) continue;
        int px = ox + (x - z) * CELL / 2, py = oy + (x + z) * CELL / 4 - y * CELL;
        POINT p[4]{{px,py},{px+CELL/2,py-CELL/4},{px+CELL,py},{px+CELL/2,py+CELL/4}};
        HBRUSH br = CreateSolidBrush(color(b)); HPEN pen = CreatePen(PS_SOLID, 1, RGB(35,35,35));
        auto oldB = SelectObject(dc, br); auto oldP = SelectObject(dc, pen); Polygon(dc, p, 4);
        SelectObject(dc, oldB); SelectObject(dc, oldP); DeleteObject(br); DeleteObject(pen);
    }
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255,255,255));
    std::wstring text = L"ПЕСОЧНИЦА | WASD: камера | ЛКМ: поставить | ПКМ: удалить | 1-5: блок | Esc: выход";
    TextOutW(dc, 16, 16, text.c_str(), (int)text.size());
}

static void clickBlock(HWND hwnd, int mx, int my, bool remove) {
    RECT rc; GetClientRect(hwnd, &rc); int ox = rc.right / 2 - (World::W * CELL) / 2 + g_camX, oy = 70 + g_camZ;
    int x = (mx - ox) / CELL + World::W / 2, z = (my - oy) / CELL + World::D / 2;
    x = std::clamp(x, 0, World::W - 1); z = std::clamp(z, 0, World::D - 1);
    int top = 0; for (int y = 0; y < World::H; ++y) if (g_world.get(x, y, z) != Block::Air) top = y;
    if (remove) g_world.set(x, top, z, Block::Air); else if (top + 1 < World::H) g_world.set(x, top + 1, z, static_cast<Block>(g_selected));
    InvalidateRect(hwnd, nullptr, FALSE);
}

static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps); RECT r; GetClientRect(hwnd, &r); draw(dc, r); EndPaint(hwnd, &ps); return 0; }
        case WM_KEYDOWN: if (wp == VK_ESCAPE) DestroyWindow(hwnd); else if (wp >= '1' && wp <= '5') g_selected = int(wp - '0'); else { if (wp=='A') g_camX += 20; if (wp=='D') g_camX -= 20; if (wp=='W') g_camZ += 20; if (wp=='S') g_camZ -= 20; InvalidateRect(hwnd,nullptr,FALSE); } return 0;
        case WM_LBUTTONDOWN: clickBlock(hwnd, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), false); return 0;
        case WM_RBUTTONDOWN: clickBlock(hwnd, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), true); return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE h, HINSTANCE, PWSTR, int show) {
    g_world.generate(); const wchar_t cls[] = L"SandboxWindow"; WNDCLASSW wc{}; wc.hInstance=h; wc.lpfnWndProc=wndProc; wc.lpszClassName=cls; wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1); RegisterClassW(&wc);
    HWND hwnd=CreateWindowExW(0,cls,L"Песочница (Sandbox)",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,760,nullptr,nullptr,h,nullptr); ShowWindow(hwnd,show); UpdateWindow(hwnd);
    MSG msg{}; while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);} return (int)msg.wParam;
}
