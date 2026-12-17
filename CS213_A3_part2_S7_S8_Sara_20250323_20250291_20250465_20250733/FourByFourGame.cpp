#include "FourByFourGame.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>

// 4x4 sliding Tic-Tac-Toe: each player has 4 pieces on opposite edges.
// A move slides one piece one step (up/down/left/right) into an empty cell.
// First to line up 3 in a row (horizontal, vertical or diagonal) wins.

// Starting position: O X O X on the top row, X O X O on the bottom row.
FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {

    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };
}

// Apply a slide move. The move carries both origin (from) and target (to).
bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false; // a slide needs a source cell
    }

    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }

    if (from_x == to_x && from_y == to_y) {
        return false; // must actually move
    }

    // Only orthogonal single-step moves are allowed (Manhattan distance 1).
    int manhattan = std::abs(to_x - from_x) + std::abs(to_y - from_y);
    if (manhattan != 1) {
        return false;
    }

    // Source must hold the player's own piece; destination must be empty.
    if (board[from_x][from_y] != sym || board[to_x][to_y] != BLANK) {
        return false;
    }

    board[to_x][to_y] = sym;
    board[from_x][from_y] = BLANK;
    ++n_moves;
    return true;
}

// Reverse a slide: move the piece back from target to origin.
bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }

    // Sanity check that the board really is in the "after move" state.
    if (board[to_x][to_y] != sym || board[from_x][from_y] != BLANK) {
        return false;
    }

    board[from_x][from_y] = sym;
    board[to_x][to_y] = BLANK;
    if (n_moves > 0) {
        --n_moves;
    }
    return true;
}

// True if symbol `s` has 3 in a row anywhere on the 4x4 board.
bool FourByFourBoard::is_win_symbol(char s) const {
    // Horizontal: each row has two possible starting columns (0 and 1).
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s && board[r][c + 2] == s) {
                return true;
            }
        }
    }

    // Vertical: each column has two possible starting rows (0 and 1).
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            if (board[r][c] == s && board[r + 1][c] == s && board[r + 2][c] == s) {
                return true;
            }
        }
    }

    // Diagonals going down-right, starting at (0,1) and (1,0).
    // NOTE: the two length-3 segments on the main diagonal itself
    // ((0,0)-(2,2) and (1,1)-(3,3)) are NOT checked, so they don't count as wins.
    static constexpr std::array<std::array<std::pair<int, int>, 3>, 2> diag_dr = { {
        { { { 0, 1 },{ 1, 2 },{ 2, 3 } } },
        { { { 1, 0 },{ 2, 1 },{ 3, 2 } } }
    } };
    for (const auto& line : diag_dr) {
        if (board[line[0].first][line[0].second] == s &&
            board[line[1].first][line[1].second] == s &&
            board[line[2].first][line[2].second] == s) {
            return true;
        }
    }

    // Diagonals going down-left, starting at (0,2) and (1,3).
    // Likewise, the anti-diagonal (0,3),(1,2),(2,1),(3,0) is not checked.
    static constexpr std::array<std::array<std::pair<int, int>, 3>, 2> diag_dl = { {
        { { { 0, 2 },{ 1, 1 },{ 2, 0 } } },
        { { { 1, 3 },{ 2, 2 },{ 3, 1 } } }
    } };
    for (const auto& line : diag_dl) {
        if (board[line[0].first][line[0].second] == s &&
            board[line[1].first][line[1].second] == s &&
            board[line[2].first][line[2].second] == s) {
            return true;
        }
    }

    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return is_win_symbol(player.get_symbol());
}

// Draw only if nobody has won and neither side can move.
bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) {
        return false;
    }
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    if (is_win_symbol(opp)) {
        return false;
    }
    return get_valid_moves('X').empty() && get_valid_moves('O').empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

// Generate all slides: for each of the player's pieces, try the 4 neighbours
// and keep those that are inside the board and empty.
std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    static constexpr std::array<std::pair<int, int>, 4> dirs = { {
        { -1, 0 },{ 1, 0 },{ 0, -1 },{ 0, 1 } // up, down, left, right
    } };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == symbol) {
                for (const auto& [dr, dc] : dirs) {
                    int nr = r + dr;
                    int nc = c + dc;
                    if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                        // Move(to_x, to_y, symbol, from_x, from_y)
                        moves.emplace_back(nr, nc, symbol, r, c);
                    }
                }
            }
        }
    }

    return moves;
}


// ==================== FourByFourSmartAI ====================

