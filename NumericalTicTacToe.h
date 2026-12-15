#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Player identity: 1 = odd-number player, 2 = even-number player.
class NumericalBoard : public bgf::Board<int> {
private:
    std::array<bool, 10> used{};

    bool has_fifteen_line() const {
        for (int r = 0; r < 3; ++r) {
            if (board[r][0] != 0 && board[r][1] != 0 && board[r][2] != 0 &&
                board[r][0] + board[r][1] + board[r][2] == 15) return true;
        }

        for (int c = 0; c < 3; ++c) {
            if (board[0][c] != 0 && board[1][c] != 0 && board[2][c] != 0 &&
                board[0][c] + board[1][c] + board[2][c] == 15) return true;
        }

        if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0 &&
            board[0][0] + board[1][1] + board[2][2] == 15) return true;

        if (board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0 &&
            board[0][2] + board[1][1] + board[2][0] == 15) return true;

        return false;
    }

public:
    NumericalBoard() : bgf::Board<int>(3, 3, 0) {}

    bool update_board(const bgf::Move<int>& move) override {
        const int r = move.get_x();
        const int c = move.get_y();
        const int number = move.get_symbol();

        if (!in_bounds(r, c) || board[r][c] != 0) return false;
        if (number < 1 || number > 9 || used[number]) return false;

        // Player 1 moves first and must use odd numbers; Player 2 uses even numbers.
        const bool oddTurn = (n_moves % 2 == 0);
        if ((number % 2 == 1) != oddTurn) return false;

        board[r][c] = number;
        used[number] = true;
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<int>&) const override {
        // The player who completes any line totaling exactly 15 wins.
        return has_fifteen_line();
    }

    bool is_draw(const bgf::Player<int>&) const override {
        return n_moves == 9 && !has_fifteen_line();
    }

    std::vector<bgf::Move<int>> get_valid_moves(int playerId) const override {
        std::vector<bgf::Move<int>> moves;
        const int parity = (playerId == 1) ? 1 : 0;

        for (int number = 1; number <= 9; ++number) {
            if (number % 2 != parity || used[number]) continue;

            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    if (board[r][c] == 0) moves.emplace_back(r, c, number);
                }
            }
        }
        return moves;
    }

    bool number_was_used(int number) const {
        return number >= 1 && number <= 9 && used[number];
    }
};

class NumericalUI : public bgf::ConsoleUI<int> {
private:
    std::string ask_name(const std::string& label) {
        std::string name;
        std::cout << "Enter " << label << " name: ";
        std::getline(std::cin >> std::ws, name);
        return name;
    }

    int ask_player_type(const std::string& label) {
        int choice = 0;
        std::cout << "\nChoose " << label << " type:\n"
                  << "1. Human\n"
                  << "2. Random computer\n"
                  << "> ";
        while (!(std::cin >> choice) || choice < 1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Please enter 1 or 2: ";
        }
        return choice;
    }

public:
    NumericalUI() : bgf::ConsoleUI<int>(3) {}

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override {
        std::array<std::shared_ptr<bgf::Player<int>>, 2> players;

        std::cout << "=== Numerical Tic-Tac-Toe ===\n"
                  << "Player 1 uses odd numbers (1, 3, 5, 7, 9).\n"
                  << "Player 2 uses even numbers (2, 4, 6, 8).\n"
                  << "Make a row, column, or diagonal totaling 15.\n\n";

        for (int i = 0; i < 2; ++i) {
            const std::string label = (i == 0) ? "Player 1 (odd)" : "Player 2 (even)";
            const std::string name = ask_name(label);
            const int type = ask_player_type(label);

            if (type == 2) {
                players[i] = std::make_shared<bgf::RandomPlayer<int>>(name, i + 1);
            } else {
                players[i] = std::make_shared<bgf::Player<int>>(
                    name, i + 1, bgf::PlayerType::HUMAN);
            }
        }
        return players;
    }

    std::optional<bgf::Move<int>> get_human_move(
        const bgf::Player<int>& player) override {

        int row, col, number;
        std::cout << "\n" << player.get_name() << "'s turn ("
                  << (player.get_symbol() == 1 ? "ODD" : "EVEN") << " numbers).\n";
        std::cout << "Enter row, column, and number (example: 0 1 5): ";

        if (!(std::cin >> row >> col >> number)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return bgf::Move<int>(row, col, number);
    }
};

class NumericalGame {
public:
    void start() {
        auto board = std::make_shared<NumericalBoard>();
        auto ui = std::make_shared<NumericalUI>();
        auto players = ui->setup_players();

        bgf::GameEngine<int> engine(board, players, ui);
        engine.run();
    }
};
