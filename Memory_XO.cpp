#include "Memory_XO.h"
#include "SmartAIPlayer.h"

MemoryBoard::MemoryBoard() : bgf::Board<char>(3, 3, ' ') {}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != ' ') return false;

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
    }
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;

    return false;
}

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (board[i][j] == ' ') moves.emplace_back(i, j, symbol);
    return moves;
}

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    std::vector<std::vector<char>> hidden(3, std::vector<char>(3, ' '));
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (board[i][j] != ' ') hidden[i][j] = '?';
    return hidden;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; ++i) {
        std::string label = std::string("Player ") + symbols[i];
        std::string name = prompt_player_name(label);
       std::cout << "Choose type for " << label << " (1: Human, 2: Random, 3: Smart AI): ";
        int type_choice;
        std::cin >> type_choice;

        if (type_choice == 1) {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        } else if (type_choice == 2) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        } else {
            char opp = (symbols[i] == 'X') ? 'O' : 'X';
            players[i] = std::make_shared<SmartAIPlayer<char>>(name, symbols[i], opp, 6);
        }
    return players;
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << ") enter row and col (0-2): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
