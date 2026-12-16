#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "Pyramid_XO.h"

namespace {

constexpr int ID_PYR_VS_BOT = 81;
constexpr int ID_PYR_2P = 82;
constexpr int ID_PYR_CELL_BASE = 900;

HWND g_pyrCells[3][5] = {};
HWND g_pyrStatus = nullptr;
HFONT g_pyrGridFont = nullptr;
HFONT g_pyrUiFont = nullptr;
std::unique_ptr<bgf::GameEngine<char>> g_pyrEngine;

bool IsPyramidCellActive(int r, int c) {
    return (r == 0 && c == 2) ||
            (r == 1 && c >= 1 && c <= 3) ||
            (r == 2 && c >= 0 && c <= 4);
}

void UpdatePyramidScreen(HWND hwnd) {
    if (!g_pyrEngine) return;

    const auto board = g_pyrEngine->get_board().get_display_matrix();
    bool isOver = (g_pyrEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (!IsPyramidCellActive(r, c)) {
                ShowWindow(g_pyrCells[r][c], SW_HIDE);
                continue;
            }
            ShowWindow(g_pyrCells[r][c], SW_SHOW);
            char ch = board[r][c];
            char label[2] = { (ch == '.') ? ' ' : ch, '\0' };
            SetWindowTextA(g_pyrCells[r][c], label);
            EnableWindow(g_pyrCells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_pyrEngine->get_status_message();
        SetWindowTextA(g_pyrStatus, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_pyrEngine->get_current_player().get_name();
        SetWindowTextA(g_pyrStatus, turn.c_str());
    }
}

void StartPyramidGame(HWND hwnd, bool vsBot) {
    auto board = std::make_shared<PyramidBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsBot) {
        p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }

    g_pyrEngine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdatePyramidScreen(hwnd);
}

LRESULT CALLBACK PyramidWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_pyrUiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_pyrGridFont = CreateFontA(
            42, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnBot = CreateWindowA(
            "BUTTON", "New: Human vs Bot", WS_VISIBLE | WS_CHILD,
            45, 14, 165, 34, hwnd, (HMENU)(INT_PTR)ID_PYR_VS_BOT, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            225, 14, 165, 34, hwnd, (HMENU)(INT_PTR)ID_PYR_2P, nullptr, nullptr);
        SendMessageA(btnBot, WM_SETFONT, (WPARAM)g_pyrUiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_pyrUiFont, TRUE);

        g_pyrStatus = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 56, 395, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_pyrStatus, WM_SETFONT, (WPARAM)g_pyrUiFont, TRUE);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 5; ++c) {
                int id = ID_PYR_CELL_BASE + (r * 5 + c);
                g_pyrCells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    22 + c * 82, 92 + r * 86, 76, 78,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_pyrCells[r][c], WM_SETFONT, (WPARAM)g_pyrGridFont, TRUE);
            }
        }

        StartPyramidGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_PYR_VS_BOT) {
            StartPyramidGame(hwnd, true);
            return 0;
        }
        if (id == ID_PYR_2P) {
            StartPyramidGame(hwnd, false);
            return 0;
        }

        if (id >= ID_PYR_CELL_BASE && id < ID_PYR_CELL_BASE + 15 && g_pyrEngine) {
            int row = (id - ID_PYR_CELL_BASE) / 5;
            int col = (id - ID_PYR_CELL_BASE) % 5;
            if (!IsPyramidCellActive(row, col)) return 0;

            char sym = g_pyrEngine->get_current_player().get_symbol();
            if (g_pyrEngine->submit_move(bgf::Move<char>(row, col, sym))) {
                g_pyrEngine->step_ai();
                UpdatePyramidScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_pyrEngine.reset();
        if (g_pyrGridFont) {
            DeleteObject(g_pyrGridFont);
            g_pyrGridFont = nullptr;
        }
        if (g_pyrUiFont) {
            DeleteObject(g_pyrUiFont);
            g_pyrUiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchPyramidXOWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = PyramidWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "PyramidXOGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "PyramidXOGUIWindow", "Pyramid X-O (3x5)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 450, 385,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
