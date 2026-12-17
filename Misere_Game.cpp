#include "Misere_Game.h"
#include <algorithm>
#include<iostream>
#include<limits>
#include<utility>

// Misère Tic-Tac-Toe: normal 3x3 rules, but the player who makes three in a
// row LOSES. Symbols here are lowercase 'x' and 'o'; empty cells are '.'.

MisereBoard::MisereBoard() :bgf::Board<char>(3, 3, '.') {}

// True if `sym` occupies a full row, column or diagonal.
bool MisereBoard::has_three(char sym) const {
	for (int i = 0; i < 3; ++i)
	{
		if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) return true; // row i
		if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym) return true; // column i
	}
	// both diagonals
	return (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) || (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym);
}
// Place a symbol on an empty in-bounds cell.
bool MisereBoard::update_board(const bgf::Move<char>& move) {
	int x = move.get_x(), y = move.get_y();
	if (!in_bounds(x, y) || board[x][y] != '.') return false;
	board[x][y] = move.get_symbol();
	++n_moves;
	return true;
}
// Remove a symbol (used by the AI to backtrack during search).
bool MisereBoard::undo_move(const bgf::Move<char>& move) {
	int x = move.get_x(), y = move.get_y();
	if (!in_bounds(x, y) || board[x][y] == '.') return false;
	board[x][y] = '.';
	--n_moves;
	return true;
}
// Misère rule: completing three in a row means you lose.
bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
	return has_three(player.get_symbol());
}
// You win when the opponent has three in a row and you don't.
bool MisereBoard::is_win(const bgf::Player<char>& player) const {
	char me = player.get_symbol(), opp = (me == 'x') ? 'o' : 'x';
	return !has_three(me) && has_three(opp);
}
// Draw: board full and nobody has made three.
bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
	return n_moves >= 9 && !is_win(player) && !is_lose(player);
}
std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
	return std::make_unique< MisereBoard>(*this);
}
// Every empty cell is a legal move.
std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
	std::vector<bgf::Move<char>> moves;
	for (int r = 0;r < 3;++r)
		for (int c = 0;c < 3;++c)
			if (board[r][c] == '.') moves.emplace_back(r, c, symbol);
	return moves;
}

// ==================== Console UI ====================

// Create the two players; symbols are 'x' and 'o'.
std::array<std::shared_ptr<bgf::Player<char>>, 2>MisereConsoleUI::setup_players() {
	std::array<std::shared_ptr<bgf::Player<char>>, 2>players;
	char syms[2] = { 'x','o' };
	for (int i = 0;i < 2;++i) {
		std::string label = "player" + std::to_string(i + 1) + "(" + syms[i] + ")";
		std::string name = prompt_player_name(label);
		bgf::PlayerType type = prompt_player_type(label);
		if (type == bgf::PlayerType::RANDOM)
			players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, syms[i]);
		else if (type == bgf::PlayerType::AI)
			players[i] = std::make_shared<MisereMinimaxPlayer>(name, syms[i]);
		else
			players[i] = std::make_shared<bgf::Player<char>>(name, syms[i], bgf::PlayerType::HUMAN);
	}
	return players;
}
// Read "row col". On bad input, clear the stream and return nullopt
// so the caller can ask again.
std::optional<bgf::Move<char>>MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
	int r, c;
	std::cout << player.get_name() << "(" << player.get_symbol() << ")row col (0-2):";
	if (!(std::cin >> r >> c)) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		return std::nullopt;
	}
	return bgf::Move<char>(r, c, player.get_symbol());
}

// ==================== AI ====================

// Full-depth minimax (no pruning needed: a 3x3 tree is tiny).
// `depth` counts plies so far: wins found sooner score higher and losses
// found later score higher (-100 + depth), i.e. the AI delays losing.
int MisereMinimaxPlayer::minimax(MisereBoard& board, bool is_max, int depth) {
	char opp = (symbol == 'x') ? 'o' : 'x';
	// Temporary player objects to use the board's is_lose API.
	bgf::Player<char>p_me("me", symbol, bgf::PlayerType::AI);
	bgf::Player<char>p_opp("opp", opp, bgf::PlayerType::AI);
	if (board.is_lose(p_me)) return -100 + depth;   // I made three: bad
	if (board.is_lose(p_opp)) return 100 - depth;   // opponent made three: good
	if (board.is_draw(p_me)) return 0;

	int best = is_max ? -1000 : 1000;
	for (const auto& mv : board.get_valid_moves(is_max ? symbol : opp)) {
		board.update_board(mv);
		int val = minimax(board, !is_max, depth + 1);
		board.undo_move(mv);
		best = is_max ? std::max(best, val) : std::min(best, val);
	}
	return best;
}
// Try each legal move and keep the one with the best minimax score.
std::optional<bgf::Move<char>> MisereMinimaxPlayer::choose_move() {
	auto copy = get_board_ptr()->clone(); // search on a copy, not the live board
	auto* sim = dynamic_cast<MisereBoard*>(copy.get());
	if (!sim) return std::nullopt;

	auto moves = sim->get_valid_moves(symbol);
	if (moves.empty()) return std::nullopt;

	int best_score = -1000;
	bgf::Move<char> best_move = moves[0];
	for (const auto& mv : moves) {
		sim->update_board(mv);
		int score = minimax(*sim, false, 0); // opponent moves next
		sim->undo_move(mv);
		if (score > best_score) {
			best_score = score;
			best_move = mv;
		}
	}
	return best_move;
}
