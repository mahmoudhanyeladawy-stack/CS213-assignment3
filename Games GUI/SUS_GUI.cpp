#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "SUS.h"

namespace {

constexpr int ID_SUS_VS_AI = 51;
constexpr int ID_SUS_2P = 52;
constexpr int ID_SUS_PICK_S = 53;
constexpr int ID_SUS_PICK_U = 54;
constexpr int ID_SUS_CELL_BASE = 600;

HWND g_susCells[3][3] = {};
HWND g_susStatus = nullptr;
HWND g_susScoreLabel = nullptr;
HFONT g_susGridFont = nullptr;
HFONT g_susUiFont = nullptr;
char g_susSelectedLetter = 'S';
std::shared_ptr<SUSBoard> g_susBoard;
std::unique_ptr<bgf::GameEngine<char>> g_susEngine;

void UpdateSUSScreen(HWND hwnd) {
    if (!g_susEngine || !g_susBoard) return;

    const auto board = g_susEngine->get_board().get_display_matrix();
    bool isOver = (g_susEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_susCells[r][c], label);
            EnableWindow(g_susCells[r][c], !isOver);
        }
    }

    std::string scoreText = "Score -> S: " + std::to_string(g_susBoard->get_score('S')) +
                            " | U: " + std::to_string(g_susBoard->get_score('U')) +
                            " | Letter: " + std::string(1, g_susSelectedLetter);
    SetWindowTextA(g_susScoreLabel, scoreText.c_str());

    if (isOver) {
        std::string msg = g_susEngine->get_status_message();
        SetWindowTextA(g_susStatus, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_susEngine->get_current_player().get_name();
        SetWindowTextA(g_susStatus, turn.c_str());
    }
}

void StartSUSGame(HWND hwnd, bool vsAI) {
    g_susBoard = std::make_shared<SUSBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player S", 'S', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI) {
        p2 = std::make_shared<SUSSmartPlayer>("Smart AI", 'U');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player U", 'U', bgf::PlayerType::HUMAN);
    }

    g_susSelectedLetter = 'S';
    g_susEngine = std::make_unique<bgf::GameEngine<char>>(
        g_susBoard, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdateSUSScreen(hwnd);
}

LRESULT CALLBACK SUSWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_susUiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_susGridFont = CreateFontA(
            56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnAI = CreateWindowA(
            "BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 12, 150, 32, hwnd, (HMENU)(INT_PTR)ID_SUS_VS_AI, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 12, 150, 32, hwnd, (HMENU)(INT_PTR)ID_SUS_2P, nullptr, nullptr);
        SendMessageA(btnAI, WM_SETFONT, (WPARAM)g_susUiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_susUiFont, TRUE);

        g_susStatus = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 50, 325, 22, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_susStatus, WM_SETFONT, (WPARAM)g_susUiFont, TRUE);

        g_susScoreLabel = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 74, 215, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_susScoreLabel, WM_SETFONT, (WPARAM)g_susUiFont, TRUE);

        HWND btnS = CreateWindowA(
            "BUTTON", "S", WS_VISIBLE | WS_CHILD,
            238, 72, 42, 26, hwnd, (HMENU)(INT_PTR)ID_SUS_PICK_S, nullptr, nullptr);
        HWND btnU = CreateWindowA(
            "BUTTON", "U", WS_VISIBLE | WS_CHILD,
            286, 72, 42, 26, hwnd, (HMENU)(INT_PTR)ID_SUS_PICK_U, nullptr, nullptr);
        SendMessageA(btnS, WM_SETFONT, (WPARAM)g_susUiFont, TRUE);
        SendMessageA(btnU, WM_SETFONT, (WPARAM)g_susUiFont, TRUE);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = ID_SUS_CELL_BASE + (r * 3 + c);
                g_susCells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 110 + r * 102, 100, 97,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_susCells[r][c], WM_SETFONT, (WPARAM)g_susGridFont, TRUE);
            }
        }

        StartSUSGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_SUS_VS_AI) {
            StartSUSGame(hwnd, true);
            return 0;
        }
        if (id == ID_SUS_2P) {
            StartSUSGame(hwnd, false);
            return 0;
        }
        if (id == ID_SUS_PICK_S) {
            g_susSelectedLetter = 'S';
            UpdateSUSScreen(hwnd);
            return 0;
        }
        if (id == ID_SUS_PICK_U) {
            g_susSelectedLetter = 'U';
            UpdateSUSScreen(hwnd);
            return 0;
        }

        if (id >= ID_SUS_CELL_BASE && id < ID_SUS_CELL_BASE + 9 && g_susEngine) {
            int row = (id - ID_SUS_CELL_BASE) / 3;
            int col = (id - ID_SUS_CELL_BASE) % 3;

            if (g_susEngine->submit_move(bgf::Move<char>(row, col, g_susSelectedLetter))) {
                g_susEngine->step_ai();
                UpdateSUSScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_susEngine.reset();
        g_susBoard.reset();
        if (g_susGridFont) {
            DeleteObject(g_susGridFont);
            g_susGridFont = nullptr;
        }
        if (g_susUiFont) {
            DeleteObject(g_susUiFont);
            g_susUiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchSUSGameWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = SUSWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "SUSGameGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "SUSGameGUIWindow", "SUS Game",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 445,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
