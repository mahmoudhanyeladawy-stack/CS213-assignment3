#include "Pyramid_XO.h"
#include "SmartAIPlayer.h"

bool PyramidBoard::is_valid_cell(int x, int y) const {
    return (x == 0 && y == 2) ||
           (x == 1 && y >= 1 && y <= 3) ||
           (x == 2 && y >= 0 && y <= 4);
}

PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, ' ') {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 5; ++j)
            if (is_valid_cell(i, j)) board[i][j] = '.';
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || !is_valid_cell(x, y) || board[x][y] != '.') return false;

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    if (board[0][2] == s && board[1][2] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
    if (board[0][2] == s && board[1][3] == s && board[2][4] == s) return true;
    if (board[1][1] == s && board[1][2] == s && board[1][3] == s) return true;

    for (int j = 0; j <= 2; ++j)
        if (board[2][j] == s && board[2][j + 1] == s && board[2][j + 2] == s) return true;

    return false;
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 5; ++j)
            if (is_valid_cell(i, j) && board[i][j] == '.')
                moves.emplace_back(i, j, symbol);
    return moves;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };

   for (int i = 0; i < 2; ++i) {
        std::string label = std::string("Player ") + symbols[i];
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        } else if (type == bgf::PlayerType::AI) {
            char opp = (symbols[i] == 'X') ? 'O' : 'X';
            players[i] = std::make_shared<SmartAIPlayer<char>>(name, symbols[i], opp, 7);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << ") enter row and col: ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
