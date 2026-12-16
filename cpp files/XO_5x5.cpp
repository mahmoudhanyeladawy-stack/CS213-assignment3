/* --- XO_5x5.cpp --- */

/* ------------------------------------------
author: PC
date: 12/14/2026
------------------------------------------ */

#include "XO_5x5.h"

#include "XO_5x5.h"
#include <iostream>
#include <limits>

XO5x5Board::XO5x5Board(char blank)
    : bgf::Board<char>(5, 5, blank), blank_symbol(blank) {
}

char XO5x5Board::opponent_symbol(char sym) const {
    return (sym == 'X') ? 'O' : 'X';
}

bool XO5x5Board::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();

    if (!in_bounds(r, c)) {
        return false;
    }
    if (n_moves >= MAX_MOVES) {
        return false;
    }
    if (board[r][c] != blank_symbol) {
        return false;
    }

    board[r][c] = move.get_symbol();
    ++n_moves;
    return true;
}

std::vector<bgf::Move<char>> XO5x5Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= MAX_MOVES) {
        return moves;
    }

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == blank_symbol) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }

    return moves;
}

int XO5x5Board::count_three_in_a_row(char sym) const {
    int count = 0;

    // 1. الصفوف الأفقية
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 3; ++c) {
            if (board[r][c] == sym &&
                board[r][c + 1] == sym &&
                board[r][c + 2] == sym) {
                ++count;
            }
        }
    }

    // 2. الأعمدة الرأسية
    for (int c = 0; c < columns; ++c) {
        for (int r = 0; r <= rows - 3; ++r) {
            if (board[r][c] == sym &&
                board[r + 1][c] == sym &&
                board[r + 2][c] == sym) {
                ++count;
            }
        }
    }

    // 3. الأقطار من أعلى اليسار إلى أسفل اليمين
    for (int r = 0; r <= rows - 3; ++r) {
        for (int c = 0; c <= columns - 3; ++c) {
            if (board[r][c] == sym &&
                board[r + 1][c + 1] == sym &&
                board[r + 2][c + 2] == sym) {
                ++count;
            }
        }
    }

    // 4. الأقطار من أعلى اليمين إلى أسفل اليسار
    for (int r = 0; r <= rows - 3; ++r) {
        for (int c = 2; c < columns; ++c) {
            if (board[r][c] == sym &&
                board[r + 1][c - 1] == sym &&
                board[r + 2][c - 2] == sym) {
                ++count;
            }
        }
    }

    return count;
}

bool XO5x5Board::is_win(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) {
        return false;
    }
    char me = player.get_symbol();
    return count_three_in_a_row(me) > count_three_in_a_row(opponent_symbol(me));
}

bool XO5x5Board::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) {
        return false;
    }
    char me = player.get_symbol();
    return count_three_in_a_row(me) < count_three_in_a_row(opponent_symbol(me));
}

bool XO5x5Board::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) {
        return false;
    }
    char me = player.get_symbol();
    return count_three_in_a_row(me) == count_three_in_a_row(opponent_symbol(me));
}

XO5x5AIPlayer::XO5x5AIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char XO5x5AIPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int XO5x5AIPlayer::evaluate_board(const bgf::Board<char>& board) const {
    const auto* specific = dynamic_cast<const XO5x5Board*>(&board);
    if (!specific) {
        return 0;
    }
    return specific->count_three_in_a_row(symbol) -
           specific->count_three_in_a_row(opponent_symbol());
}

std::optional<bgf::Move<char>> XO5x5AIPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) {
        return std::nullopt;
    }

    auto moves = board->get_valid_moves(symbol);
    if (moves.empty()) {
        return std::nullopt;
    }

    bool has_best = false;
    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves.front();

    for (const auto& move : moves) {
        auto copy = board->clone();
        if (!copy || !copy->update_board(move)) {
            continue;
        }

        int score = evaluate_board(*copy);
        // أفضلية بسيطة للمركز (2, 2) عند تساوي النقاط المباشرة
        if (move.get_x() == 2 && move.get_y() == 2) {
            score += 1;
        }

        if (!has_best || score > best_score) {
            has_best = true;
            best_score = score;
            best_move = move;
        }
    }

    return has_best ? std::optional<bgf::Move<char>>(best_move) : moves.front();
}

XO5x5ConsoleUI::XO5x5ConsoleUI(char blank, int width)
    : bgf::ConsoleUI<char>(width), blank_symbol(blank) {
}

std::optional<bgf::Move<char>> XO5x5ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r = -1;
    int c = -1;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter row and col (0 to 4): ";

    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(r, c, player.get_symbol());
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO5x5ConsoleUI::setup_players() {
    std::array<char, 2> symbols{ 'X', 'O' };
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        std::string label = "Player " + std::to_string(i + 1) + " (" + symbols[i] + ")";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
            break;
        case bgf::PlayerType::AI:
            players[i] = std::make_shared<XO5x5AIPlayer>(name, symbols[i]);
            break;
        case bgf::PlayerType::HUMAN:
        default:
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
            break;
        }
    }

    return players;
}

void XO5x5ConsoleUI::show_final_scores(const XO5x5Board& board) const {
    std::cout << "\nFinal 3-in-a-row count -> X: " << board.count_three_in_a_row('X')
            << " | O: " << board.count_three_in_a_row('O') << "\n";
}
