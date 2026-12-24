#include "Connect_Four.h"
#include "SmartAIPlayer.h"
#include <iostream>
#include <limits>
#include <utility>

FourBoard::FourBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourBoard::update_board(const bgf::Move<char>& move) {
    int column = move.get_y();
    char symbol = move.get_symbol();

    if (column < 0 || column >= columns || board[0][column] != BLANK)
        return false;

    if (symbol != 'X' && symbol != 'O')
        return false;

    for (int row = rows - 1; row >= 0; --row) {
        if (board[row][column] == BLANK) {
            board[row][column] = symbol;
            ++n_moves;
            return true;
        }
    }

    return false;
}

bool FourBoard::undo_move(const bgf::Move<char>& move) {
    int column = move.get_y();

    if (column < 0 || column >= columns)
        return false;

    for (int row = 0; row < rows; ++row) {
        if (board[row][column] != BLANK) {
            if (board[row][column] != move.get_symbol())
                return false;

            board[row][column] = BLANK;
            --n_moves;
            return true;
        }
    }

    return false;
}

bool FourBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] != symbol)
                continue;

            if (column + 3 < columns &&
                board[row][column + 1] == symbol &&
                board[row][column + 2] == symbol &&
                board[row][column + 3] == symbol)
                return true;

            if (row + 3 < rows &&
                board[row + 1][column] == symbol &&
                board[row + 2][column] == symbol &&
                board[row + 3][column] == symbol)
                return true;

            if (row + 3 < rows && column + 3 < columns &&
                board[row + 1][column + 1] == symbol &&
                board[row + 2][column + 2] == symbol &&
                board[row + 3][column + 3] == symbol)
                return true;

            if (row + 3 < rows && column - 3 >= 0 &&
                board[row + 1][column - 1] == symbol &&
                board[row + 2][column - 2] == symbol &&
                board[row + 3][column - 3] == symbol)
                return true;
        }
    }

    return false;
}

bool FourBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == rows * columns;
}

std::unique_ptr<bgf::Board<char>> FourBoard::clone() const {
    return std::make_unique<FourBoard>(*this);
}

std::vector<bgf::Move<char>> FourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (symbol != 'X' && symbol != 'O')
        return moves;

    for (int column = 0; column < columns; ++column) {
        if (board[0][column] == BLANK)
            moves.emplace_back(-1, column, symbol);
    }

    return moves;
}

int FourBoard::evaluate_window(const char cells[4], char ai_symbol,
                              char opponent_symbol) const {
    int ai_count = 0;
    int opponent_count = 0;
    int empty_count = 0;

    for (int i = 0; i < 4; ++i) {
        if (cells[i] == ai_symbol)
            ++ai_count;
        else if (cells[i] == opponent_symbol)
            ++opponent_count;
        else
            ++empty_count;
    }

    if (ai_count == 4) return 100000;
    if (opponent_count == 4) return -100000;
    if (ai_count == 3 && empty_count == 1) return 100;
    if (ai_count == 2 && empty_count == 2) return 10;
    if (opponent_count == 3 && empty_count == 1) return -120;
    if (opponent_count == 2 && empty_count == 2) return -12;

    return 0;
}

int FourBoard::evaluate_position(char ai_symbol, char opponent_symbol) const {
    int score = 0;

    for (int row = 0; row < rows; ++row) {
        if (board[row][3] == ai_symbol) score += 3;
        else if (board[row][3] == opponent_symbol) score -= 3;
    }

    char cells[4];

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column <= columns - 4; ++column) {
            for (int i = 0; i < 4; ++i)
                cells[i] = board[row][column + i];
            score += evaluate_window(cells, ai_symbol, opponent_symbol);
        }
    }

    for (int row = 0; row <= rows - 4; ++row) {
        for (int column = 0; column < columns; ++column) {
            for (int i = 0; i < 4; ++i)
                cells[i] = board[row + i][column];
            score += evaluate_window(cells, ai_symbol, opponent_symbol);
        }
    }

    for (int row = 0; row <= rows - 4; ++row) {
        for (int column = 0; column <= columns - 4; ++column) {
            for (int i = 0; i < 4; ++i)
                cells[i] = board[row + i][column + i];
            score += evaluate_window(cells, ai_symbol, opponent_symbol);
        }
    }

    for (int row = 3; row < rows; ++row) {
        for (int column = 0; column <= columns - 4; ++column) {
            for (int i = 0; i < 4; ++i)
                cells[i] = board[row - i][column + i];
            score += evaluate_window(cells, ai_symbol, opponent_symbol);
        }
    }

    return score;
}

FourMinimaxPlayer::FourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourMinimaxPlayer::minimax(FourBoard& sim_board, int depth,
                               int alpha, int beta, bool maximizing) const {
    bgf::Player<char> ai_probe("AI", this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol(),
                                     bgf::PlayerType::HUMAN);

    if (sim_board.is_win(ai_probe)) return 100000 + depth;
    if (sim_board.is_win(opponent_probe)) return -100000 - depth;

    if (depth == 0 || sim_board.get_n_moves() == 42)
        return sim_board.evaluate_position(this->symbol, opponent_symbol());

    if (maximizing) {
        int best_score = -1000000;
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(this->symbol);

        for (const auto& move : moves) {
            sim_board.update_board(move);
            int score = minimax(sim_board, depth - 1, alpha, beta, false);
            sim_board.undo_move(move);

            if (score > best_score) best_score = score;
            if (best_score > alpha) alpha = best_score;
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = 1000000;
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(opponent_symbol());

        for (const auto& move : moves) {
            sim_board.update_board(move);
            int score = minimax(sim_board, depth - 1, alpha, beta, true);
            sim_board.undo_move(move);

            if (score < best_score) best_score = score;
            if (best_score < beta) beta = best_score;
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> FourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> copy = board->clone();
    FourBoard* sim_board = dynamic_cast<FourBoard*>(copy.get());
    if (!sim_board)
        return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(this->symbol);
    if (moves.empty())
        return std::nullopt;

    int best_score = -1000000;
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 4, -1000000, 1000000, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

FourConsoleUI::FourConsoleUI()
    : bgf::ConsoleUI<char>(2) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

std::optional<bgf::Move<char>> FourConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), choose a column (0 to 6): ";

    while (!(std::cin >> column) || column < 0 || column > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter a column between 0 and 6: ";
    }

    return bgf::Move<char>(-1, column, player.get_symbol());
}
