#include "Memory_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <optional>

using namespace std;

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}


// Places a symbol on an empty in-bounds cell and increments the move counter
bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Reject moves outside the grid or on already occupied cells
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}


// Reverts an occupied in-bounds cell back to blank and decrements the move counter
bool MemoryBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}


bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s)
            || (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s)
        || (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}


// Returns true when all 9 cells are filled without a win for the given player
bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}


unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}


// Collects all currently available blank cells as candidate moves for the given symbol
vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}


// Builds a display grid where occupied cells are hidden behind '?' to test memory
std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display(rows, std::vector<char>(columns, BLANK));

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != BLANK) {
                display[i][j] = '?';
            }
        }
    }

    return display;
}


MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}



std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
   
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}


// Reads and validates a menu selection (1 for Human, 2 for Random Computer)
bgf::PlayerType MemoryConsoleUI::prompt_player_type(const std::string& label) {
    std::cout << "Choose " << label << " type:\n"
        << "1. Human\n"
        << "2. Random Computer\n> ";

    int choice = 1;
    // Clear invalid input state and discard bad tokens until a valid choice is entered
    while (!(std::cin >> choice) || choice < 1 || choice > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1 or 2: ";
    }

    return (choice == 2) ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
}


// Prompts a human player for (x, y) coordinates in [0, 2] and returns the move
std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    // Re-prompt until both coordinates are valid integers within range
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}