#pragma once

#include "BoardGame_Framework.h"

// Diamond Tic-Tac-Toe: 25 playable cells shaped as a diamond inside a 7x7 matrix.
// Win: a line of 4 AND a line of 3 in two different directions (may share one mark).
class DiamondBoard : public bgf::Board<char> {
public:
    static constexpr int SIZE = 7;
    static constexpr int CELLS = 25;
    static constexpr char EMPTY = '.';
    static constexpr char OUTSIDE = ' ';

    DiamondBoard();

    static bool is_playable(int x, int y);

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

private:
    bool has_winning_pattern(char s) const;
};

// Depth-limited minimax (alpha-beta) with a heuristic.
class DiamondAIPlayer : public bgf::Player<char> {
public:
    DiamondAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;

private:
    int negamax(bgf::Board<char>& board, char turn, int depth, int alpha, int beta) const;
    int evaluate(const bgf::Board<char>& board, char s) const;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
