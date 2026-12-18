#include "Numerical_Game.h"
#include<iostream>
#include<limits>
#include <optional>


NumericalBoard::NumericalBoard() :bgf::Board<int>(3, 3, 0) {}

// Returns true if num is outside 1..9 or has already been placed on the board
bool NumericalBoard::is_number_used(int num) const {
    if (num < 1 || num>9) 
        return true;
    return used_nums[num];
}

bool NumericalBoard::is_odd_turn() const {
    return(n_moves % 2 == 0);
}

bool NumericalBoard::is_line_15(int a, int b, int c) const {
    return a != 0 && b != 0 && c != 0 && (a + b + c == 15);
}

// Checks whether a number is unused and matches the parity required on the current turn
bool NumericalBoard::valid_for_turn(int num) const {
    if (num < 1 || num>9 || used_nums[num])
        return false;
    return is_odd_turn() ? (num % 2 == 1) : (num % 2 == 0);
}

// Validates and applies a placement move, marking the chosen number as used
bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    // Ensure target cell is empty and in bounds, and the number is valid for this turn
    if (!in_bounds(x, y) || board[x][y] != 0 || !valid_for_turn(num))
        return false;

    board[x][y] = num;
    used_nums[num] = true;
    ++n_moves;
    return true;
}

// Checks if any row, column, or diagonal sums to the target number 15
bool NumericalBoard::is_win(const bgf::Player<int>&) const {
    for (int i = 0;i < 3;++i) {
        if (is_line_15(board[i][0], board[i][1], board[i][2])) return true;
        if (is_line_15(board[0][i], board[1][i], board[2][i])) return true;
    }
    return is_line_15(board[0][0], board[1][1], board[2][2]) || is_line_15(board[0][2], board[1][1], board[2][0]);
}

// Returns true when all 9 cells are filled and the player has not won
bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>>NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>>moves;
    bool odd_turn = is_odd_turn();

    if (symbol == 1 && !odd_turn) return moves;
    if (symbol == 2 && odd_turn) return moves;

    // Pair every empty cell with every number valid for the current turn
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

NumericalConsoleUI::NumericalConsoleUI() :bgf::ConsoleUI<int>(3) {}

// Prints the remaining unused odd or even numbers available to the player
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

// Prompts the user to pick Human (1) or Random Computer (2) with input validation
bgf::PlayerType NumericalConsoleUI::prompt_player_type(const std::string& label) {
    std::cout << "Choose " << label << " type:\n"
        << "1. Human\n"
        << "2. Random Computer\n> ";

    int choice = 1;
    while (!(std::cin >> choice) || choice < 1 || choice > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1 or 2: ";
    }

    return (choice == 2) ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
}

// Sets up Player 1 (odd numbers, symbol 1) and Player 2 (even numbers, symbol 2)
std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    std::string n1 = prompt_player_name("player 1(Odd: 1,3,5,7,9)");
    bgf::PlayerType t1 = prompt_player_type("player 1");

    std::string n2 = prompt_player_name("player 2(Even: 2,4,6,8)");
    bgf::PlayerType t2 = prompt_player_type("player 2");


    auto make_P = [](const std::string& name, int sym, bgf::PlayerType type)->std::shared_ptr <bgf::Player<int>> {
        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
        return std::make_shared<bgf::Player<int>>(name, sym, type);
        };
    return { make_P(n1,1,t1),make_P(n2,2,t2) };
}

// Displays available numbers and reads row, column, and number from standard input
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