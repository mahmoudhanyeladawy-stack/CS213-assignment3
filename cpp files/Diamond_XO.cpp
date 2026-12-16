#include "Diamond_XO.h"

#include <algorithm>
#include <cstdlib>

namespace {
    // horizontal, vertical, diagonal, anti-diagonal
    constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    constexpr int WIN_SCORE = 1000000;
    constexpr int SEARCH_DEPTH = 4;

    char other(char s) { return s == 'X' ? 'O' : 'X'; }

    bgf::Player<char> probe(char s) {
        return bgf::Player<char>("probe", s, bgf::PlayerType::AI);
    }
}

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(SIZE, SIZE, OUTSIDE) {
    for (int i = 0; i < SIZE; ++i)
        for (int j = 0; j < SIZE; ++j)
            if (is_playable(i, j)) board[i][j] = EMPTY;
}

bool DiamondBoard::is_playable(int x, int y) {
    return std::abs(x - 3) + std::abs(y - 3) <= 3;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != EMPTY) return false;
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == EMPTY || board[x][y] == OUTSIDE) return false;
    board[x][y] = EMPTY;
    --n_moves;
    return true;
}

bool DiamondBoard::has_winning_pattern(char s) const {
    int longest[4] = { 0, 0, 0, 0 }; // longest run in each direction

    for (int d = 0; d < 4; ++d) {
        for (int i = 0; i < SIZE; ++i) {
            for (int j = 0; j < SIZE; ++j) {
                int x = i, y = j, len = 0;
                while (in_bounds(x, y) && board[x][y] == s) {
                    ++len;
                    x += DIRS[d][0];
                    y += DIRS[d][1];
                }
                longest[d] = std::max(longest[d], len);
            }
        }
    }

    for (int a = 0; a < 4; ++a)
        for (int b = 0; b < 4; ++b)
            if (a != b && longest[a] >= 4 && longest[b] >= 3) return true;
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    return has_winning_pattern(player.get_symbol());
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == CELLS && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < SIZE; ++i)
        for (int j = 0; j < SIZE; ++j)
            if (board[i][j] == EMPTY) moves.emplace_back(i, j, symbol);
    // Center cells first: better moves early means more alpha-beta pruning.
    std::stable_sort(moves.begin(), moves.end(), [](const auto& a, const auto& b) {
        return std::abs(a.get_x() - 3) + std::abs(a.get_y() - 3)
             < std::abs(b.get_x() - 3) + std::abs(b.get_y() - 3);
    });
    return moves;
}

DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

// Score every window of 3 or 4 cells that only one player can still fill.
int DiamondAIPlayer::evaluate(const bgf::Board<char>& board, char s) const {
    int score = 0;
    for (const auto& d : DIRS) {
        for (int i = 0; i < DiamondBoard::SIZE; ++i) {
            for (int j = 0; j < DiamondBoard::SIZE; ++j) {
                for (int len = 3; len <= 4; ++len) {
                    int mine = 0, theirs = 0, k = 0;
                    for (; k < len; ++k) {
                        int x = i + k * d[0], y = j + k * d[1];
                        if (!board.in_bounds(x, y) || !DiamondBoard::is_playable(x, y)) break;
                        if (board.get_cell(x, y) == s) ++mine;
                        else if (board.get_cell(x, y) == other(s)) ++theirs;
                    }
                    if (k < len) continue; // window leaves the diamond
                    if (theirs == 0) score += mine * mine * mine;
                    if (mine == 0) score -= theirs * theirs * theirs;
                }
            }
        }
    }
    return score;
}

int DiamondAIPlayer::negamax(bgf::Board<char>& board, char turn, int depth, int alpha, int beta) const {
    if (board.is_win(probe(other(turn)))) return -(WIN_SCORE + depth);
    if (board.is_draw(probe(other(turn)))) return 0;
    if (depth == 0) return evaluate(board, turn);

    int best = -2 * WIN_SCORE;
    for (const auto& move : board.get_valid_moves(turn)) {
        board.update_board(move);
        int score = -negamax(board, other(turn), depth - 1, -beta, -alpha);
        board.undo_move(move);

        best = std::max(best, score);
        alpha = std::max(alpha, score);
        if (alpha >= beta) break;
    }
    return best;
}

std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move() {
    if (!boardPtr) return std::nullopt;
    auto sim = boardPtr->clone();

    std::optional<bgf::Move<char>> best_move;
    int best = -2 * WIN_SCORE;
    for (const auto& move : sim->get_valid_moves(symbol)) {
        sim->update_board(move);
        if (sim->is_win(*this)) return move;
        int score = -negamax(*sim, other(symbol), SEARCH_DEPTH - 1, -2 * WIN_SCORE, -best);
        sim->undo_move(move);

        if (score > best) {
            best = score;
            best_move = move;
        }
    }
    return best_move;
}

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    display_message("Diamond X-O: make a line of 4 and a line of 3 in different directions.");

    auto create = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<DiamondAIPlayer>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    auto x = create("Player X", 'X');
    auto o = create("Player O", 'O');
    return { x, o };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column of a '.' cell: ";

    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
