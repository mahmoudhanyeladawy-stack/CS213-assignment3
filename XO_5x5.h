/* --- XO_5x5.h --- */

/* ------------------------------------------
Author: PC
Date: 12/14/2026
------------------------------------------ */

#ifndef XO_5X5_H
#define XO_5X5_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class XO5x5Board : public bgf::Board<char> {
private:
    static constexpr int MAX_MOVES = 24;
    char blank_symbol;

    char opponent_symbol(char sym) const;

public:
    explicit XO5x5Board(char blank = ' ');

    bool update_board(const bgf::Move<char>& move) override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int count_three_in_a_row(char sym) const;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
};

class XO5x5AIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate_board(const bgf::Board<char>& board) const;

public:
    XO5x5AIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class XO5x5ConsoleUI : public bgf::ConsoleUI<char> {
private:
    char blank_symbol;

public:
    explicit XO5x5ConsoleUI(char blank = ' ', int width = 2);

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    void show_final_scores(const XO5x5Board& board) const;
};

#endif // XO_5X5_H
