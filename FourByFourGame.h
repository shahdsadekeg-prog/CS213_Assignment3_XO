#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourByFourBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = '.';

    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_win_symbol(char symbol) const;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFourSmartAI : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 5;

    char opponent_symbol() const;
    int evaluate_board(const FourByFourBoard& b) const;
    int minimax(FourByFourBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FourByFourSmartAI(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};