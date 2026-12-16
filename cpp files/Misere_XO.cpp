#include "Misere_XO.h"


namespace {
    char other(char s) { return s == 'X' ? 'O' : 'X'; }

    bgf::Player<char> probe(char s) {
        return bgf::Player<char>("probe", s, bgf::PlayerType::AI);
    }
}

bool MisereBoard::is_win(const bgf::Player<char>&) const {
    return false; // nobody wins by their own line
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return XOBoard::is_win(player); // three in a row = loss
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_lose(player);
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

MisereAIPlayer::MisereAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int MisereAIPlayer::negamax(bgf::Board<char>& board, char turn, int alpha, int beta) const {
    // The previous player just completed a line, so the player to move wins.
    if (board.is_lose(probe(other(turn)))) return 100 - board.get_n_moves();
    if (board.is_draw(probe(other(turn)))) return 0;

    int best = -1000;
    for (const auto& move : board.get_valid_moves(turn)) {
        board.update_board(move);
        int score = -negamax(board, other(turn), -beta, -alpha);
        board.undo_move(move);

        if (score > best) best = score;
        if (score > alpha) alpha = score;
        if (alpha >= beta) break;
    }
    return best;
}

std::optional<bgf::Move<char>> MisereAIPlayer::choose_move() {
    if (!boardPtr) return std::nullopt;
    auto sim = boardPtr->clone();

    std::optional<bgf::Move<char>> best_move;
    int best = -1000;
    for (const auto& move : sim->get_valid_moves(symbol)) {
        sim->update_board(move);
        int score = -negamax(*sim, other(symbol), -1000, 1000);
        sim->undo_move(move);

        if (score > best) {
            best = score;
            best_move = move;
        }
    }
    return best_move;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    display_message("Misere X-O: avoid making three in a row!");

    auto create = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<MisereAIPlayer>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    auto x = create("Player X", 'X');
    auto o = create("Player O", 'O');
    return { x, o };
}
