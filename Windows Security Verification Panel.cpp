#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <algorithm>
#include <numeric>
#include <random>
#include <vector>

#pragma comment(lib, "Comctl32.lib")

static HWND FindDesktopListView()
{
    HWND progman = FindWindowW(L"Progman", nullptr);
    HWND defView = progman
        ? FindWindowExW(progman, nullptr, L"SHELLDLL_DefView", nullptr)
        : nullptr;

    if (defView)
        return FindWindowExW(defView, nullptr, L"SysListView32", nullptr);

    // On some Windows configurations, the desktop view is under a WorkerW window.
    for (HWND top = GetWindow(GetDesktopWindow(), GW_CHILD);
         top; top = GetWindow(top, GW_HWNDNEXT))
    {
        defView = FindWindowExW(top, nullptr, L"SHELLDLL_DefView", nullptr);
        if (defView) {
            HWND list = FindWindowExW(defView, nullptr, L"SysListView32", nullptr);
            if (list) return list;
        }
    }
    return nullptr;
}

static void ShuffleIconPositions()
{
    HWND list = FindDesktopListView();
    if (!list) return;

    const int count = static_cast<int>(
        SendMessageW(list, LVM_GETITEMCOUNT, 0, 0));
    if (count <= 1) return;

    RECT area{};
    if (!GetClientRect(list, &area)) return;

    // LVM_GETITEMSPACING packs horizontal and vertical spacing into one value.
    const DWORD spacing = static_cast<DWORD>(
        SendMessageW(list, LVM_GETITEMSPACING, TRUE, 0));
    const int stepX = std::max(1, static_cast<int>(LOWORD(spacing)));
    const int stepY = std::max(1, static_cast<int>(HIWORD(spacing)));

    const int columns = std::max(
        1, static_cast<int>(area.right - area.left) / stepX);
    const int rows = std::max(
        1, static_cast<int>(area.bottom - area.top) / stepY);


    std::vector<int> cells(columns * rows);
    std::iota(cells.begin(), cells.end(), 0);

    static std::mt19937 rng{std::random_device{}()};
    std::shuffle(cells.begin(), cells.end(), rng);

    const int placements = std::min(count, static_cast<int>(cells.size()));
    for (int i = 0; i < placements; ++i) {
        const int x = (cells[i] % columns) * stepX;
        const int y = (cells[i] / columns) * stepY;

        // Coordinates are packed into LPARAM as 16-bit values.
        SendMessageW(list, LVM_SETITEMPOSITION, i, MAKELPARAM(x, y));
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    for (;;) {
        Sleep(5 * 60 * 1000); // Wait five minutes before each shuffle.
        ShuffleIconPositions();
    }
}
