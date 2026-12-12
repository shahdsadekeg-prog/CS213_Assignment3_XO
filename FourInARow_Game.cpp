#include "FourInARow_Game.h"
#include <iostream>
#include <limits>
FourInARowBoard::FourInARowBoard() : bgf::Board<char>(6, 7, BLANK) {}
bool FourInARowBoard::has_four_in_a_row(char symbol)const {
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
	return false;
}
bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
	return has_four_in_a_row(player.get_symbol());
}
bool FourInARowBoard::is_lose(const bgf::Player<char>& player) const {
	char opponent_symbol = (player.get_symbol() == 'X') ? 'O' : 'X';
	return has_four_in_a_row(opponent_symbol);
} 
bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
	if (n_moves == 42) {
		return !has_four_in_a_row('X') && !has_four_in_a_row('O');
	}
	return false;
}
std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
	return std::make_unique<FourInARowBoard>(*this);
}
std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
	std::vector<bgf::Move<char>> moves;
	for (int c = 0; c < 7; ++c) {
		if (board[0][c] == BLANK) {
			moves.emplace_back(0, c, symbol);
		}
	}
	return moves;
}
FourInARowConsoleUI::FourInARowConsoleUI() : bgf::ConsoleUI<char>(3) {}
bgf::PlayerType FourInARowConsoleUI::prompt_player_type(const std::string& label) {
	std::cout << "Choose " << label << " type:\n"
		<< "1. Human\n"
		<< "2. Random Computer ";
	int choice = 1;
	while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {		
			std::cin.clear();
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
			std::cout << "Invalid choice. Enter 1 or 2: ";
		}
	return (choice == 2) ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
}
std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
	auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
		std::string name = prompt_player_name(label);
		bgf::PlayerType type = prompt_player_type(label);

		if (type == bgf::PlayerType::RANDOM) {
			return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
		}
		return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
		};
	return {
		create_player("player 1", 'X'),
		create_player("player 2",'O')
	};
}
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