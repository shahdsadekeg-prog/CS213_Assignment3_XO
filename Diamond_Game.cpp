#include "Diamond_Game.h"
#include <algorithm>
#include<iostream>
#include<limits>
#include<utility>
#include<cstdlib>
 
DiamondBoard::DiamondBoard() :bgf::Board<char>(5, 5, ' ') {
	for (int r = 0;r < 5;++r)
		for (int c = 0;c < 5;++c)
			if (is_diamond(r, c)) board[r][c] = '.';
}
bool DiamondBoard::is_diamond(int x, int y) const {
	return this->in_bounds(x, y) && (std::abs(x - 2) + std::abs(y - 2) <= 2);
}
std::vector<DiamondBoard::LineSegment> DiamondBoard::get_lines(char sym, int len) const {
	std::vector<LineSegment> lines;
	const int dr[4] = { 0,1,1,1 }, dc[4] = { 1,0,1,-1 };

	for (int r = 0;r < 5;++r) {
		for (int c = 0;c < 5;++c) {
			for (int d = 0;d < 4;++d) {
				std::vector<std::pair<int, int>> seg;
				for (int k = 0;k < len;++k) {
					int nr = r + dr[d] * k, nc = c + dc[d] * k;
					if (!is_diamond(nr, nc) || board[nr][nc] != sym) break;
					seg.emplace_back(nr, nc);
				}
				if (static_cast<int>(seg.size()) == len)
					lines.push_back({ d,seg });
			}
		}
	}
	return lines;
}
bool DiamondBoard::has_win_lines(char sym) const {
	auto l3 = get_lines(sym, 3), l4 = get_lines(sym, 4);
	for (const auto& a : l3) {
		for (const auto& b : l4) {
			if (a.dir == b.dir) continue;
			int shared = 0;
			for (const auto& p1 : a.cells)
				for (const auto& p2 : b.cells)
					if (p1 == p2) ++shared;
			if (shared <= 1) return true;
		}
	}
	return false;
}
int DiamondBoard::count_lines(char sym, int len) const {
	return static_cast<int>(get_lines(sym, len).size());
}
bool DiamondBoard::update_board(const bgf::Move<char>& move) {
	int x = move.get_x(), y = move.get_y();
	if (!is_diamond(x, y) || board[x][y] != '.') return false;
	board[x][y] = move.get_symbol();
	++n_moves;
	return true;
}
bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
	int x = move.get_x(), y = move.get_y();
	if (!is_diamond(x, y) || board[x][y] != '.') return false;
	board[x][y] = '.';
	--n_moves;
	return true;
}
bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
	return has_win_lines(player.get_symbol());
}
bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
	char opp = (player.get_symbol() == 'x') ? 'o' : 'x';
	return n_moves >= 13 && !is_win(player) && !has_win_lines(opp);
}
std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
	return std::make_unique< DiamondBoard>(*this);
}
std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
	std::vector<bgf::Move<char>> moves;
	for (int r = 0;r < 5;++r)
		for (int c = 0;c < 5;++c)
			if (is_diamond(r, c) && board[r][c] == '.')
				moves.emplace_back(r, c, symbol);
	return moves;
}
std::array<std::shared_ptr<bgf::Player<char>>, 2>DiamondConsoleUI::setup_players() {
	std::array<std::shared_ptr<bgf::Player<char>>, 2>players;
	char syms[2] = { 'x','o' };
	for (int i = 0;i < 2;++i) {
		std::string label = "player" + std::to_string(i + 1) + "(" + syms[i] + ")";
		std::string name = prompt_player_name(label);
		bgf::PlayerType type = prompt_player_type(label);
		if (type == bgf::PlayerType::RANDOM)
			players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, syms[i]);
		else if (type == bgf::PlayerType::AI)
			players[i] = std::make_shared<DiamondSmartPlayer>(name, syms[i]);
		else
			players[i] = std::make_shared<bgf::Player<char>>(name, syms[i], bgf::PlayerType::HUMAN);
	}
	return players;
}
std::optional<bgf::Move<char>>DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
	int r, c;
	std::cout << player.get_name() << "(" << player.get_symbol() << ")row col (0-2):";
	if (!(std::cin >> r >> c)) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		return std::nullopt;
	}
	return bgf::Move<char>(r, c, player.get_symbol());
}
int DiamondSmartPlayer::evalute(const DiamondBoard& board) const {
	char opp = (symbol == 'x') ? 'o' : 'x';
	int score = (board.count_lines(symbol, 3) * 25 + board.count_lines(symbol, 4) * 80) - (board.count_lines(opp, 3) * 25 + board.count_lines(opp, 4) * 80);
	if (board.get_cell(2, 2) == symbol) score += 15;
	else if (board.get_cell(2, 2) == opp) score -= 15;
	return score;
}
int DiamondSmartPlayer::minimax(DiamondBoard& board,int depth,bool is_max ,int alpha,int beta) {
	char opp = (symbol == 'x') ? 'o' : 'x';
	if (board.has_win_lines(symbol)) return 10000 - depth;
	if (board.has_win_lines(opp)) return -10000 + depth;
	bgf::Player<char> p_me("me", symbol, bgf::PlayerType::AI);
	if (board.is_draw(p_me) || depth >= max_depth) return evalute(board);

	int best = is_max ? -100000 : 100000;
	for (const auto& mv : board.get_valid_moves(is_max ? symbol : opp)) {
		board.update_board(mv);
		int val = minimax(board, !is_max, depth + 1,alpha,beta);
		board.undo_move(mv);
		if (is_max) {
			best = std::max(best, val);
			alpha = std::max(alpha, best);
		}
		else {
			best = std::min(best, val);
			beta = std::min(beta, best);
		}
		if (beta <= alpha) break;
	}
	return best;
}
std::optional<bgf::Move<char>> DiamondSmartPlayer::choose_move() {
	auto copy = get_board_ptr()->clone();
	auto* sim = dynamic_cast<DiamondBoard*>(copy.get());
	if (!sim) return std::nullopt;

	auto moves = sim->get_valid_moves(symbol);
	if (moves.empty()) return std::nullopt;

	int best_score = -100000;
	bgf::Move<char> best_move = moves[0];
	for (const auto& mv : moves) {
		sim->update_board(mv);
		int score = minimax(*sim, 0,false,-100000,100000);
		sim->undo_move(mv);
		if (score > best_score) {
			best_score = score;
			best_move = mv;
		}
	}
	return best_move;
}