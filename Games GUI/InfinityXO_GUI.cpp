#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "Infinity_XO.h"

namespace {

constexpr int ID_INF_VS_BOT = 21;
constexpr int ID_INF_2P = 22;
constexpr int ID_INF_CELL_BASE = 300;

HWND g_infCells[3][3] = {};
HWND g_infStatus = nullptr;
HFONT g_infGridFont = nullptr;
HFONT g_infUiFont = nullptr;
std::unique_ptr<bgf::GameEngine<char>> g_infEngine;

void UpdateInfinityScreen(HWND hwnd) {
    if (!g_infEngine) return;

    const auto board = g_infEngine->get_board().get_display_matrix();
    bool isOver = (g_infEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_infCells[r][c], label);
            EnableWindow(g_infCells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_infEngine->get_status_message();
        SetWindowTextA(g_infStatus, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_infEngine->get_current_player().get_name() +
                           " | Moves: " + std::to_string(g_infEngine->get_board().get_n_moves());
        SetWindowTextA(g_infStatus, turn.c_str());
    }
}

void StartInfinityGame(HWND hwnd, bool vsBot) {
    auto board = std::make_shared<InfinityBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsBot) {
        p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }

    g_infEngine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdateInfinityScreen(hwnd);
}

LRESULT CALLBACK InfinityWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_infUiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_infGridFont = CreateFontA(
            56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnBot = CreateWindowA(
            "BUTTON", "New: Human vs Bot", WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35, hwnd, (HMENU)(INT_PTR)ID_INF_VS_BOT, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35, hwnd, (HMENU)(INT_PTR)ID_INF_2P, nullptr, nullptr);
        SendMessageA(btnBot, WM_SETFONT, (WPARAM)g_infUiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_infUiFont, TRUE);

        g_infStatus = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 60, 325, 25, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_infStatus, WM_SETFONT, (WPARAM)g_infUiFont, TRUE);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = ID_INF_CELL_BASE + (r * 3 + c);
                g_infCells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 95 + r * 105, 100, 100,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_infCells[r][c], WM_SETFONT, (WPARAM)g_infGridFont, TRUE);
            }
        }

        StartInfinityGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_INF_VS_BOT) {
            StartInfinityGame(hwnd, true);
            return 0;
        }
        if (id == ID_INF_2P) {
            StartInfinityGame(hwnd, false);
            return 0;
        }

        if (id >= ID_INF_CELL_BASE && id < ID_INF_CELL_BASE + 9 && g_infEngine) {
            int row = (id - ID_INF_CELL_BASE) / 3;
            int col = (id - ID_INF_CELL_BASE) % 3;
            char sym = g_infEngine->get_current_player().get_symbol();

            if (g_infEngine->submit_move(bgf::Move<char>(row, col, sym))) {
                g_infEngine->step_ai();
                UpdateInfinityScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_infEngine.reset();
        if (g_infGridFont) {
            DeleteObject(g_infGridFont);
            g_infGridFont = nullptr;
        }
        if (g_infUiFont) {
            DeleteObject(g_infUiFont);
            g_infUiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchInfinityXOWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = InfinityWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "InfinityXOGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "InfinityXOGUIWindow", "Infinity X-O",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 465,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}