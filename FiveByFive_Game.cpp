#include "FiveByFive_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== FiveByFiveBoard ====================

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y(); 
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || n_moves >= 24) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int FiveByFiveBoard::count_three_in_a_row(char symbol) const {
    int count = 0;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;

            if (j + 2 < columns &&
                board[i][j + 1] == symbol && board[i][j + 2] == symbol) {
                ++count;
            }

            if (i + 2 < rows &&
                board[i + 1][j] == symbol && board[i + 2][j] == symbol) {
                ++count;
            }

            if (i + 2 < rows && j + 2 < columns &&
                board[i + 1][j + 1] == symbol && board[i + 2][j + 2] == symbol) {
                ++count;
            }

            if (i + 2 < rows && j - 2 >= 0 &&
                board[i + 1][j - 1] == symbol && board[i + 2][j - 2] == symbol) {
                ++count;
            }
        }
    }
    return count;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false; 

    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) > count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;

    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) < count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;

    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) == count_three_in_a_row(opp);
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves; 

    moves.reserve(25 - n_moves);
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
// ==================== FiveByFiveSmartAI ====================

FiveByFiveSmartAI::FiveByFiveSmartAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int FiveByFiveSmartAI::evaluate(const FiveByFiveBoard& board) const {
    char ai_sym = this->symbol;
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    int ai_triplets = board.count_three_in_a_row(ai_sym);
    int opp_triplets = board.count_three_in_a_row(opp_sym);

    int score = (ai_triplets - opp_triplets) * 10;

    if (board.get_cell(2, 2) == ai_sym) score += 2;
    else if (board.get_cell(2, 2) == opp_sym) score -= 2;

    return score;
}

int FiveByFiveSmartAI::minimax(FiveByFiveBoard& board, int depth, int alpha, int beta, bool is_maximizing) const {
    if (depth == 0 || board.get_n_moves() >= 24) {
        return evaluate(board);
    }

    char ai_sym = this->symbol;
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    if (is_maximizing) {
        int max_eval = std::numeric_limits<int>::min();
        for (const auto& move : board.get_valid_moves(ai_sym)) {
            board.update_board(move); 
            int eval = minimax(board, depth - 1, alpha, beta, false);
            board.undo_move(move);   

            max_eval = std::max(max_eval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break;
        }
        return max_eval;
    }
    else {
        int min_eval = std::numeric_limits<int>::max();
        for (const auto& move : board.get_valid_moves(opp_sym)) {
            board.update_board(move);
            int eval = minimax(board, depth - 1, alpha, beta, true);
            board.undo_move(move);

            min_eval = std::min(min_eval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break;
        }
        return min_eval;
    }
}

std::optional<bgf::Move<char>> FiveByFiveSmartAI::choose_move() {
    const bgf::Board<char>* base_ptr = this->get_board_ptr();
    const auto* original_board = dynamic_cast<const FiveByFiveBoard*>(base_ptr);
    if (!original_board) return std::nullopt;

    FiveByFiveBoard sim_board = *original_board;
    auto moves = sim_board.get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    int search_depth = (sim_board.get_n_moves() < 14) ? 3 : 4;

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves.front();

    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, search_depth - 1,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
            false);
        sim_board.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}
// ==================== FiveByFiveConsoleUI ====================

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label); 

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FiveByFiveSmartAI>(name, symbol);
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

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and col (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}