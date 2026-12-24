#include "FourByFour_XO.h"
#include "SmartAIPlayer.h"

FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4, ' ') {
    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int fx = *move.get_from_x(), fy = *move.get_from_y();
    int tx = move.get_x(), ty = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[fx][fy] != sym || board[tx][ty] != ' ') return false;

    int dr = fx - tx, dc = fy - ty;
    if (dr * dr + dc * dc != 1) return false;

    board[tx][ty] = sym;
    board[fx][fy] = ' ';
    n_moves++;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 2; ++j) {
            if (board[i][j] == s && board[i][j + 1] == s && board[i][j + 2] == s) return true;
            if (board[j][i] == s && board[j + 1][i] == s && board[j + 2][i] == s) return true;
        }
    }

    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            if (board[i][j] == s && board[i + 1][j + 1] == s && board[i + 2][j + 2] == s) return true;
            if (board[i][j + 2] == s && board[i + 1][j + 1] == s && board[i + 2][j] == s) return true;
        }
    }

    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    return get_valid_moves('X').empty() && get_valid_moves('O').empty();
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dx[4] = { -1, 1, 0, 0 };
    const int dy[4] = { 0, 0, -1, 1 };

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] == symbol) {
                for (int k = 0; k < 4; ++k) {
                    int nr = r + dx[k], nc = c + dy[k];
                    if (in_bounds(nr, nc) && board[nr][nc] == ' ')
                        moves.emplace_back(nr, nc, symbol, r, c);
                }
            }
        }
    }
    return moves;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; ++i) {
        std::string label = std::string("Player ") + symbols[i];
        std::string name = prompt_player_name(label);
        if (prompt_player_type(label) == bgf::PlayerType::HUMAN)
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        else
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
    }
    return players;
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << player.get_name() << " (" << player.get_symbol() << ") enter from_row from_col to_row to_col: ";
    if (!(std::cin >> fx >> fy >> tx >> ty)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}
