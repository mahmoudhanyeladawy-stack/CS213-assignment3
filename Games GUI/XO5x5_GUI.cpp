#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "XO_5x5.h"

namespace {

constexpr int ID_5X5_VS_AI = 91;
constexpr int ID_5X5_2P = 92;
constexpr int ID_5X5_CELL_BASE = 1000;

HWND g_5x5Cells[5][5] = {};
HWND g_5x5Status = nullptr;
HFONT g_5x5GridFont = nullptr;
HFONT g_5x5UiFont = nullptr;
std::unique_ptr<bgf::GameEngine<char>> g_5x5Engine;

void Update5x5Screen(HWND hwnd) {
    if (!g_5x5Engine) return;

    const auto board = g_5x5Engine->get_board().get_display_matrix();
    bool isOver = (g_5x5Engine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_5x5Cells[r][c], label);
            EnableWindow(g_5x5Cells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_5x5Engine->get_status_message();
        SetWindowTextA(g_5x5Status, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_5x5Engine->get_current_player().get_name() +
                        " | Moves: " + std::to_string(g_5x5Engine->get_board().get_n_moves()) + "/24";
        SetWindowTextA(g_5x5Status, turn.c_str());
    }
}

void Start5x5Game(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<XO5x5Board>(' ');
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI) {
        p2 = std::make_shared<XO5x5AIPlayer>("5x5 AI", 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }

    g_5x5Engine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    Update5x5Screen(hwnd);
}

LRESULT CALLBACK XO5x5WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_5x5UiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_5x5GridFont = CreateFontA(
            32, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnAI = CreateWindowA(
            "BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            30, 12, 175, 32, hwnd, (HMENU)(INT_PTR)ID_5X5_VS_AI, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            215, 12, 175, 32, hwnd, (HMENU)(INT_PTR)ID_5X5_2P, nullptr, nullptr);
        SendMessageA(btnAI, WM_SETFONT, (WPARAM)g_5x5UiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_5x5UiFont, TRUE);

        g_5x5Status = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 50, 380, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_5x5Status, WM_SETFONT, (WPARAM)g_5x5UiFont, TRUE);

        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                int id = ID_5X5_CELL_BASE + (r * 5 + c);
                g_5x5Cells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    22 + c * 76, 82 + r * 76, 70, 70,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_5x5Cells[r][c], WM_SETFONT, (WPARAM)g_5x5GridFont, TRUE);
            }
        }

        Start5x5Game(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_5X5_VS_AI) {
            Start5x5Game(hwnd, true);
            return 0;
        }
        if (id == ID_5X5_2P) {
            Start5x5Game(hwnd, false);
            return 0;
        }

        if (id >= ID_5X5_CELL_BASE && id < ID_5X5_CELL_BASE + 25 && g_5x5Engine) {
            int row = (id - ID_5X5_CELL_BASE) / 5;
            int col = (id - ID_5X5_CELL_BASE) % 5;
            char sym = g_5x5Engine->get_current_player().get_symbol();

            if (g_5x5Engine->submit_move(bgf::Move<char>(row, col, sym))) {
                g_5x5Engine->step_ai();
                Update5x5Screen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_5x5Engine.reset();
        if (g_5x5GridFont) {
            DeleteObject(g_5x5GridFont);
            g_5x5GridFont = nullptr;
        }
        if (g_5x5UiFont) {
            DeleteObject(g_5x5UiFont);
            g_5x5UiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchXO5x5Window(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = XO5x5WndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "XO5x5GUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "XO5x5GUIWindow", "5x5 X-O (24 Moves)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 425, 495,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
