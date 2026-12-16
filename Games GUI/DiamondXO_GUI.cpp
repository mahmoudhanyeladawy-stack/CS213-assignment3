#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "Diamond_XO.h"

namespace {

constexpr int ID_DIA_VS_AI = 101;
constexpr int ID_DIA_2P = 102;
constexpr int ID_DIA_CELL_BASE = 1100;

HWND g_diaCells[7][7] = {};
HWND g_diaStatus = nullptr;
HFONT g_diaGridFont = nullptr;
HFONT g_diaUiFont = nullptr;
std::unique_ptr<bgf::GameEngine<char>> g_diaEngine;

void UpdateDiamondScreen(HWND hwnd) {
    if (!g_diaEngine) return;

    const auto board = g_diaEngine->get_board().get_display_matrix();
    bool isOver = (g_diaEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < DiamondBoard::SIZE; ++r) {
        for (int c = 0; c < DiamondBoard::SIZE; ++c) {
            if (!DiamondBoard::is_playable(r, c)) {
                ShowWindow(g_diaCells[r][c], SW_HIDE);
                continue;
            }
            ShowWindow(g_diaCells[r][c], SW_SHOW);
            char ch = board[r][c];
            char label[2] = { (ch == DiamondBoard::EMPTY) ? ' ' : ch, '\0' };
            SetWindowTextA(g_diaCells[r][c], label);
            EnableWindow(g_diaCells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_diaEngine->get_status_message();
        SetWindowTextA(g_diaStatus, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_diaEngine->get_current_player().get_name() +
                        " (Line of 4 + Line of 3)";
        SetWindowTextA(g_diaStatus, turn.c_str());
    }
}

void StartDiamondGame(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<DiamondBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI) {
        p2 = std::make_shared<DiamondAIPlayer>("Diamond AI", 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }

    g_diaEngine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdateDiamondScreen(hwnd);
}

LRESULT CALLBACK DiamondWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_diaUiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_diaGridFont = CreateFontA(
            24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnAI = CreateWindowA(
            "BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            55, 12, 175, 32, hwnd, (HMENU)(INT_PTR)ID_DIA_VS_AI, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            240, 12, 175, 32, hwnd, (HMENU)(INT_PTR)ID_DIA_2P, nullptr, nullptr);
        SendMessageA(btnAI, WM_SETFONT, (WPARAM)g_diaUiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_diaUiFont, TRUE);

        g_diaStatus = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 50, 430, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_diaStatus, WM_SETFONT, (WPARAM)g_diaUiFont, TRUE);

        for (int r = 0; r < DiamondBoard::SIZE; ++r) {
            for (int c = 0; c < DiamondBoard::SIZE; ++c) {
                int id = ID_DIA_CELL_BASE + (r * DiamondBoard::SIZE + c);
                g_diaCells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    22 + c * 62, 82 + r * 62, 56, 56,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_diaCells[r][c], WM_SETFONT, (WPARAM)g_diaGridFont, TRUE);
            }
        }

        StartDiamondGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_DIA_VS_AI) {
            StartDiamondGame(hwnd, true);
            return 0;
        }
        if (id == ID_DIA_2P) {
            StartDiamondGame(hwnd, false);
            return 0;
        }

        if (id >= ID_DIA_CELL_BASE &&
            id < ID_DIA_CELL_BASE + (DiamondBoard::SIZE * DiamondBoard::SIZE) &&
            g_diaEngine) {
            int idx = id - ID_DIA_CELL_BASE;
            int row = idx / DiamondBoard::SIZE;
            int col = idx % DiamondBoard::SIZE;
            if (!DiamondBoard::is_playable(row, col)) return 0;

            char sym = g_diaEngine->get_current_player().get_symbol();
            if (g_diaEngine->submit_move(bgf::Move<char>(row, col, sym))) {
                g_diaEngine->step_ai();
                UpdateDiamondScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_diaEngine.reset();
        if (g_diaGridFont) {
            DeleteObject(g_diaGridFont);
            g_diaGridFont = nullptr;
        }
        if (g_diaUiFont) {
            DeleteObject(g_diaUiFont);
            g_diaUiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchDiamondXOWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = DiamondWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "DiamondXOGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "DiamondXOGUIWindow", "Diamond X-O (7x7)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 480, 560,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
