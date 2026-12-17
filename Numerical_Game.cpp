#include "Numerical_Game.h"
#include<iostream>
#include<limits>
#include <optional>


NumericalBoard::NumericalBoard() :bgf::Board<int>(3, 3, 0) {}

// Returns true if num is outside 1..9 or has already been placed on the board
bool NumericalBoard::is_number_used(int num) const {
    if (num < 1 || num>9) 
        return true;
    return used_nums[num];
}

bool NumericalBoard::is_odd_turn() const {
    return(n_moves % 2 == 0);
}

bool NumericalBoard::is_line_15(int a, int b, int c) const {
    return a != 0 && b != 0 && c != 0 && (a + b + c == 15);
}

// Checks whether a number is unused and matches the parity required on the current turn
bool NumericalBoard::valid_for_turn(int num) const {
    if (num < 1 || num>9 || used_nums[num])
        return false;
    return is_odd_turn() ? (num % 2 == 1) : (num % 2 == 0);
}

// Validates and applies a placement move, marking the chosen number as used
bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    // Ensure target cell is empty and in bounds, and the number is valid for this turn
    if (!in_bounds(x, y) || board[x][y] != 0 || !valid_for_turn(num))
        return false;

    board[x][y] = num;
    used_nums[num] = true;
    ++n_moves;
    return true;
}

// Checks if any row, column, or diagonal sums to the target number 15
bool NumericalBoard::is_win(const bgf::Player<int>&) const {
    for (int i = 0;i < 3;++i) {
        if (is_line_15(board[i][0], board[i][1], board[i][2])) return true;
        if (is_line_15(board[0][i], board[1][i], board[2][i])) return true;
    }
    return is_line_15(board[0][0], board[1][1], board[2][2]) || is_line_15(board[0][2], board[1][1], board[2][0]);
}

// Returns true when all 9 cells are filled and the player has not won
bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>>NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>>moves;
    bool odd_turn = is_odd_turn();

    if (symbol == 1 && !odd_turn) return moves;
    if (symbol == 2 && odd_turn) return moves;

    // Pair every empty cell with every number valid for the current turn
    for (int i = 0;i < 3;++i) {
        for (int j = 0;j < 3;++j) {
            if (board[i][j] != 0) continue;
            for (int num = 1;num <= 9;++num) {
                if (valid_for_turn(num)) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }
    return moves;
}
