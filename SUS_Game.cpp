#include "SUS_Game.h"
#include <iostream>
#include <limits>
#include <algorithm>

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, BLANK) {}
int SUSBoard::count_sus() const {
	int count = 0;
	for (int i = 0; i < 3; ++i) {
		if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S') {
			count++;
		}
		if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S') {
			count++; 
		}
	}
	    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') {
		    count++;
    	}
		if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') {
			count++;
		}
		return count;
	    }
	bool SUSBoard::update_board(const bgf::Move<char>&move) {
		int x = move.get_x();
		int y = move.get_y();
		char sym = move.get_symbol();
		if (!in_bounds(x, y) || board[x][y] != BLANK) {
			return false;
		}
		int before = count_sus();

		board[x][y] = sym;
		++n_moves;

		int after = count_sus();
		int new_points = after - before;

		if (sym == 'S') {
			score_S += new_points;
		}
		else if (sym == 'U') {
			score_U += new_points;
		}

		return true;
	}
	bool SUSBoard::is_win(const bgf::Player<char>& player) const {

		if (n_moves < 9) return false;
		if (player.get_symbol() == 'S') {

			return score_S > score_U;
		}
		else {
			return score_U > score_S;
		}
	}
	bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
		if (n_moves < 9) return false;
		if (player.get_symbol() == 'S') {
			return score_S < score_U;
		}
		else {
			return score_U < score_S;
		}
	}
	bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
		return (n_moves == 9 && score_S == score_U);
	}

	std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
		return std::make_unique<SUSBoard>(*this);
	}
	std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
		std::vector<bgf::Move<char>> moves;
		for (int i = 0; i < 3; ++i) {
			for (int j = 0; j < 3; ++j) {
				if (board[i][j] == BLANK) {
					moves.emplace_back(i, j, symbol);
				}
			}
		}
		return moves;
	}
		
	SUSConsoleUI::SUSConsoleUI(): bgf::ConsoleUI<char>(3) {}

	bgf::PlayerType SUSConsoleUI::prompt_player_type(const std::string& label) {
		std::cout << "Choose " << label << " type:\n"
			<< "1. Human\n"
			<< "2. Random Computer\n"
			<< "3. AI Player\n> ";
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
	std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
		auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
			std::string name = prompt_player_name(label);
			bgf::PlayerType type = prompt_player_type(label);

			if (type == bgf::PlayerType::RANDOM) {
				return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
			}
			if (type == bgf::PlayerType::AI) {
				return std::make_shared<SUSAIPlayer>(name, symbol);
			}
			return std::make_shared<bgf::Player<char>>(name,symbol,bgf::PlayerType::HUMAN);
			};
		return {
			create_player("Player S", 'S'),
			create_player("Player U", 'U')
		};
	}


	std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
		int x, y;
		std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ") , enter x and y (0 to 2): ";
		while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
			std::cin.clear();
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
			std::cout << "Invalid move. Please enter coordinates within the board.\n";
		}
		return bgf::Move<char>(x, y, player.get_symbol());
	}

	int SUSAIPlayer::minimax(SUSBoard& board, bool is_max, int depth) {
		char oop = (symbol == 'S') ? 'U' : 'S';
		bgf::Player<char> p_me("me", symbol, bgf::PlayerType::AI);
		bgf::Player<char> p_opp("opp", oop, bgf::PlayerType::AI);
		if (board.is_win(p_me)) return 100 - depth;
		if (board.is_win(p_opp)) return -100 + depth;
		if (board.is_draw(p_me)) return 0;
		int best = is_max ? -1000 : 1000;
		for (const auto& mv : board.get_valid_moves(is_max ? symbol : oop)) {
			auto next_copy = board.clone();
			auto* next_board = dynamic_cast<SUSBoard*>(next_copy.get());
			next_board->update_board(mv);
			int val = minimax(*next_board, !is_max, depth + 1);
			best = is_max ? std::max(best, val) : std::min(best, val);
		}
		return best;
	}

	std::optional<bgf::Move<char>> SUSAIPlayer::choose_move() {
		auto copy = get_board_ptr()->clone();
		auto* sim = dynamic_cast<SUSBoard*>(copy.get());
		if (!sim) return std::nullopt;

		auto moves = sim->get_valid_moves(symbol);
		if (moves.empty()) return std::nullopt;

		int best_score = -1000;
		bgf::Move<char> best_move = moves[0];
		for (const auto& mv : moves) {
			auto next_copy = sim->clone();
			auto* next_board = dynamic_cast<SUSBoard*>(next_copy.get());
			next_board->update_board(mv);
			int score = minimax(*next_board, false, 0);
			if (score > best_score) {
				best_score = score;
				best_move = mv;
			}
		}
		return best_move;
	}
	