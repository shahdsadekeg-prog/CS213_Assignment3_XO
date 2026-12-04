#include "Numericalgame.h"
#include<iostream>
#include<limits>
namespace {
	class SmartNumericalAI :public bgf::Player<int> {
	public:
		SmartNumericalAI(std::string name, int symbol) :bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {}
		std::optional<bgf::Move<int>> choose_move() override {
			const bgf::Board<int>* base = get_board_ptr();
			const NumericalBoard* num_board = dynamic_cast<const NumericalBoard*>(base);
			if (!num_board) return std::nullopt;
			if (auto smart = num_board->choose_smart_move(symbol)) {
				return smart;
			}
		    std::vector<bgf::Move<int>> moves = num_board->get_valid_moves(symbol);
			if (moves.empty()) return std::nullopt;
			return moves.front();

		}
	};

}
NumericalBoard::NumericalBoard():bgf::Board<int>(3,3,0){}
bool NumericalBoard::is_number_used(int num) const {
	if (num < 1 || num>9)
		return true;
	return used_nums[num];
}
bool NumericalBoard::is_odd_turn() const {
	return(n_moves % 2 == 0);
}
bool NumericalBoard::is_line_15(int a, int b, int c) const {
	return a != 0 && b != 0 && c != 0&&(a + b + c == 15);
}
bool NumericalBoard::valid_for_turn(int num) const {
	if (num < 1 || num>9 || used_nums[num])
		return false;
	return is_odd_turn() ? (num % 2 == 1) : (num % 2 == 0);
}
int NumericalBoard::score_line(int a, int b, int c) const {
	if (a != 0&& b != 0&& c != 0) {
		return(a + b + c == 15) ? 100 : -10;
	}
	int filled = (a != 0, b != 0, c != 0);
	int sum = a + b + c;
	if (filled == 2 && sum < 15) {
		int needed = 15 - sum;
		if (needed >= 1 && needed <= 9 && !used_nums[needed]) {
			return 15;
		}
	}
	return 0;
}
int NumericalBoard::evaluate_board() const {
	int total = 0;
	for (int i = 0;i < 3;++i) {
		total += score_line(board[i][0], board[i][1], board[i][2]);
		total += score_line(board[0][i], board[1][i], board[2][i]);
	}
		total += score_line(board[0][0], board[1][1], board[2][2]);
		total += score_line(board[0][2], board[1][1], board[2][0]);
		return total;
	}
	std::optional<bgf::Move<int>> NumericalBoard::choose_smart_move(int symbol)const {
		std::vector<bgf::Move<int>>moves = get_valid_moves(symbol);
		if (moves.empty()) return std::nullopt;
		for (const auto& m : moves) {
			NumericalBoard copy = *this;
			if (copy.update_board(m) && copy.is_win(bgf::Player<int>("AI", symbol, bgf::PlayerType::AI))) {
				return m;
			}
		}
		int best_score = std::numeric_limits<int>::min();
		std::optional<bgf::Move<int>> best_move = std::nullopt;
		for (const auto& m : moves) {
			NumericalBoard copy = *this;
			if (!copy.update_board(m)) continue;
			int score = copy.evaluate_board();
			if (m.get_x() == 1 && m.get_y() == 1) {
				score += 5;
			}
			if (!best_move || score > best_score) {
				best_score = score;
				best_move = m;
			}
		}
		return best_move;
	}
	bool NumericalBoard::update_board(const bgf::Move<int>& move) {
		int x = move.get_x();
		int y = move.get_y();
		int num = move.get_symbol();
		if (!in_bounds(x, y) || board[x][y] != 0 || !valid_for_turn(num))
			return false;
		board[x][y] = num;
		used_nums[num] = true;
		++n_moves;
		return true;
	}
	bool NumericalBoard::is_win(const bgf::Player<int>&) const {
		for (int i = 0;i < 3;++i) {
			if (is_line_15(board[i][0], board[i][1], board[i][2])) return true;
			if (is_line_15(board[0][i], board[1][i], board[2][i])) return true;
		}
		return is_line_15(board[0][0], board[1][1], board[2][2]) || is_line_15(board[0][2], board[1][1], board[2][0]);
	}
	bool NumericalBoard::is_draw(const bgf::Player<int>&player) const {
		return n_moves == 9 && !is_win(player);
	}
	std::vector<bgf::Move<int>>NumericalBoard::get_valid_moves(int symbol) const {
		std::vector<bgf::Move<int>>moves;
		bool odd_turn = is_odd_turn();
		if (symbol == 1 && !odd_turn) return moves;
		if (symbol == 2 && odd_turn) return moves;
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
	NumericalConsoleUI::NumericalConsoleUI():bgf::ConsoleUI<int>(3){}
	void NumericalConsoleUI::print_avaliable_numbers(const bgf::Player<int>& player) const {
		const bgf::Board<int>* base_board = player.get_board_ptr();
		const NumericalBoard* num_board = dynamic_cast<const NumericalBoard*>(base_board);

		bool odd_size = (player.get_symbol() == 1);
		std::cout << "Available" << (odd_size ? "odd" : "even") << "numbers:";
		bool first = true;
		for (int num = (odd_size ? 1 : 2);num <= 9;num += 2) {
			if (num_board && num_board->is_number_used(num)) continue;
			if (!first) std::cout << ",";
			std::cout << num;
			first = false;
		}
		if (first) std::cout << "none";
		std::cout << "\n";
	}
	std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
		std::string n1 = prompt_player_name("player 1(Odd: 1,3,5,7,9)");
		bgf::PlayerType t1 = prompt_player_type("player 1");

		std::string n2 = prompt_player_name("player 2(Even: 2,4,6,8)");
		bgf::PlayerType t2 = prompt_player_type("player 2");
		auto make_P = [](const std::string& name, int sym, bgf::PlayerType type)->std::shared_ptr <bgf::Player<int>> {
			if (type == bgf::PlayerType::RANDOM)
				return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
			if (type == bgf::PlayerType::AI)
				return std::make_shared<SmartNumericalAI>(name, sym);
			return std::make_shared<bgf::Player<int>>(name, sym, type);
			};
		return { make_P(n1,1,t1),make_P(n2,2,t2) };
	}
	std::optional<bgf::Move<int>>NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
		print_avaliable_numbers(player);
		int x, y, num;
		std::cout << player.get_name() << "enter row (0-2),col(0-2),and number:";
		if (!(std::cin >> x >> y >> num)) {
			std::cin.clear();
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
			return std::nullopt;
		}
		return bgf::Move<int>(x, y, num);
	}
