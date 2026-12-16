#define NOMINMAX
#include <windows.h>
#include <array>
#include <cctype>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "Word_XO.h"

namespace {

constexpr int ID_WORD_VS_BOT = 61;
constexpr int ID_WORD_2P = 62;
constexpr int ID_WORD_LETTER_EDIT = 63;
constexpr int ID_WORD_CELL_BASE = 700;

HWND g_wordCells[3][3] = {};
HWND g_wordStatus = nullptr;
HWND g_wordLetterEdit = nullptr;
HFONT g_wordGridFont = nullptr;
HFONT g_wordUiFont = nullptr;
std::unique_ptr<bgf::GameEngine<char>> g_wordEngine;

char GetChosenWordLetter() {
    char buf[8] = {};
    if (g_wordLetterEdit) {
        GetWindowTextA(g_wordLetterEdit, buf, sizeof(buf));
    }
    for (char ch : buf) {
        unsigned char uc = static_cast<unsigned char>(ch);
        if (std::isalpha(uc)) {
            return static_cast<char>(std::toupper(uc));
        }
    }
    return 'A';
}

void UpdateWordScreen(HWND hwnd) {
    if (!g_wordEngine) return;

    const auto board = g_wordEngine->get_board().get_display_matrix();
    bool isOver = (g_wordEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char ch = board[r][c];
            char label[2] = { (ch == WordBoard::BLANK) ? ' ' : ch, '\0' };
            SetWindowTextA(g_wordCells[r][c], label);
            EnableWindow(g_wordCells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_wordEngine->get_status_message();
        SetWindowTextA(g_wordStatus, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_wordEngine->get_current_player().get_name() +
                " (Enter A-Z & click cell)";
        SetWindowTextA(g_wordStatus, turn.c_str());
    }
}

void StartWordGame(HWND hwnd, bool vsBot) {
    auto board = std::make_shared<WordBoard>("dic.txt");
    auto p1 = std::make_shared<bgf::Player<char>>("Player 1", '1', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsBot) {
        p2 = std::make_shared<WordRandomPlayer>("Random Bot", '2');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player 2", '2', bgf::PlayerType::HUMAN);
    }

    g_wordEngine = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);
    UpdateWordScreen(hwnd);
}

LRESULT CALLBACK WordWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_wordUiFont = CreateFontA(
            14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_wordGridFont = CreateFontA(
            52, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND btnBot = CreateWindowA(
            "BUTTON", "New: Human vs Bot", WS_VISIBLE | WS_CHILD,
            20, 12, 150, 32, hwnd, (HMENU)(INT_PTR)ID_WORD_VS_BOT, nullptr, nullptr);
        HWND btn2P = CreateWindowA(
            "BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 12, 150, 32, hwnd, (HMENU)(INT_PTR)ID_WORD_2P, nullptr, nullptr);
        SendMessageA(btnBot, WM_SETFONT, (WPARAM)g_wordUiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_wordUiFont, TRUE);

        g_wordStatus = CreateWindowA(
            "STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            15, 50, 325, 22, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_wordStatus, WM_SETFONT, (WPARAM)g_wordUiFont, TRUE);

        HWND lbl = CreateWindowA(
            "STATIC", "Letter (A-Z):", WS_VISIBLE | WS_CHILD,
            85, 76, 95, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(lbl, WM_SETFONT, (WPARAM)g_wordUiFont, TRUE);

        g_wordLetterEdit = CreateWindowA(
            "EDIT", "A", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_CENTER | ES_UPPERCASE,
            185, 74, 55, 26, hwnd, (HMENU)(INT_PTR)ID_WORD_LETTER_EDIT, nullptr, nullptr);
        SendMessageA(g_wordLetterEdit, WM_SETFONT, (WPARAM)g_wordUiFont, TRUE);
        SendMessageA(g_wordLetterEdit, EM_SETLIMITTEXT, 1, 0);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = ID_WORD_CELL_BASE + (r * 3 + c);
                g_wordCells[r][c] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 110 + r * 102, 100, 97,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_wordCells[r][c], WM_SETFONT, (WPARAM)g_wordGridFont, TRUE);
            }
        }

        StartWordGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id == ID_WORD_VS_BOT) {
            StartWordGame(hwnd, true);
            return 0;
        }
        if (id == ID_WORD_2P) {
            StartWordGame(hwnd, false);
            return 0;
        }

        if (id >= ID_WORD_CELL_BASE && id < ID_WORD_CELL_BASE + 9 && g_wordEngine) {
            int row = (id - ID_WORD_CELL_BASE) / 3;
            int col = (id - ID_WORD_CELL_BASE) % 3;
            char letter = GetChosenWordLetter();

            if (g_wordEngine->submit_move(bgf::Move<char>(row, col, letter))) {
                g_wordEngine->step_ai();
                UpdateWordScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        g_wordEngine.reset();
        if (g_wordGridFont) {
            DeleteObject(g_wordGridFont);
            g_wordGridFont = nullptr;
        }
        if (g_wordUiFont) {
            DeleteObject(g_wordUiFont);
            g_wordUiFont = nullptr;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}}

void LaunchWordXOWindow(HINSTANCE hInstance, HWND parent) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = WordWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "WordXOGUIWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);
        registered = true;
    }

    HWND hwnd = CreateWindowA(
        "WordXOGUIWindow", "Word X-O (3-Letter Words)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 445,
        parent, nullptr, hInstance, nullptr);

    if (!hwnd) return;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
