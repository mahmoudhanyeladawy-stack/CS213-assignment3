#pragma once

#include "XO_Game.h"

// Misere (Inverse) Tic-Tac-Toe: completing three of your own marks LOSES.
// Placing, undo and valid moves are the same as XOBoard, so we reuse them.
class MisereBoard : public XOBoard {
public:
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class MisereAIPlayer : public bgf::Player<char> {
public:
    MisereAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;

private:
    // Best score for the player who is about to move.
    int negamax(bgf::Board<char>& board, char turn, int alpha, int beta) const;
};

// Human input is the same as classic X-O; only player setup differs (different AI).
class MisereConsoleUI : public XOConsoleUI {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<MisereBoard>(*this);
    }

    bool undo_move(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        if (!in_bounds(x, y) || board[x][y] == ' ') return false;
        board[x][y] = ' ';
        --n_moves;
        return true;
    }
};
