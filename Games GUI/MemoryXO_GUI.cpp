#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "Memory_XO.h"
#include "SmartAIPlayer.h"

namespace {

constexpr int ID_MEM_VS_AI = 31;
constexpr int ID_MEM_2P = 32;
constexpr int ID_MEM_CELL_BASE = 400;

HWND g_memCells[3][3] = {};
HWND g_memStatus = nullptr;
HFONT g_memGridFont = nullptr;
HFONT g_memUiFont = nullptr;
std::unique_ptr<bgf::GameEngine<char>> g_memEngine;

void UpdateMemoryScreen(HWND hwnd) {
    if (!g_memEngine) return;

    const auto board = g_memEngine->get_board().get_display_matrix();
    bool isOver = (g_memEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_memCells[r][c], label);
            EnableWindow(g_memCells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_memEngine->get_status_message();
        SetWindowTextA(g_memStatus, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_memEngine->get_current_player().get_name() +
                           " (Marks hidden as '?')";
        SetWindowTextA(g_memStatus, turn.c_str());
    }
}

void StartMemoryGame(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<MemoryBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI) {
        p2 = std::make_shared<SmartAIPlayer<char>>("Smart AI", 'O', 'X', 6);
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }

    g_memEngine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdateMemoryScreen(hwnd);
}

LRESULT CALLBACK MemoryWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_memUiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_memGridFont = CreateFontA(
            56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnAI = CreateWindowA(
            "BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35, hwnd, (HMENU)(INT_PTR)ID_MEM_VS_AI, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35, hwnd, (HMENU)(INT_PTR)ID_MEM_2P, nullptr, nullptr);
        SendMessageA(btnAI, WM_SETFONT, (WPARAM)g_memUiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_memUiFont, TRUE);

        g_memStatus = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 60, 325, 25, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_memStatus, WM_SETFONT, (WPARAM)g_memUiFont, TRUE);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = ID_MEM_CELL_BASE + (r * 3 + c);
                g_memCells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 95 + r * 105, 100, 100,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_memCells[r][c], WM_SETFONT, (WPARAM)g_memGridFont, TRUE);
            }
        }

        StartMemoryGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_MEM_VS_AI) {
            StartMemoryGame(hwnd, true);
            return 0;
        }
        if (id == ID_MEM_2P) {
            StartMemoryGame(hwnd, false);
            return 0;
        }

        if (id >= ID_MEM_CELL_BASE && id < ID_MEM_CELL_BASE + 9 && g_memEngine) {
            int row = (id - ID_MEM_CELL_BASE) / 3;
            int col = (id - ID_MEM_CELL_BASE) % 3;
            char sym = g_memEngine->get_current_player().get_symbol();

            if (g_memEngine->submit_move(bgf::Move<char>(row, col, sym))) {
                g_memEngine->step_ai();
                UpdateMemoryScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_memEngine.reset();
        if (g_memGridFont) {
            DeleteObject(g_memGridFont);
            g_memGridFont = nullptr;
        }
        if (g_memUiFont) {
            DeleteObject(g_memUiFont);
            g_memUiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

void LaunchMemoryXOWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = MemoryWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "MemoryXOGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "MemoryXOGUIWindow", "Memory X-O",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 465,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
