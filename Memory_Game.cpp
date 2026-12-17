#include "Memory_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <optional>

using namespace std;

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}


// Places a symbol on an empty in-bounds cell and increments the move counter
bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    // Reject moves outside the grid or on already occupied cells
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}



bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s)
            || (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s)
        || (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}


// Returns true when all 9 cells are filled without a win for the given player
bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}


unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}


// Collects all currently available blank cells as candidate moves for the given symbol
vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}


// Builds a display grid where occupied cells are hidden behind '?' to test memory
std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display(rows, std::vector<char>(columns, BLANK));

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != BLANK) {
                display[i][j] = '?';
            }
        }
    }

    return display;
}


