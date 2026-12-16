#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "NumericalTicTacToe.h"

namespace {

constexpr int ID_NUM_VS_BOT = 41;
constexpr int ID_NUM_2P = 42;
constexpr int ID_NUM_PICK_BASE = 450; // 1..9 -> 451..459
constexpr int ID_NUM_CELL_BASE = 500;

HWND g_numCells[3][3] = {};
HWND g_numPickBtns[9] = {};
HWND g_numStatus = nullptr;
HFONT g_numGridFont = nullptr;
HFONT g_numUiFont = nullptr;
int g_selectedNumber = 1;
std::unique_ptr<bgf::GameEngine<int>> g_numEngine;

void UpdateNumericalScreen(HWND hwnd) {
    if (!g_numEngine) return;

    const auto board = g_numEngine->get_board().get_display_matrix();
    const auto* numBoard = dynamic_cast<const NumericalBoard*>(&g_numEngine->get_board());
    bool isOver = (g_numEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            std::string label = (board[r][c] == 0) ? " " : std::to_string(board[r][c]);
            SetWindowTextA(g_numCells[r][c], label.c_str());
            EnableWindow(g_numCells[r][c], !isOver);
        }
    }

    int turnSymbol = g_numEngine->get_current_player().get_symbol(); // 1 = odd, 2 = even
    bool expectOdd = (turnSymbol == 1);

    for (int n = 1; n <= 9; ++n) {
        bool used = numBoard ? numBoard->number_was_used(n) : false;
        bool rightParity = ((n % 2 == 1) == expectOdd);
        EnableWindow(g_numPickBtns[n - 1], !isOver && !used && rightParity);
    }

    if (g_selectedNumber < 1 || g_selectedNumber > 9 ||
        (numBoard && numBoard->number_was_used(g_selectedNumber)) ||
        ((g_selectedNumber % 2 == 1) != expectOdd)) {
        g_selectedNumber = 0;
        for (int n = 1; n <= 9; ++n) {
            bool used = numBoard ? numBoard->number_was_used(n) : false;
            if (!used && ((n % 2 == 1) == expectOdd)) {
                g_selectedNumber = n;
                break;
            }
        }
    }

    if (isOver) {
        std::string msg = g_numEngine->get_status_message();
        SetWindowTextA(g_numStatus, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string parityText = expectOdd ? "ODD" : "EVEN";
        std::string selText = (g_selectedNumber > 0) ? std::to_string(g_selectedNumber) : "-";
        std::string turn = "Turn: " + g_numEngine->get_current_player().get_name() +
                    " (" + parityText + ") | Num: " + selText;
        SetWindowTextA(g_numStatus, turn.c_str());
    }
}

void StartNumericalGame(HWND hwnd, bool vsBot) {
    auto board = std::make_shared<NumericalBoard>();
    auto p1 = std::make_shared<bgf::Player<int>>("Player 1", 1, bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<int>> p2;
    if (vsBot) {
        p2 = std::make_shared<bgf::RandomPlayer<int>>("Random Bot", 2);
    } else {
        p2 = std::make_shared<bgf::Player<int>>("Player 2", 2, bgf::PlayerType::HUMAN);
    }

    g_selectedNumber = 1;
    g_numEngine = std::make_unique<bgf::GameEngine<int>>(
        board, std::array<std::shared_ptr<bgf::Player<int>>, 2>{ p1, p2 }, nullptr);
    UpdateNumericalScreen(hwnd);
}

LRESULT CALLBACK NumericalWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_numUiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_numGridFont = CreateFontA(
            48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnBot = CreateWindowA(
            "BUTTON", "New: Human vs Bot", WS_VISIBLE | WS_CHILD,
            20, 12, 150, 32, hwnd, (HMENU)(INT_PTR)ID_NUM_VS_BOT, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 12, 150, 32, hwnd, (HMENU)(INT_PTR)ID_NUM_2P, nullptr, nullptr);
        SendMessageA(btnBot, WM_SETFONT, (WPARAM)g_numUiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_numUiFont, TRUE);

        g_numStatus = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 50, 325, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_numStatus, WM_SETFONT, (WPARAM)g_numUiFont, TRUE);

        for (int n = 1; n <= 9; ++n) {
            std::string lbl = std::to_string(n);
            g_numPickBtns[n - 1] = CreateWindowA(
                "BUTTON", lbl.c_str(), WS_VISIBLE | WS_CHILD,
                20 + (n - 1) * 35, 80, 30, 28,
                hwnd, (HMENU)(INT_PTR)(ID_NUM_PICK_BASE + n), nullptr, nullptr);
            SendMessageA(g_numPickBtns[n - 1], WM_SETFONT, (WPARAM)g_numUiFont, TRUE);
        }

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = ID_NUM_CELL_BASE + (r * 3 + c);
                g_numCells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 118 + r * 100, 100, 95,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_numCells[r][c], WM_SETFONT, (WPARAM)g_numGridFont, TRUE);
            }
        }

        StartNumericalGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_NUM_VS_BOT) {
            StartNumericalGame(hwnd, true);
            return 0;
        }
        if (id == ID_NUM_2P) {
            StartNumericalGame(hwnd, false);
            return 0;
        }

        if (id > ID_NUM_PICK_BASE && id <= ID_NUM_PICK_BASE + 9) {
            g_selectedNumber = id - ID_NUM_PICK_BASE;
            UpdateNumericalScreen(hwnd);
            return 0;
        }

        if (id >= ID_NUM_CELL_BASE && id < ID_NUM_CELL_BASE + 9 && g_numEngine) {
            if (g_selectedNumber >= 1 && g_selectedNumber <= 9) {
                int row = (id - ID_NUM_CELL_BASE) / 3;
                int col = (id - ID_NUM_CELL_BASE) % 3;

                if (g_numEngine->submit_move(bgf::Move<int>(row, col, g_selectedNumber))) {
                    g_numEngine->step_ai();
                    UpdateNumericalScreen(hwnd);
                }
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_numEngine.reset();
        if (g_numGridFont) {
            DeleteObject(g_numGridFont);
            g_numGridFont = nullptr;
        }
        if (g_numUiFont) {
            DeleteObject(g_numUiFont);
            g_numUiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchNumericalXOWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = NumericalWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "NumericalXOGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "NumericalXOGUIWindow", "Numerical X-O (Sum 15)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 445,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
