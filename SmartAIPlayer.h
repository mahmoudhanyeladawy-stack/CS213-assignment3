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

    int minimax(bgf::Board<T>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
        bgf::Player<T> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
        bgf::Player<T> opp_probe("Opponent", opponent_symbol, bgf::PlayerType::HUMAN);

        if (sim_board.is_win(self_probe) || sim_board.is_lose(opp_probe)) {
            return 1000 - depth;
        }
        if (sim_board.is_win(opp_probe) || sim_board.is_lose(self_probe)) {
            return depth - 1000;
        }
        if (sim_board.is_draw(self_probe) || depth >= max_depth) {
            return 0;
        }

        T current_sym = is_maximizing ? this->symbol : opponent_symbol;
        auto moves = sim_board.get_valid_moves(current_sym);
        if (moves.empty()) {
            return 0;
        }

        if (is_maximizing) {
            int best_score = std::numeric_limits<int>::min();
            for (const auto& move : moves) {
                sim_board.update_board(move);
                int score = minimax(sim_board, depth + 1, alpha, beta, false);
                sim_board.undo_move(move);
                best_score = std::max(best_score, score);
                alpha = std::max(alpha, best_score);
                if (beta <= alpha) break;
            }
            return best_score;
        } else {
            int best_score = std::numeric_limits<int>::max();
            for (const auto& move : moves) {
                sim_board.update_board(move);
                int score = minimax(sim_board, depth + 1, alpha, beta, true);
                sim_board.undo_move(move);
                best_score = std::min(best_score, score);
                beta = std::min(beta, best_score);
                if (beta <= alpha) break;
            }
            return best_score;
        }
    }

public:
    SmartAIPlayer(std::string name, T symbol, T opp_symbol, int depth = 6)
        : bgf::Player<T>(std::move(name), symbol, bgf::PlayerType::AI),
          opponent_symbol(opp_symbol),
          max_depth(depth) {}

    std::optional<bgf::Move<T>> choose_move() override {
        const bgf::Board<T>* board = this->get_board_ptr();
        if (!board) return std::nullopt;

        std::unique_ptr<bgf::Board<T>> sim_board = board->clone();
        if (!sim_board) return std::nullopt;

        auto candidates = sim_board->get_valid_moves(this->symbol);
        if (candidates.empty()) return std::nullopt;

        int best_score = std::numeric_limits<int>::min();
        std::optional<bgf::Move<T>> best_move = candidates[0];
        int alpha = std::numeric_limits<int>::min();
        int beta = std::numeric_limits<int>::max();

        for (const auto& move : candidates) {
            sim_board->update_board(move);
            int score = minimax(*sim_board, 0, alpha, beta, false);
            sim_board->undo_move(move);

            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
            alpha = std::max(alpha, best_score);
        }

        return best_move;
    }
};
