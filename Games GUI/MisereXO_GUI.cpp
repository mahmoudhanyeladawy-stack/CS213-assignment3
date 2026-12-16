#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "Misere_XO.h"

namespace {

constexpr int ID_MISERE_VS_AI = 11;
constexpr int ID_MISERE_2P = 12;
constexpr int ID_MISERE_CELL_BASE = 200;

HWND g_misereCells[3][3] = {};
HWND g_misereStatus = nullptr;
HFONT g_misereGridFont = nullptr;
HFONT g_misereUiFont = nullptr;
std::unique_ptr<bgf::GameEngine<char>> g_misereEngine;

void UpdateMisereScreen(HWND hwnd) {
    if (!g_misereEngine) return;

    const auto board = g_misereEngine->get_board().get_display_matrix();
    bool isOver = (g_misereEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_misereCells[r][c], label);
            EnableWindow(g_misereCells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_misereEngine->get_status_message();
        SetWindowTextA(g_misereStatus, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_misereEngine->get_current_player().get_name() +
                " (Avoid 3-in-a-row)";
        SetWindowTextA(g_misereStatus, turn.c_str());
    }
}

void StartMisereGame(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<MisereBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI) {
        p2 = std::make_shared<MisereAIPlayer>("Misere AI", 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }

    g_misereEngine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdateMisereScreen(hwnd);
}

LRESULT CALLBACK MisereWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_misereUiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_misereGridFont = CreateFontA(
            56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnAI = CreateWindowA(
            "BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35, hwnd, (HMENU)(INT_PTR)ID_MISERE_VS_AI, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35, hwnd, (HMENU)(INT_PTR)ID_MISERE_2P, nullptr, nullptr);
        SendMessageA(btnAI, WM_SETFONT, (WPARAM)g_misereUiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_misereUiFont, TRUE);

        g_misereStatus = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 60, 325, 25, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_misereStatus, WM_SETFONT, (WPARAM)g_misereUiFont, TRUE);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = ID_MISERE_CELL_BASE + (r * 3 + c);
                g_misereCells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 95 + r * 105, 100, 100,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_misereCells[r][c], WM_SETFONT, (WPARAM)g_misereGridFont, TRUE);
            }
        }

        StartMisereGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_MISERE_VS_AI) {
            StartMisereGame(hwnd, true);
            return 0;
        }
        if (id == ID_MISERE_2P) {
            StartMisereGame(hwnd, false);
            return 0;
        }

        if (id >= ID_MISERE_CELL_BASE && id < ID_MISERE_CELL_BASE + 9 && g_misereEngine) {
            int row = (id - ID_MISERE_CELL_BASE) / 3;
            int col = (id - ID_MISERE_CELL_BASE) % 3;
            char sym = g_misereEngine->get_current_player().get_symbol();

            if (g_misereEngine->submit_move(bgf::Move<char>(row, col, sym))) {
                g_misereEngine->step_ai();
                UpdateMisereScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_misereEngine.reset();
        if (g_misereGridFont) {
            DeleteObject(g_misereGridFont);
            g_misereGridFont = nullptr;
        }
        if (g_misereUiFont) {
            DeleteObject(g_misereUiFont);
            g_misereUiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchMisereXOWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = MisereWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "MisereXOGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "MisereXOGUIWindow", "Misere X-O",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 465,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}