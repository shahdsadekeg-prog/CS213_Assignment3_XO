#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>

std::unordered_set<std::string> WordBoard::dictionary;

// ==================== WordBoard ====================

void WordBoard::load_dictionary(const std::string& filename) {
    if (!dictionary.empty()) return; 
     
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Warning: Could not open " << filename << "\n";
        return;
    }

    std::string word;
    while (file >> word) {
        if (word.size() == 3) {
            for (char& c : word) {
                c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            }
            dictionary.insert(word);
        }
    }
}

bool WordBoard::is_valid_word(const std::string& word) const {
    return dictionary.find(word) != dictionary.end();
}

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary("dic.txt");
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK || !std::isalpha(static_cast<unsigned char>(letter))) {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>&) const {
    auto check_line = [this](char a, char b, char c) -> bool {
        if (a == BLANK || b == BLANK || c == BLANK) return false;
        std::string word = { a, b, c };
        return is_valid_word(word);
        };

    for (int i = 0; i < 3; ++i) {
        if (check_line(board[i][0], board[i][1], board[i][2])) return true;
        if (check_line(board[0][i], board[1][i], board[2][i])) return true;
    }

    return check_line(board[0][0], board[1][1], board[2][2]) ||
        check_line(board[0][2], board[1][1], board[2][0]);
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 26);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    moves.emplace_back(i, j, ch);
                }
            }
        }
    }
    return moves;
}

int WordBoard::count_two_letter_threats() const {
    int threats = 0;

    auto line_has_threat = [this](char a, char b, char c) -> bool {
        int blanks = (a == BLANK) + (b == BLANK) + (c == BLANK);
        if (blanks != 1) return false; 

        for (char ch = 'A'; ch <= 'Z'; ++ch) {
            char x = (a == BLANK) ? ch : a;
            char y = (b == BLANK) ? ch : b;
            char z = (c == BLANK) ? ch : c;
            if (is_valid_word({ x, y, z })) return true;
        }
        return false;
        };

    for (int i = 0; i < 3; ++i) {
        if (line_has_threat(board[i][0], board[i][1], board[i][2])) ++threats;
        if (line_has_threat(board[0][i], board[1][i], board[2][i])) ++threats;
    }
    if (line_has_threat(board[0][0], board[1][1], board[2][2])) ++threats;
    if (line_has_threat(board[0][2], board[1][1], board[2][0])) ++threats;

    return threats;
}
// ==================== WordSmartAI ====================

WordSmartAI::WordSmartAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> WordSmartAI::choose_move() {
    const bgf::Board<char>* base_ptr = this->get_board_ptr();
    const auto* original_board = dynamic_cast<const WordBoard*>(base_ptr);
    if (!original_board) return std::nullopt;

    WordBoard sim_board = *original_board;
    auto all_moves = sim_board.get_valid_moves(this->symbol);
    if (all_moves.empty()) return std::nullopt;

    for (const auto& move : all_moves) {
        sim_board.update_board(move);
        bool win_now = sim_board.is_win(*this);
        sim_board.undo_move(move);

        if (win_now) {
            return move; 
        }
    }

    std::vector<bgf::Move<char>> safe_moves;
    int min_threats = std::numeric_limits<int>::max();

    for (const auto& move : all_moves) {
        sim_board.update_board(move);
        int threats = sim_board.count_two_letter_threats();
        sim_board.undo_move(move);

        if (threats < min_threats) {
            min_threats = threats;
            safe_moves.clear();
            safe_moves.push_back(move);
        }
        else if (threats == min_threats) {
            safe_moves.push_back(move);
        }
    }

    std::vector<bgf::Move<char>> center_moves;
    for (const auto& m : safe_moves) {
        if (m.get_x() == 1 && m.get_y() == 1) {
            center_moves.push_back(m);
        }
    }

    const auto& candidates = center_moves.empty() ? safe_moves : center_moves;
    static std::mt19937 rng{ std::random_device{}() };
    std::uniform_int_distribution<size_t> dist(0, candidates.size() - 1);
    return candidates[dist(rng)];
}
// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<WordSmartAI>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name()
        << ", enter row (0-2), col (0-2), and a letter (A-Z): ";

    while (!(std::cin >> x >> y >> letter) ||
        x < 0 || x > 2 || y < 0 || y > 2 ||
        !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), col (0-2), and a valid letter (A-Z): ";
    }

    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}