#pragma once
#include "BoardGame_Framework.h"

class PyramidBoard : public bgf::Board<char> {
private:
    bool is_valid_cell(int x, int y) const;

public:
    PyramidBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<PyramidBoard>(*this);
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

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI() : bgf::ConsoleUI<char>(3) {}
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
