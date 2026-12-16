#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "Connect_Four.h"

namespace {

constexpr int ID_C4_VS_AI = 111;
constexpr int ID_C4_2P = 112;
constexpr int ID_C4_CELL_BASE = 1200;

HWND g_c4Cells[6][7] = {};
HWND g_c4Status = nullptr;
HFONT g_c4GridFont = nullptr;
HFONT g_c4UiFont = nullptr;
std::unique_ptr<bgf::GameEngine<char>> g_c4Engine;

void UpdateConnectFourScreen(HWND hwnd) {
    if (!g_c4Engine) return;

    const auto board = g_c4Engine->get_board().get_display_matrix();
    bool isOver = (g_c4Engine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 7; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_c4Cells[r][c], label);
            EnableWindow(g_c4Cells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_c4Engine->get_status_message();
        SetWindowTextA(g_c4Status, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_c4Engine->get_current_player().get_name() +
                        " (Click any column 0-6)";
        SetWindowTextA(g_c4Status, turn.c_str());
    }
}

void StartConnectFourGame(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<FourBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI) {
        p2 = std::make_shared<FourMinimaxPlayer>("Connect-4 AI", 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }

    g_c4Engine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdateConnectFourScreen(hwnd);
}

LRESULT CALLBACK ConnectFourWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_c4UiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_c4GridFont = CreateFontA(
            30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnAI = CreateWindowA(
            "BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            75, 12, 180, 32, hwnd, (HMENU)(INT_PTR)ID_C4_VS_AI, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            270, 12, 180, 32, hwnd, (HMENU)(INT_PTR)ID_C4_2P, nullptr, nullptr);
        SendMessageA(btnAI, WM_SETFONT, (WPARAM)g_c4UiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_c4UiFont, TRUE);

        g_c4Status = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 50, 490, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_c4Status, WM_SETFONT, (WPARAM)g_c4UiFont, TRUE);

        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 7; ++c) {
                int id = ID_C4_CELL_BASE + (r * 7 + c);
                g_c4Cells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    22 + c * 70, 82 + r * 68, 64, 62,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_c4Cells[r][c], WM_SETFONT, (WPARAM)g_c4GridFont, TRUE);
            }
        }

        StartConnectFourGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_C4_VS_AI) {
            StartConnectFourGame(hwnd, true);
            return 0;
        }
        if (id == ID_C4_2P) {
            StartConnectFourGame(hwnd, false);
            return 0;
        }

        if (id >= ID_C4_CELL_BASE && id < ID_C4_CELL_BASE + 42 && g_c4Engine) {
            int idx = id - ID_C4_CELL_BASE;
            int col = idx % 7;
            char sym = g_c4Engine->get_current_player().get_symbol();

            if (g_c4Engine->submit_move(bgf::Move<char>(-1, col, sym))) {
                g_c4Engine->step_ai();
                UpdateConnectFourScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_c4Engine.reset();
        if (g_c4GridFont) {
            DeleteObject(g_c4GridFont);
            g_c4GridFont = nullptr;
        }
        if (g_c4UiFont) {
            DeleteObject(g_c4UiFont);
            g_c4UiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchConnectFourWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = ConnectFourWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "ConnectFourGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "ConnectFourGUIWindow", "Connect Four (6x7)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 535, 530,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
