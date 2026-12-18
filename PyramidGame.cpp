#include "PyramidGame.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <utility>

// Pyramid Tic-Tac-Toe: a pyramid-shaped board inside a 3x5 grid.
//   row 0:       . . X . .        (1 cell,  col 2)
//   row 1:       . X X X .        (3 cells, cols 1-3)
//   row 2:       X X X X X        (5 cells, cols 0-4)
// 9 playable cells in total. Cells outside the pyramid are BLOCKED.

namespace {
    // All winning lines (3 cells each) on the pyramid, as (row, col) pairs.
    constexpr std::array<std::array<std::pair<int, int>, 3>, 7> WIN_LINES = { {
            // horizontal lines
            { { { 1, 1 },{ 1, 2 },{ 1, 3 } } },
            { { { 2, 0 },{ 2, 1 },{ 2, 2 } } },
            { { { 2, 1 },{ 2, 2 },{ 2, 3 } } },
            { { { 2, 2 },{ 2, 3 },{ 2, 4 } } },
            // vertical line through the apex
            { { { 0, 2 },{ 1, 2 },{ 2, 2 } } },
            // the two diagonals from the apex down to the base corners
            { { { 0, 2 },{ 1, 1 },{ 2, 0 } } },
            { { { 0, 2 },{ 1, 3 },{ 2, 4 } } }
        } };
}


// Start with everything BLOCKED, then open up only the pyramid cells.
PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, BLOCKED) {
    board[0][2] = BLANK;            // top

    for (int c = 1; c <= 3; ++c) {  // middle row
        board[1][c] = BLANK;
    }

    for (int c = 0; c <= 4; ++c) {  // bottom row
        board[2][c] = BLANK;
    }
}

// True if (x, y) is one of the 9 playable pyramid cells.
bool PyramidBoard::is_pyramid_cell(int x, int y) const {
    if (!in_bounds(x, y)) return false;
    if (x == 0) return y == 2;
    if (x == 1) return y >= 1 && y <= 3;
    if (x == 2) return y >= 0 && y <= 4;
    return false;
}

// Place a symbol on an empty pyramid cell.
bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_pyramid_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

// Remove a symbol (for AI backtracking).
bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_pyramid_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    if (n_moves > 0) {
        --n_moves;
    }
    return true;
}

// True if `s` fills any of the 7 winning lines.
bool PyramidBoard::is_win_symbol(char s) const {
    for (const auto& line : WIN_LINES) {
        if (board[line[0].first][line[0].second] == s &&
            board[line[1].first][line[1].second] == s &&
            board[line[2].first][line[2].second] == s) {
            return true;
        }
    }
    return false;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return is_win_symbol(player.get_symbol());
}

// Draw: nobody won and all playable cells are filled.
bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) {
        return false;
    }
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    if (is_win_symbol(opp)) {
        return false;
    }
    return n_moves >= TOTAL_CELLS;
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

// All empty pyramid cells are legal moves.
std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(TOTAL_CELLS);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_pyramid_cell(r, c) && board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}


// ==================== PyramidSmartAI ====================

PyramidSmartAI::PyramidSmartAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char PyramidSmartAI::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Heuristic: for each winning line owned by only one side, add (or subtract)
// points: 2 pieces on the line = 10 (threat), 1 piece = 2. Opponent threats
// are weighted slightly higher (12) so the AI prefers blocking.
int PyramidSmartAI::evaluate_board(const PyramidBoard& b) const {
    char me = this->symbol;
    char opp = opponent_symbol();

    if (b.is_win_symbol(me)) return 100;
    if (b.is_win_symbol(opp)) return -100;

    int score = 0;
    for (const auto& line : WIN_LINES) {
        int my_count = 0;
        int opp_count = 0;
        for (const auto& [r, c] : line) {
            char cell = b.get_cell(r, c);
            if (cell == me) ++my_count;
            else if (cell == opp) ++opp_count;
        }
        if (my_count > 0 && opp_count == 0) {
            score += (my_count == 2) ? 10 : 2;
        }
        else if (opp_count > 0 && my_count == 0) {
            score -= (opp_count == 2) ? 12 : 2;
        }
    }
    return score;
}

// Minimax with alpha-beta pruning. With only 9 cells the search always
// reaches a terminal state, so evaluate_board is not used here.
// `depth` counts UP so quicker wins / slower losses score better.
int PyramidSmartAI::minimax(PyramidBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    char me = this->symbol;
    char opp = opponent_symbol();

    if (sim_board.is_win_symbol(me)) return 100 - depth;
    if (sim_board.is_win_symbol(opp)) return -100 + depth;
    if (sim_board.get_n_moves() >= PyramidBoard::TOTAL_CELLS) return 0; // full board: draw

    char turn_sym = is_maximizing ? me : opp;
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(turn_sym);
    if (moves.empty()) return 0;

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

// Score every legal move with minimax and play the best one.
std::optional<bgf::Move<char>> PyramidSmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    // Search on a clone so the real board is untouched.
    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim_board = dynamic_cast<PyramidBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}


// ==================== PyramidConsoleUI ====================

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Draw the pyramid: blocked cells are left blank so only the pyramid shape
// shows. Column indices are printed on top, row indices on the left.
void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    // Column header
    std::cout << "\n     ";
    for (int j = 0; j < cols; ++j) {
        std::cout << "   " << j;
    }
    std::cout << "\n";

    for (int i = 0; i < rows; ++i) {
        // Cell row: "|X| " for playable cells, spaces for blocked ones
        std::cout << " " << i << "   ";
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] != PyramidBoard::BLOCKED) {
                std::cout << "|" << matrix[i][j] << "| ";
            }
            else {
                std::cout << "    ";
            }
        }
        std::cout << "\n";

        // Separator line under the row, drawn only below playable cells of the next row
        if (i + 1 < rows) {
            std::cout << "     ";
            for (int j = 0; j < cols; ++j) {
                if (matrix[i + 1][j] != PyramidBoard::BLOCKED) {
                    std::cout << "----";
                }
                else {
                    std::cout << "    ";
                }
            }
            std::cout << "\n";
        }
    }
    std::cout << "\n" << std::flush;
}

// Create both players from the user's choices.
std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<PyramidSmartAI>(name, symbol);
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

// Read "row col". Only the number format is checked here; whether the cell
// is a valid empty pyramid cell is checked later by update_board().
std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row (0-2) and col (0-4): ";

    while (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two integers (row col): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
