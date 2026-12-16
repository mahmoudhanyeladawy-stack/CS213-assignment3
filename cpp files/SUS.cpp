#include "SUS_Game.h"
#include <iostream>
#include <limits>
#include <utility>

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_sus_sequences() const {
    int count = 0;

    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S')
            ++count;

        if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S')
            ++count;
    }

    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S')
        ++count;

    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S')
        ++count;

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    if (symbol != 'S' && symbol != 'U')
        return false;

    int old_count = count_sus_sequences();
    board[x][y] = symbol;
    ++n_moves;

    int new_points = count_sus_sequences() - old_count;
    if (symbol == 'S')
        s_score += new_points;
    else
        u_score += new_points;

    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK)
        return false;

    char symbol = board[x][y];
    int old_count = count_sus_sequences();
    board[x][y] = BLANK;
    --n_moves;
    int removed_points = old_count - count_sus_sequences();

    if (symbol == 'S')
        s_score -= removed_points;
    else
        u_score -= removed_points;

    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 9)
        return false;

    char symbol = player.get_symbol();
    char other_symbol = (symbol == 'S') ? 'U' : 'S';
    return get_score(symbol) > get_score(other_symbol);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 9)
        return false;

    char symbol = player.get_symbol();
    char other_symbol = (symbol == 'S') ? 'U' : 'S';
    return get_score(symbol) < get_score(other_symbol);
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == 9 && s_score == u_score;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (symbol != 'S' && symbol != 'U')
        return moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
        }
    }

    return moves;
}

int SUSBoard::get_score(char symbol) const {
    if (symbol == 'S') return s_score;
    if (symbol == 'U') return u_score;
    return 0;
}

SUSSmartPlayer::SUSSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUSSmartPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSSmartPlayer::minimax(SUSBoard& sim_board, char current_symbol) const {
    if (sim_board.get_n_moves() == 9)
        return sim_board.get_score(this->symbol) -
               sim_board.get_score(opponent_symbol());

    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current_symbol);
    int best_score;

    if (current_symbol == this->symbol) {
        best_score = -1000;
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int score = minimax(sim_board, opponent_symbol());
            sim_board.undo_move(move);
            if (score > best_score)
                best_score = score;
        }
    }
    else {
        best_score = 1000;
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int score = minimax(sim_board, this->symbol);
            sim_board.undo_move(move);
            if (score < best_score)
                best_score = score;
        }
    }

    return best_score;
}

std::optional<bgf::Move<char>> SUSSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> copy = board->clone();
    SUSBoard* sim_board = dynamic_cast<SUSBoard*>(copy.get());
    if (!sim_board)
        return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(this->symbol);
    if (moves.empty())
        return std::nullopt;

    int best_score = -1000;
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, opponent_symbol());
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

SUSConsoleUI::SUSConsoleUI(const SUSBoard* board)
    : bgf::ConsoleUI<char>(3), boardPtr(board) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSSmartPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return { create_player("Player S", 'S'), create_player("Player U", 'U') };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void SUSConsoleUI::display_message(const std::string& message) {
    bgf::ConsoleUI<char>::display_message(message);

    if (boardPtr && boardPtr->get_n_moves() == 9) {
        std::cout << "Final SUS score: S = " << boardPtr->get_score('S')
                  << ", U = " << boardPtr->get_score('U') << "\n";
    }
}