FourByFourSmartAI::FourByFourSmartAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourSmartAI::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Static evaluation: big score for a win/loss, otherwise look at all 20
// possible 3-cell lines. A line only matters if one side occupies it alone:
// 2 pieces = strong threat, 1 piece = mild potential.
int FourByFourSmartAI::evaluate_board(const FourByFourBoard& b) const {
    char me = this->symbol;
    char opp = opponent_symbol();

    if (b.is_win_symbol(me)) return 10000;
    if (b.is_win_symbol(opp)) return -10000;

    // All 20 length-3 lines: 8 horizontal, 8 vertical, 4 diagonal.
    static constexpr std::array<std::array<std::pair<int, int>, 3>, 20> lines = { {
            // horizontal
            { { { 0, 0 },{ 0, 1 },{ 0, 2 } } },{ { { 0, 1 },{ 0, 2 },{ 0, 3 } } },
            { { { 1, 0 },{ 1, 1 },{ 1, 2 } } },{ { { 1, 1 },{ 1, 2 },{ 1, 3 } } },
            { { { 2, 0 },{ 2, 1 },{ 2, 2 } } },{ { { 2, 1 },{ 2, 2 },{ 2, 3 } } },
            { { { 3, 0 },{ 3, 1 },{ 3, 2 } } },{ { { 3, 1 },{ 3, 2 },{ 3, 3 } } },
            // vertical
            { { { 0, 0 },{ 1, 0 },{ 2, 0 } } },{ { { 1, 0 },{ 2, 0 },{ 3, 0 } } },
            { { { 0, 1 },{ 1, 1 },{ 2, 1 } } },{ { { 1, 1 },{ 2, 1 },{ 3, 1 } } },
            { { { 0, 2 },{ 1, 2 },{ 2, 2 } } },{ { { 1, 2 },{ 2, 2 },{ 3, 2 } } },
            { { { 0, 3 },{ 1, 3 },{ 2, 3 } } },{ { { 1, 3 },{ 2, 3 },{ 3, 3 } } },
            // diagonal
            { { { 0, 1 },{ 1, 2 },{ 2, 3 } } },{ { { 1, 0 },{ 2, 1 },{ 3, 2 } } },
            { { { 0, 2 },{ 1, 1 },{ 2, 0 } } },{ { { 1, 3 },{ 2, 2 },{ 3, 1 } } }
        } };

    int score = 0;
    for (const auto& line : lines) {
        int my_count = 0;
        int opp_count = 0;
        for (const auto& [r, c] : line) {
            char cell = b.get_cell(r, c);
            if (cell == me) ++my_count;
            else if (cell == opp) ++opp_count;
        }
        if (my_count > 0 && opp_count == 0) {
            score += (my_count == 2) ? 25 : 4;   // my open line
        }
        else if (opp_count > 0 && my_count == 0) {
            score -= (opp_count == 2) ? 30 : 4;  // opponent's open line (weighted slightly more: defend first)
        }
    }

    return score;
}

// Minimax with alpha-beta pruning. `depth` counts UP from 0 to MAX_DEPTH.
// Wins are adjusted by depth so faster wins / slower losses score better.
int FourByFourSmartAI::minimax(FourByFourBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    char me = this->symbol;
    char opp = opponent_symbol();

    if (sim_board.is_win_symbol(me)) return 10000 - depth;
    if (sim_board.is_win_symbol(opp)) return -10000 + depth;
    if (depth >= MAX_DEPTH) {
        return evaluate_board(sim_board); // search horizon reached
    }

    char turn_sym = is_maximizing ? me : opp;
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(turn_sym);
    if (moves.empty()) {
        return 0; // side to move is stuck: treated as neutral
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            sim_board.update_board(m);
            int val = minimax(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(m);
            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break; // prune
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            sim_board.update_board(m);
            int val = minimax(sim_board, depth + 1, alpha, beta, true);
            sim_board.undo_move(m);
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break; // prune
        }
        return best;
    }
}

// Evaluate each legal slide with minimax and return the best-scoring one.
std::optional<bgf::Move<char>> FourByFourSmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    // Clone so the search never modifies the real game state.
    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim_board = dynamic_cast<FourByFourBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        // Opponent moves next, so the recursive call is a minimizing node.
        int score = minimax(*sim_board, 0, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}


// ==================== FourByFourConsoleUI ====================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Create the two players (human / random / smart AI) from user choices.
std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourSmartAI>(name, symbol);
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

// Read four integers: source cell then destination cell.
// Only the format is checked here; legality is validated by update_board().
std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x, to_y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter source (from_x from_y) and destination (to_x to_y) [0-3]: ";

    while (!(std::cin >> from_x >> from_y >> to_x >> to_y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter four integers (from_x from_y to_x to_y): ";
    }

    return bgf::Move<char>(to_x, to_y, player.get_symbol(), from_x, from_y);
}
