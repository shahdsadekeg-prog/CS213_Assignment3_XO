#include "Infinity_Game.h"
#include <iostream>
#include <limits>
#include<string>

InfinityBoard::InfinityBoard():bgf::Board<char>(3,3,'.'){}
bool InfinityBoard::has_three(char sym) const {
	for (int i = 0; i < 3; ++i)
	{
		if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) return true;
		if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym) return true;
	}
	if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) return true;
	if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) return true;

	return false; 
}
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
		board[oldest.first][oldest.second] = '.';
	}
	return true;
}
bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
	return has_three(player.get_symbol());
}
bool InfinityBoard::is_lose(const bgf::Player<char>& player) const {
	return false;
}
bool InfinityBoard::is_draw(const bgf::Player<char>& player) const {
	return false;
}
bool InfinityBoard::game_is_over(const bgf::Player<char>& player) const {
	return is_win(player) || is_lose(player) || is_draw(player);
}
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

InfinitySmartAI::InfinitySmartAI(const std::string& name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> InfinitySmartAI::choose_move() {
    const auto* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    char mySym = this->get_symbol();
    char oppSym = (mySym == 'X') ? 'O' : 'X';
    auto validMoves = board->get_valid_moves(mySym);

    if (validMoves.empty()) {
        return std::nullopt;
    }

    const auto* infBoard = dynamic_cast<const InfinityBoard*>(board);

    auto testWin = [&](const bgf::Move<char>& m, char sym) -> bool {
        if (!infBoard) return false;
        InfinityBoard copyBoard(*infBoard);
        bgf::Move<char> simMove(m.get_x(), m.get_y(), sym);
        if (!copyBoard.update_board(simMove)) return false;
        bgf::Player<char> dummy("tmp", sym, bgf::PlayerType::HUMAN);
        return copyBoard.is_win(dummy);
        };

    for (const auto& m : validMoves) {
        if (testWin(m, mySym)) return m;
    }
    for (const auto& m : validMoves) {
        if (testWin(m, oppSym)) return m;
    }
    for (const auto& m : validMoves) {
        if (m.get_x() == 1 && m.get_y() == 1) return m;
    }
    for (const auto& m : validMoves) {
        if ((m.get_x() == 0 || m.get_x() == 2) && (m.get_y() == 0 || m.get_y() == 2)) {
            return m;
        }
    }

    return validMoves.front();
}