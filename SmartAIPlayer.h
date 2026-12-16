#pragma once
#include "BoardGame_Framework.h"
#include <algorithm>
#include <limits>
#include <optional>
#include <string>

template <typename T>
class SmartAIPlayer : public bgf::Player<T> {
private:
    T opponent_symbol;
    int max_depth;

    int minimax(bgf::Board<T>& board, int depth, int alpha, int beta, bool is_maximizing) {
        if (board.is_win(this->symbol) || board.is_lose(opponent_symbol)) {
            return 1000 - depth;
        }
        if (board.is_win(opponent_symbol) || board.is_lose(this->symbol)) {
            return depth - 1000;
        }
        if (board.is_draw() || depth >= max_depth) {
            return 0;
        }

        T current_sym = is_maximizing ? this->symbol : opponent_symbol;
        auto moves = board.get_valid_moves(current_sym);
        if (moves.empty()) {
            return 0;
        }

        if (is_maximizing) {
            int best_score = std::numeric_limits<int>::min();
            for (const auto& move : moves) {
                board.update_board(move);
                int score = minimax(board, depth + 1, alpha, beta, false);
                board.undo_move(move);
                best_score = std::max(best_score, score);
                alpha = std::max(alpha, best_score);
                if (beta <= alpha) break;
            }
            return best_score;
        } else {
            int best_score = std::numeric_limits<int>::max();
            for (const auto& move : moves) {
                board.update_board(move);
                int score = minimax(board, depth + 1, alpha, beta, true);
                board.undo_move(move);
                best_score = std::min(best_score, score);
                beta = std::min(beta, best_score);
                if (beta <= alpha) break;
            }
            return best_score;
        }
    }

public:
    SmartAIPlayer(std::string name, T symbol, T opp_symbol, int depth = 5)
        : bgf::Player<T>(name, symbol, bgf::PlayerType::AI),
          opponent_symbol(opp_symbol),
          max_depth(depth) {}

    std::optional<bgf::Move<T>> choose_move() override {
        auto board_copy = this->boardPtr->clone();
        auto moves = board_copy->get_valid_moves(this->symbol);

        if (moves.empty()) {
            return std::nullopt;
        }

        int best_score = std::numeric_limits<int>::min();
        bgf::Move<T> best_move = moves[0];
        int alpha = std::numeric_limits<int>::min();
        int beta = std::numeric_limits<int>::max();

        for (const auto& move : moves) {
            board_copy->update_board(move);
            int score = minimax(*board_copy, 0, alpha, beta, false);
            board_copy->undo_move(move);

            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
            alpha = std::max(alpha, best_score);
        }

        return best_move;
    }
};