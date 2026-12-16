#define NOMINMAX
#define APP_LAUNCHER_ACTIVE
#include <windows.h>
#include <string>
#include <vector>

using LaunchGameFn = void (*)(HINSTANCE hInstance, HWND parent);

void LaunchClassicXOWindow(HINSTANCE hInstance, HWND parent);
void LaunchMemoryXOWindow(HINSTANCE hInstance, HWND parent);
void LaunchInfinityXOWindow(HINSTANCE hInstance, HWND parent);
void LaunchMisereXOWindow(HINSTANCE hInstance, HWND parent);
void LaunchWordXOWindow(HINSTANCE hInstance, HWND parent);
void LaunchSUSGameWindow(HINSTANCE hInstance, HWND parent);
void LaunchNumericalXOWindow(HINSTANCE hInstance, HWND parent);
void LaunchConnectFourWindow(HINSTANCE hInstance, HWND parent);
void LaunchDiamondXOWindow(HINSTANCE hInstance, HWND parent);
void LaunchXO5x5Window(HINSTANCE hInstance, HWND parent);
void LaunchPyramidXOWindow(HINSTANCE hInstance, HWND parent);
void LaunchFourByFourXOWindow(HINSTANCE hInstance, HWND parent);

namespace {

enum LauncherControlIDs {
    BTN_CLASSIC_XO = 201,
    BTN_MISERE_XO,
    BTN_INFINITY_XO,
    BTN_MEMORY_XO,
    BTN_NUMERICAL_XO,
    BTN_FOUR_BY_FOUR_XO,
    BTN_PYRAMID_XO,
    BTN_FIVE_BY_FIVE_XO,
    BTN_DIAMOND_XO,
    BTN_SUS_GAME,
    BTN_CONNECT_FOUR,
    BTN_WORD_XO
};

struct GameMenuItem {
    int id;
    const char* title;
    LaunchGameFn launch;
};

const std::vector<GameMenuItem> g_games = {
    { BTN_CLASSIC_XO,      "1. Classic X-O (3x3)",      LaunchClassicXOWindow      },
    { BTN_MISERE_XO,       "2. Misere X-O (Inverse)",   LaunchMisereXOWindow       },
    { BTN_INFINITY_XO,     "3. Infinity X-O (6 Moves)", LaunchInfinityXOWindow     },
    { BTN_MEMORY_XO,       "4. Memory X-O (Hidden)",    LaunchMemoryXOWindow       },
    { BTN_NUMERICAL_XO,    "5. Numerical X-O (1-9)",    LaunchNumericalXOWindow    },
    { BTN_FOUR_BY_FOUR_XO, "6. 4x4 Moving X-O",         LaunchFourByFourXOWindow },
    { BTN_PYRAMID_XO,      "7. Pyramid X-O (3x5)",      LaunchPyramidXOWindow      },
    { BTN_FIVE_BY_FIVE_XO, "8. 5x5 X-O (24 Moves)",     LaunchXO5x5Window          },
    { BTN_DIAMOND_XO,      "9. Diamond X-O (7x7)",      LaunchDiamondXOWindow      },
    { BTN_SUS_GAME,        "10. SUS Game (S / U)",      LaunchSUSGameWindow        },
    { BTN_CONNECT_FOUR,    "11. Connect Four (6x7)",    LaunchConnectFourWindow    },
    { BTN_WORD_XO,         "12. Word X-O (Letters)",    LaunchWordXOWindow         }
};

HFONT g_titleFont = nullptr;
HFONT g_btnFont = nullptr;
HWND g_infoLabel = nullptr;

void HandleGameSelection(HWND hwnd, int id) {
    HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrA(hwnd, GWLP_HINSTANCE));

    for (const auto& item : g_games) {
        if (item.id == id && item.launch != nullptr) {
            std::string msg = std::string("Opened: ") + item.title;
            SetWindowTextA(g_infoLabel, msg.c_str());
            item.launch(hInst, hwnd);
            return;
        }
    }
}

LRESULT CALLBACK LauncherProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_titleFont = CreateFontA(
            26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_btnFont = CreateFontA(
            16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND header = CreateWindowA(
            "STATIC", "Board Games Suite - Windows GUI",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            25, 18, 540, 34, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(header, WM_SETFONT, reinterpret_cast<WPARAM>(g_titleFont), TRUE);

        g_infoLabel = CreateWindowA(
            "STATIC", "Select a game to launch:",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            25, 56, 540, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_infoLabel, WM_SETFONT, reinterpret_cast<WPARAM>(g_btnFont), TRUE);

        const int cols = 2;
        const int btnW = 255;
        const int btnH = 42;
        const int startX = 30;
        const int startY = 92;
        const int gapX = 25;
        const int gapY = 12;

        for (size_t i = 0; i < g_games.size(); ++i) {
            int r = static_cast<int>(i) / cols;
            int c = static_cast<int>(i) % cols;
            int x = startX + c * (btnW + gapX);
            int y = startY + r * (btnH + gapY);

            HWND btn = CreateWindowA(
                "BUTTON", g_games[i].title,
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                x, y, btnW, btnH,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(g_games[i].id)),
                nullptr, nullptr);
            SendMessageA(btn, WM_SETFONT, reinterpret_cast<WPARAM>(g_btnFont), TRUE);
        }

        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        HandleGameSelection(hwnd, id);
        return 0;
    }

    if (msg == WM_DESTROY) {
        if (g_titleFont) {
            DeleteObject(g_titleFont);
            g_titleFont = nullptr;
        }
        if (g_btnFont) {
            DeleteObject(g_btnFont);
            g_btnFont = nullptr;
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = LauncherProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "BoardGamesLauncherClass";
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "BoardGamesLauncherClass", "Board Games App",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 605, 505,
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd)
        return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}
