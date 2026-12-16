#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "XO_Game.h"

namespace{

constexpr int ID_CLASSIC_VS_AI = 1;
constexpr int ID_CLASSIC_2P = 2;
constexpr int ID_CLASSIC_CELL_BASE = 100;

HWND g_classicCells[3][3] = {};
HWND g_classicStatus = nullptr;
HFONT g_classicFont = nullptr;
HFONT g_classicUiFont = nullptr;
std::unique_ptr<bgf::GameEngine<char>> g_classicEngine;

void UpdateClassicScreen(HWND hwnd) {
    if (!g_classicEngine) return;

    const auto board = g_classicEngine->get_board().get_display_matrix();
    bool isOver = (g_classicEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_classicCells[r][c], label);
            EnableWindow(g_classicCells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_classicEngine->get_status_message();
        SetWindowTextA(g_classicStatus, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_classicEngine->get_current_player().get_name();
        SetWindowTextA(g_classicStatus, turn.c_str());
    }
}

void StartClassicGame(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<XOBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI) {
        p2 = std::make_shared<XOMinimaxPlayer>("Smart AI", 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }

    g_classicEngine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdateClassicScreen(hwnd);
}

LRESULT CALLBACK ClassicXOWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_classicUiFont = CreateFontA(
            15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_classicFont = CreateFontA(
            56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnAI = CreateWindowA(
            "BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35, hwnd, (HMENU)(INT_PTR)ID_CLASSIC_VS_AI, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35, hwnd, (HMENU)(INT_PTR)ID_CLASSIC_2P, nullptr, nullptr);
        SendMessageA(btnAI, WM_SETFONT, (WPARAM)g_classicUiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_classicUiFont, TRUE);

        g_classicStatus = CreateWindowA(
            "STATIC", "Turn: Player X", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 310, 25, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_classicStatus, WM_SETFONT, (WPARAM)g_classicUiFont, TRUE);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = ID_CLASSIC_CELL_BASE + (r * 3 + c);
                g_classicCells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 95 + r * 105, 100, 100,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_classicCells[r][c], WM_SETFONT, (WPARAM)g_classicFont, TRUE);
            }
        }

        StartClassicGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_CLASSIC_VS_AI) {
            StartClassicGame(hwnd, true);
            return 0;
        }
        if (id == ID_CLASSIC_2P) {
            StartClassicGame(hwnd, false);
            return 0;
        }

        if (id >= ID_CLASSIC_CELL_BASE && id < ID_CLASSIC_CELL_BASE + 9 && g_classicEngine) {
            int row = (id - ID_CLASSIC_CELL_BASE) / 3;
            int col = (id - ID_CLASSIC_CELL_BASE) % 3;
            char sym = g_classicEngine->get_current_player().get_symbol();

            if (g_classicEngine->submit_move(bgf::Move<char>(row, col, sym))) {
                g_classicEngine->step_ai();
                UpdateClassicScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_classicEngine.reset();
        if (g_classicFont) {
            DeleteObject(g_classicFont);
            g_classicFont = nullptr;
        }
        if (g_classicUiFont) {
            DeleteObject(g_classicUiFont);
            g_classicUiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

}
void LaunchClassicXOWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = ClassicXOWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "ClassicXOGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "ClassicXOGUIWindow", "Classic X-O",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 465,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
