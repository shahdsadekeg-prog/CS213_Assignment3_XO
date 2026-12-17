#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Represents the 3x3 Memory Tic-Tac-Toe board where placed symbols are masked during display
class MemoryBoard : public bgf::Board<char> {
private: 
    static constexpr char BLANK = ' '; 

public:
    MemoryBoard();

    // Core game state and win/draw evaluation overrides
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // Helper overrides for cloning, move generation, and masked board rendering
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
};

