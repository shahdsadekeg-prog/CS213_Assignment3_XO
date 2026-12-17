#include "FourInARow_Game.h"
#include <iostream>
#include <limits>
#include <algorithm>
#include <cmath>

// Connect Four: 6 rows x 7 columns. Players drop a piece into a column and it
// falls to the lowest empty row. First to connect 4 wins.

FourInARowBoard::FourInARowBoard() : bgf::Board<char>(6, 7, BLANK) {}

// Check all four directions for 4 consecutive cells of `symbol`.
bool FourInARowBoard::has_four_in_a_row(char symbol)const {
	// Horizontal: start columns 0..3 so c+3 stays in bounds
	for (int r = 0; r < 6; ++r) {
		for (int c = 0; c <= 3; ++c) {
			if (board[r][c] == symbol &&
				board[r][c + 1] == symbol &&
				board[r][c + 2] == symbol &&
				board[r][c + 3] == symbol) {
				return true;
			}
		}
	}
	// Vertical: start rows 0..2 so r+3 stays in bounds
	for (int c = 0; c < 7; ++c) {
		for (int r = 0; r <= 2; ++r) {
			if (board[r][c] == symbol &&
				board[r + 1][c] == symbol &&
				board[r + 2][c] == symbol &&
				board[r + 3][c] == symbol) {
				return true;
			}
		}
	}
	// Diagonal going down-right
	for (int r = 0; r <= 2; ++r) {
		for (int c = 0; c <= 3; ++c) {
			if (board[r][c] == symbol &&
				board[r + 1][c + 1] == symbol &&
				board[r + 2][c + 2] == symbol &&
				board[r + 3][c + 3] == symbol) {
				return true;
			}
		}
	}
	// Diagonal going up-right (start rows 3..5 so r-3 >= 0)
	for (int r = 3; r < 6; ++r) {
		for (int c = 0; c <= 3; ++c) {
			if (board[r][c] == symbol &&
				board[r - 1][c + 1] == symbol &&
				board[r - 2][c + 2] == symbol &&
				board[r - 3][c + 3] == symbol) {
				return true;
			}
		}
	}
	return false;
}

// Drop a piece: only the column (move.get_y()) matters, the row is ignored.
// The piece lands in the lowest empty cell (scan from bottom row upward).
bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
	int col = move.get_y();
	char sym = move.get_symbol();

	if (col < 0 || col >= 7) {
		return false;
	}
	for (int r = 5; r >= 0; --r) {
		if (board[r][col] == BLANK) {
			board[r][col] = sym;
			++n_moves;
			return true;
		}
	}
	return false; // column is full
}
bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
	return has_four_in_a_row(player.get_symbol());
}
// A loss means the opponent has four in a row.
bool FourInARowBoard::is_lose(const bgf::Player<char>& player) const {
	char opponent_symbol = (player.get_symbol() == 'X') ? 'O' : 'X';
	return has_four_in_a_row(opponent_symbol);
}
// Draw: board full (6*7 = 42 pieces) and nobody connected four.
bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
	if (n_moves == 42) {
		return !has_four_in_a_row('X') && !has_four_in_a_row('O');
	}
	return false;
}
std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
	return std::make_unique<FourInARowBoard>(*this);
}
// A column is playable if its top cell (row 0) is still empty.
// The row in the Move is a placeholder (0); update_board decides the real row.
std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
	std::vector<bgf::Move<char>> moves;
	for (int c = 0; c < 7; ++c) {
		if (board[0][c] == BLANK) {
			moves.emplace_back(0, c, symbol);
		}
	}
	return moves;
}

// ==================== Console UI ====================

FourInARowConsoleUI::FourInARowConsoleUI() : bgf::ConsoleUI<char>(3) {}

