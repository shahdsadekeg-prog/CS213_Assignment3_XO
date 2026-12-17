#include "FiveByFive_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// 5x5 Tic-Tac-Toe variant: players fill 24 of the 25 cells, then whoever
// has more three-in-a-row sequences (any direction, overlaps count) wins.

// ==================== FiveByFiveBoard ====================

// Create an empty 5x5 board.
FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

// Place a symbol on an empty in-bounds cell. The game stops at 24 moves,
// so a 25th move is rejected.
bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || n_moves >= 24) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

// Remove a previously placed symbol (used by the AI search to backtrack).
bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Count every run of exactly 3 consecutive cells owned by `symbol`.
// Each cell is treated as the START of a run and we look right, down,
// down-right and down-left, so each triplet is counted once.
int FiveByFiveBoard::count_three_in_a_row(char symbol) const {
    int count = 0;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;

            // Horizontal (left to right)
            if (j + 2 < columns &&
                board[i][j + 1] == symbol && board[i][j + 2] == symbol) {
                ++count;
            }

            // Vertical (top to bottom)
            if (i + 2 < rows &&
                board[i + 1][j] == symbol && board[i + 2][j] == symbol) {
                ++count;
            }

            // Diagonal down-right
            if (i + 2 < rows && j + 2 < columns &&
                board[i + 1][j + 1] == symbol && board[i + 2][j + 2] == symbol) {
                ++count;
            }

            // Diagonal down-left
            if (i + 2 < rows && j - 2 >= 0 &&
                board[i + 1][j - 1] == symbol && board[i + 2][j - 2] == symbol) {
                ++count;
            }
        }
    }
    return count;
}

// Result is only decided once all 24 moves are played; the player with
// strictly more triplets wins.
bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;

    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) > count_three_in_a_row(opp);
}

// Loss: the opponent has strictly more triplets (after all moves).
bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;

    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) < count_three_in_a_row(opp);
}

// Draw: equal triplet counts after all moves.
bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;

    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) == count_three_in_a_row(opp);
}

// Polymorphic deep copy of the board.
std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

// Every empty cell is a legal move, until the game ends at 24 moves.
std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves;

    moves.reserve(25 - n_moves);
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
// ==================== FiveByFiveSmartAI ====================

FiveByFiveSmartAI::FiveByFiveSmartAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

// Heuristic score from the AI's point of view:
// 10 points per triplet difference, plus a small bonus/penalty for the center.
int FiveByFiveSmartAI::evaluate(const FiveByFiveBoard& board) const {
    char ai_sym = this->symbol;
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    int ai_triplets = board.count_three_in_a_row(ai_sym);
    int opp_triplets = board.count_three_in_a_row(opp_sym);

    int score = (ai_triplets - opp_triplets) * 10;

    // The center cell takes part in the most lines, so it's worth a little extra.
    if (board.get_cell(2, 2) == ai_sym) score += 2;
    else if (board.get_cell(2, 2) == opp_sym) score -= 2;

    return score;
}

// Depth-limited minimax with alpha-beta pruning.
// Moves are applied and undone in place on the same board (no copying).
int FiveByFiveSmartAI::minimax(FiveByFiveBoard& board, int depth, int alpha, int beta, bool is_maximizing) const {
    // Stop at the depth limit or when the game is over.
    if (depth == 0 || board.get_n_moves() >= 24) {
        return evaluate(board);
    }

    char ai_sym = this->symbol;
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    if (is_maximizing) {
        // AI's turn: pick the highest score.
        int max_eval = std::numeric_limits<int>::min();
        for (const auto& move : board.get_valid_moves(ai_sym)) {
            board.update_board(move);
            int eval = minimax(board, depth - 1, alpha, beta, false);
            board.undo_move(move);

            max_eval = std::max(max_eval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break; // prune: opponent won't allow this branch
        }
        return max_eval;
    }
    else {
        // Opponent's turn: assume they pick the lowest score for the AI.
        int min_eval = std::numeric_limits<int>::max();
        for (const auto& move : board.get_valid_moves(opp_sym)) {
            board.update_board(move);
            int eval = minimax(board, depth - 1, alpha, beta, true);
            board.undo_move(move);

            min_eval = std::min(min_eval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break; // prune
        }
        return min_eval;
    }
}

// Try every legal move, score it with minimax, and return the best one.
std::optional<bgf::Move<char>> FiveByFiveSmartAI::choose_move() {
    const bgf::Board<char>* base_ptr = this->get_board_ptr();
    const auto* original_board = dynamic_cast<const FiveByFiveBoard*>(base_ptr);
    if (!original_board) return std::nullopt;

    // Work on a private copy so the real game board is never touched.
    FiveByFiveBoard sim_board = *original_board;
    auto moves = sim_board.get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    // Search shallower early (many branches), deeper late (fewer branches).
    int search_depth = (sim_board.get_n_moves() < 14) ? 3 : 4;

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves.front();

    for (const auto& move : moves) {
        sim_board.update_board(move);
        // After our move it's the opponent's turn, hence `false`.
        int score = minimax(sim_board, search_depth - 1,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
            false);
        sim_board.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}
// ==================== FiveByFiveConsoleUI ====================

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Ask for name and type (human / random / AI) for both players.
std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FiveByFiveSmartAI>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// Read "row col" (both 0-4) from the console, re-prompting on bad input.
std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and col (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();                                                   // reset error flags
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // discard bad line
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
