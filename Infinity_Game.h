#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class InfinityBoard : public bgf::Board<char> {
private:
	std::deque<std::pair<int, int>> move_history;
	bool has_three(char sym) const;
public: 
	InfinityBoard();
	bool update_board(const bgf::Move<char>& move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_lose(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;
	bool game_is_over(const bgf::Player<char>& player) const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinitySmartAI : public bgf::Player<char> {
public:
	InfinitySmartAI(const std::string& name, char symbol);
	std::optional<bgf::Move<char>> choose_move() override;
};