// Menu for choosing the player type, with input validation.
bgf::PlayerType FourInARowConsoleUI::prompt_player_type(const std::string& label) {
	std::cout << "Choose " << label << " type:\n"
		<< "1. Human\n"
		<< "2. Random Computer\n"
		<< "3. Smart AI\n> ";
	int choice = 1;
	while (!(std::cin >> choice) || choice < 1 || choice > 3) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "Invalid choice. Enter 1, 2, or 3: ";
	}
	if (choice == 2) return bgf::PlayerType::RANDOM;
	if (choice == 3) return bgf::PlayerType::AI;
	return bgf::PlayerType::HUMAN;
}
// Build both players according to the user's choices.
std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
	auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
		std::string name = prompt_player_name(label);
		bgf::PlayerType type = prompt_player_type(label);

		if (type == bgf::PlayerType::RANDOM) {
			return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
		}
		if (type == bgf::PlayerType::AI) {
			return std::make_shared<FourInARowAIPlayer>(name, symbol);
		}
		return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
		};
	return{
		create_player("Player X", 'X'),
		create_player("Player O", 'O')
	};

}

// Ask for a column (0-6); the row in the Move is unused (0).
std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
	int col;
	std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter column (0-6): ";
	while (!(std::cin >> col) || col < 0 || col >= 7) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "Invalid column. Enter a number between 0 and 6: ";
	}
	return bgf::Move<char>(0, col, player.get_symbol());
}

// ==================== AI ====================

// Minimax with alpha-beta pruning. This board has no undo_move, so each
// branch works on its own cloned copy.
// Scores: win = 1000 + depth (earlier wins have more depth left, so they score higher),
//         loss = -1000 - depth, draw / depth limit = 0.
int FourInARowAIPlayer::minimax(FourInARowBoard& board, int depth, int alpha, int beta, bool is_max) {
	char opp = (symbol == 'X') ? 'O' : 'X';
	// Temporary player objects so we can use the board's is_win(Player) API.
	bgf::Player<char> p_me("me", symbol, bgf::PlayerType::AI);
	bgf::Player<char> p_opp("opp", opp, bgf::PlayerType::AI);

	if (board.is_win(p_me)) return 1000 + depth;
	if (board.is_win(p_opp)) return -1000 - depth;
	if (board.is_draw(p_me) || depth == 0) return 0;

	if (is_max) {
		// AI's turn: maximize
		int best = -10000;
		for (const auto& mv : board.get_valid_moves(symbol)) {
			auto next_copy = board.clone();
			auto* next_board = dynamic_cast<FourInARowBoard*>(next_copy.get());
			next_board->update_board(mv);
			int val = minimax(*next_board, depth - 1, alpha, beta, false);
			best = std::max(best, val);
			alpha = std::max(alpha, best);
			if (beta <= alpha) break; // prune
		}
		return best;
	}
	else {
		// Opponent's turn: minimize
		int best = 10000;
		for (const auto& mv : board.get_valid_moves(opp)) {
			auto next_copy = board.clone();
			auto* next_board = dynamic_cast<FourInARowBoard*>(next_copy.get());
			next_board->update_board(mv);
			int val = minimax(*next_board, depth - 1, alpha, beta, true);
			best = std::min(best, val);
			beta = std::min(beta, best);
			if (beta <= alpha) break; // prune
		}
		return best;
	}
}

// Pick the column with the best minimax score (search depth 4).
std::optional<bgf::Move<char>> FourInARowAIPlayer::choose_move() {
	auto copy = get_board_ptr()->clone();
	auto* sim = dynamic_cast<FourInARowBoard*>(copy.get());
	if (!sim) return std::nullopt;

	auto moves = sim->get_valid_moves(symbol);
	if (moves.empty()) return std::nullopt;

	int best_score = -10000;
	bgf::Move<char> best_move = moves[0];
	for (const auto& mv : moves) {
		auto next_copy = sim->clone();
		auto* next_board = dynamic_cast<FourInARowBoard*>(next_copy.get());
		next_board->update_board(mv);
		int score = minimax(*next_board, 4, -10000, 10000, false);
		// Tie-breaker: prefer columns closer to the center (column 3),
		// since central pieces take part in more possible lines.
		score -= std::abs(mv.get_y() - 3);
		if (score > best_score) {
			best_score = score;
			best_move = mv;
		}
	}
	return best_move;
}
