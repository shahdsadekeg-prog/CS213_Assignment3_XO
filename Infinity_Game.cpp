#include "Infinity_Game.h"
#include <iostream>
#include <limits>
#include<string>

// Infinity Tic-Tac-Toe: normal 3x3 rules, but only the 6 most recent pieces
// stay on the board. Once more than 6 moves have been made, the oldest piece
// disappears after each new move. The game never ends in a draw.

InfinityBoard::InfinityBoard() :bgf::Board<char>(3, 3, '.') {}

// True if `sym` fills a full row, column or diagonal.
bool InfinityBoard::has_three(char sym) const {
    for (int i = 0; i < 3; ++i)
    {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) return true; // row i
        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym) return true; // column i
    }
    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) return true; // main diagonal
    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) return true; // anti-diagonal

    return false;
}

// Place a piece, record it in move_history (oldest first), and once more than
// 6 moves exist remove the oldest piece from the board. Because both players'
// moves share the history, each player ends up with at most 3 pieces on board.
bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x(), c = move.get_y();
    char sym = move.get_symbol();
    if (!this->in_bounds(r, c) || board[r][c] != '.')
        return false;
    board[r][c] = sym;
    move_history.push_back({ r,c });
    ++n_moves;
    if (n_moves > 6 && !move_history.empty()) {
        auto oldest = move_history.front();
        move_history.pop_front();
        board[oldest.first][oldest.second] = '.'; // free the oldest cell again
    }
    return true;
}
bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}
// There is no losing condition on its own and no draw: the game continues
// until someone makes three in a row.
bool InfinityBoard::is_lose(const bgf::Player<char>& player) const {
    return false;
}
bool InfinityBoard::is_draw(const bgf::Player<char>& player) const {
    return false;
}
bool InfinityBoard::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_lose(player) || is_draw(player);
}
// Every currently empty cell is a legal move (cells freed by the
// disappearing pieces become available again).
std::vector<bgf::Move<char>>InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>>moves;
    for (int r = 0;r < rows;++r) {
        for (int c = 0;c < columns;++c) {
            if (board[r][c] == '.')
                moves.emplace_back(r, c, symbol);
        }
    }
    return moves;
}
