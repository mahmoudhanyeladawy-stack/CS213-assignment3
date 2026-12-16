/* --- Word_XO.cpp --- */

/* ------------------------------------------
author: PC
date: 12/15/2026
------------------------------------------ */

#include "Word_XO.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <utility>

WordBoard::WordBoard(const std::string& dict_path)
    : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary(dict_path);
}

char WordBoard::normalize_letter(char ch) {
    unsigned char uc = static_cast<unsigned char>(ch);
    if (!std::isalpha(uc)) return '\0';
    return static_cast<char>(std::toupper(uc));
}

void WordBoard::load_dictionary(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Warning: Could not open dictionary file '" << filename << "'.\n";
        return;
    }

    std::string word;
    while (file >> word) {
        if (word.size() == 3) {
            std::string clean;
            clean.reserve(3);
            bool valid = true;
            for (char c : word) {
                char norm = normalize_letter(c);
                if (norm == '\0') {
                    valid = false;
                    break;
                }
                clean.push_back(norm);
            }
            if (valid) {
                dictionary.insert(clean);
            }
        }
    }
}

bool WordBoard::is_valid_word(char a, char b, char c) const {
    if (a == BLANK || b == BLANK || c == BLANK) return false;
    std::string candidate;
    candidate.reserve(3);
    candidate.push_back(normalize_letter(a));
    candidate.push_back(normalize_letter(b));
    candidate.push_back(normalize_letter(c));
    return dictionary.find(candidate) != dictionary.end();
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = normalize_letter(move.get_symbol());

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != BLANK) return false;
    if (letter == '\0') return false;

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;

    for (int i = 0; i < 3; ++i) {
        if (is_valid_word(board[i][0], board[i][1], board[i][2])) {
            return true;
        }
        if (is_valid_word(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    if (is_valid_word(board[0][0], board[1][1], board[2][2])) {
        return true;
    }
    if (is_valid_word(board[0][2], board[1][1], board[2][0])) {
        return true;
    }

    return false;
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    return n_moves >= rows * columns;
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    (void)symbol;
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 * 26);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    moves.emplace_back(i, j, ch);
                }
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    auto copy = std::make_unique<WordBoard>();
    copy->dictionary = this->dictionary;
    copy->board = this->board;
    copy->n_moves = this->n_moves;
    return copy;
}

bool WordBoard::has_dictionary_loaded() const {
    return !dictionary.empty();
}

WordRandomPlayer::WordRandomPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::RANDOM) {}

std::optional<bgf::Move<char>> WordRandomPlayer::choose_move() {
    const auto* b = dynamic_cast<const WordBoard*>(this->get_board_ptr());
    if (!b) return std::nullopt;

    std::vector<bgf::Move<char>> moves = b->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    std::uniform_int_distribution<int> dist(0, static_cast<int>(moves.size()) - 1);
    return moves[dist(rng)];
}

WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    for (int i = 0; i < 2; ++i) {
        std::string label = "Player " + std::to_string(i + 1);
        std::string name = prompt_player_name(label);

        std::cout << "Choose " << label << " type:\n"
                << "1. Human\n"
                << "2. Random Computer\n> ";
        int choice = 1;
        while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Enter 1 or 2: ";
        }

        char marker = static_cast<char>('1' + i);
        if (choice == 2) {
            players[i] = std::make_shared<WordRandomPlayer>(name, marker);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, marker, bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r = -1, c = -1;
    char letter = '\0';

    std::cout << player.get_name() << "'s turn. Enter row (0-2), col (0-2), and letter (A-Z): ";
    if (!(std::cin >> r >> c >> letter)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(r, c, letter);
}
