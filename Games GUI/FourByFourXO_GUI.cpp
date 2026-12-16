#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "BoardGame_Framework.h"
#include "FourByFour_XO.h"

namespace {

constexpr int ID_4X4_VS_BOT = 71;
constexpr int ID_4X4_2P = 72;
constexpr int ID_4X4_CELL_BASE = 800;

HWND g_4x4Cells[4][4] = {};
HWND g_4x4Status = nullptr;
HFONT g_4x4GridFont = nullptr;
HFONT g_4x4UiFont = nullptr;
std::optional<std::pair<int, int>> g_selectedOrigin;
std::unique_ptr<bgf::GameEngine<char>> g_4x4Engine;

void Update4x4Screen(HWND hwnd) {
    if (!g_4x4Engine) return;

    const auto board = g_4x4Engine->get_board().get_display_matrix();
    bool isOver = (g_4x4Engine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            char ch = board[r][c];
            std::string label = (ch == ' ') ? " " : std::string(1, ch);
            if (g_selectedOrigin && g_selectedOrigin->first == r && g_selectedOrigin->second == c) {
                label = "[" + label + "]";
            }
            SetWindowTextA(g_4x4Cells[r][c], label.c_str());
            EnableWindow(g_4x4Cells[r][c], !isOver);
        }
    }

    if (isOver) {
        g_selectedOrigin.reset();
        std::string msg = g_4x4Engine->get_status_message();
        SetWindowTextA(g_4x4Status, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string extra = g_selectedOrigin
            ? ("From (" + std::to_string(g_selectedOrigin->first) + "," +
            std::to_string(g_selectedOrigin->second) + ") -> Click neighbor")
            : "Click your piece, then target";
        std::string turn = "Turn: " + g_4x4Engine->get_current_player().get_name() + " | " + extra;
        SetWindowTextA(g_4x4Status, turn.c_str());
    }
}

void Start4x4Game(HWND hwnd, bool vsBot) {
    auto board = std::make_shared<FourByFourBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsBot) {
        p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }

    g_selectedOrigin.reset();
    g_4x4Engine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    Update4x4Screen(hwnd);
}

LRESULT CALLBACK FourByFourWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_4x4UiFont = CreateFontA(
            13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_4x4GridFont = CreateFontA(
            36, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnBot = CreateWindowA(
            "BUTTON", "New: Human vs Bot", WS_VISIBLE | WS_CHILD,
            20, 12, 165, 32, hwnd, (HMENU)(INT_PTR)ID_4X4_VS_BOT, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            195, 12, 165, 32, hwnd, (HMENU)(INT_PTR)ID_4X4_2P, nullptr, nullptr);
        SendMessageA(btnBot, WM_SETFONT, (WPARAM)g_4x4UiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_4x4UiFont, TRUE);

        g_4x4Status = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 50, 350, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_4x4Status, WM_SETFONT, (WPARAM)g_4x4UiFont, TRUE);

        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                int id = ID_4X4_CELL_BASE + (r * 4 + c);
                g_4x4Cells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 88, 84 + r * 88, 82, 82,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_4x4Cells[r][c], WM_SETFONT, (WPARAM)g_4x4GridFont, TRUE);
            }
        }

        Start4x4Game(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_4X4_VS_BOT) {
            Start4x4Game(hwnd, true);
            return 0;
        }
        if (id == ID_4X4_2P) {
            Start4x4Game(hwnd, false);
            return 0;
        }

        if (id >= ID_4X4_CELL_BASE && id < ID_4X4_CELL_BASE + 16 && g_4x4Engine) {
            int r = (id - ID_4X4_CELL_BASE) / 4;
            int c = (id - ID_4X4_CELL_BASE) % 4;
            char sym = g_4x4Engine->get_current_player().get_symbol();
            char cellVal = g_4x4Engine->get_board().get_cell(r, c);

            if (!g_selectedOrigin) {
                if (cellVal == sym) {
                    g_selectedOrigin = std::make_pair(r, c);
                    Update4x4Screen(hwnd);
                }
            } else {
                if (g_selectedOrigin->first == r && g_selectedOrigin->second == c) {
                    g_selectedOrigin.reset();
                    Update4x4Screen(hwnd);
                } else if (cellVal == sym) {
                    g_selectedOrigin = std::make_pair(r, c);
                    Update4x4Screen(hwnd);
                } else {
                    bgf::Move<char> mv(r, c, sym, g_selectedOrigin->first, g_selectedOrigin->second);
                    g_selectedOrigin.reset();
                    if (g_4x4Engine->submit_move(mv)) {
                        g_4x4Engine->step_ai();
                    }
                    Update4x4Screen(hwnd);
                }
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_selectedOrigin.reset();
        g_4x4Engine.reset();
        if (g_4x4GridFont) {
            DeleteObject(g_4x4GridFont);
            g_4x4GridFont = nullptr;
        }
        if (g_4x4UiFont) {
            DeleteObject(g_4x4UiFont);
            g_4x4UiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchFourByFourXOWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = FourByFourWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "FourByFourXOGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "FourByFourXOGUIWindow", "4x4 Moving X-O",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 395, 480,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
