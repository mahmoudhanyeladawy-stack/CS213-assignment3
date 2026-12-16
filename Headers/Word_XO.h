/* --- Word_XO.h --- */

/* ------------------------------------------
Author: PC
Date: 12/15/2026
------------------------------------------ */

#ifndef WORD_XO_H
#define WORD_XO_H

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

class WordBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = '.';

private:
    std::unordered_set<std::string> dictionary;

    static char normalize_letter(char ch);
    void load_dictionary(const std::string& filename);
    bool is_valid_word(char a, char b, char c) const;

public:
    explicit WordBoard(const std::string& dict_path = "dic.txt");

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;

    bool has_dictionary_loaded() const;
};

class WordRandomPlayer : public bgf::Player<char> {
private:
    std::mt19937 rng{ std::random_device{}() };

public:
    WordRandomPlayer(std::string name, char symbol = ' ');

    std::optional<bgf::Move<char>> choose_move() override;
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

#endif // WORD_XO_H
