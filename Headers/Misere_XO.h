#pragma once

#include "XO_Game.h"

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
    int negamax(bgf::Board<char>& board, char turn, int alpha, int beta) const;
};

class MisereConsoleUI : public XOConsoleUI {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

};
