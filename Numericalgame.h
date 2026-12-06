#pragma once

#include "BoardGame_Framework.h"
#include<vector>
#include<array>
#include<memory>
#include<optional>
#include<string>

class NumericalBoard :public bgf::Board<int> {
private:
	std::array<bool, 10> used_nums{};
	bool is_line_15(int a, int b, int c) const;
	bool valid_for_turn(int num)const;
public:
	NumericalBoard();
	bool is_number_used(int num) const;
	bool is_odd_turn() const;
	bool update_board(const bgf::Move<int>& move) override;
	bool is_win(const bgf::Player<int>& player) const override;
	bool is_draw(const bgf::Player<int>& player) const override;
	std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};
class NumericalConsoleUI :public bgf::ConsoleUI<int> {
protected:
	bgf::PlayerType prompt_player_type(const std::string& label);
private:
	void print_avaliable_numbers(const bgf::Player<int>& player) const;
public:
	NumericalConsoleUI();
	std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
	std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};