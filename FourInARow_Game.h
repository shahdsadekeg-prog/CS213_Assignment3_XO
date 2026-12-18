#pragma once
#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>

class FourInARowBoard : public bgf::Board<char> {
	private:
		static constexpr char BLANK = ' ';	
		bool has_four_in_a_row(char symbol) const;
public:
	FourInARowBoard(); 
	bool update_board(const bgf::Move<char>& move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;
	bool is_lose(const bgf::Player<char>& player) const override;
	std::unique_ptr<bgf::Board<char>> clone() const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
private:
	bgf::PlayerType prompt_player_type(const std::string& label);

public:
	FourInARowConsoleUI();
	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
class FourInARowAIPlayer : public bgf::Player<char> {
private:
	int minimax(FourInARowBoard& board, int depth, int alpha, int beta, bool is_max);
public:
	FourInARowAIPlayer(std::string name, char symbol)
		: bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}
	std::optional<bgf::Move<char>> choose_move() override;
};