#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include<optional>
#include<string>
#include<vector>
#include<utility>

class DiamondBoard : public bgf::Board<char> {
private:
	struct LineSegment { 
		int dir;
		std::vector<std::pair<int,int>> cells;
	};
	bool is_diamond(int x, int y) const;
	std::vector<LineSegment> get_lines(char sym, int len) const;
public:
	DiamondBoard();
	bool has_win_lines(char sym) const;
	int count_lines(char sym, int len) const;

	bool update_board(const bgf::Move<char>& move) override;
	bool undo_move(const bgf::Move<char>& move)override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;
	std::unique_ptr<bgf::Board<char>> clone() const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
	DiamondConsoleUI() : bgf::ConsoleUI<char>(3) {}
	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players()override;
	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
class DiamondSmartPlayer : public bgf::Player<char> {
private:
	int max_depth;
	int evalute(const DiamondBoard& board) const;
	int minimax(DiamondBoard& board, int depth, bool is_max, int alpha, int beta);

public:
	DiamondSmartPlayer(std::string name, char symbol, int depth = 4):bgf::Player<char>(std::move(name),symbol,bgf::PlayerType::AI), max_depth(depth){}
	std::optional<bgf::Move<char>> choose_move() override;
};

