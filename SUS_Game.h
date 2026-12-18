#pragma once

#include "BoardGame_Framework.h"
#include<vector>
#include<array>
#include<memory>
#include<optional>
#include<string>

class SUSBoard :public bgf::Board<char> {
private:
	static constexpr char BLANK = ' ';
	int score_U = 0;
	int score_S = 0;
	int count_sus()const;
public:
	SUSBoard(); 
	bool update_board(const bgf::Move<char>& move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;
	bool is_lose(const bgf::Player<char>& player) const override;
	std::unique_ptr<bgf::Board<char>> clone() const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class SUSConsoleUI :public bgf::ConsoleUI<char> {
private:
	bgf::PlayerType prompt_player_type(const std::string& label);
public:
	SUSConsoleUI();
	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
class SUSAIPlayer : public bgf::Player<char> {
private:
	int minimax(SUSBoard& board, bool is_max, int depth);
public:
	SUSAIPlayer(std::string name, char symbol)
		: bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}
	std::optional<bgf::Move<char>> choose_move() override;
};


