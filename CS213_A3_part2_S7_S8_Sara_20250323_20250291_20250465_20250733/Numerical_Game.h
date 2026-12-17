#pragma once

#include "BoardGame_Framework.h"
#include<vector>
#include<array>
#include<memory>
#include<optional>
#include<string>

// Represents a 3x3 Numerical Tic-Tac-Toe board where players place digits 1-9 to sum to 15
class NumericalBoard :public bgf::Board<int> {
private:
	std::array<bool, 10> used_nums{};  
	bool is_line_15(int a, int b, int c) const; 
	bool valid_for_turn(int num)const; 

public:
	NumericalBoard();

	// Turn and usage inspection helpers
	bool is_number_used(int num) const;
	bool is_odd_turn() const;

	// Board state mutation, win/draw checks, and legal move generation
	bool update_board(const bgf::Move<int>& move) override;
	bool is_win(const bgf::Player<int>& player) const override;
	bool is_draw(const bgf::Player<int>& player) const override;
	std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

// Manages console interaction for Numerical Tic-Tac-Toe (odd vs. even players)
class NumericalConsoleUI :public bgf::ConsoleUI<int> {
protected:
	bgf::PlayerType prompt_player_type(const std::string& label);

private:
	// Displays remaining unused odd or even numbers for the active player
	void print_avaliable_numbers(const bgf::Player<int>& player) const;

public:
	NumericalConsoleUI();

	// Sets up odd (symbol 1) and even (symbol 2) players and reads human moves
	std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
	std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};