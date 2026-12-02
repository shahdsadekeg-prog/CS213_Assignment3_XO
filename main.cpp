#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include <iostream>
#include <limits>
#include <Numerical_Game.h>
#include <Memory_Game.h>
using namespace std;
using namespace bgf;

void play_xo() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}
void play_memory() {
    auto ui = make_shared<MemoryConsoleUI>();
    auto board = make_shared<memoryBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
void play_numerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();
}

    GameEngine<char> game(board, players, ui);
    game.run();
}


int main() {
    while (true) {
        cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Classic X-O (3x3)\n"
            << "2. Numerical Tic-Tac-Toe\n"
            << "3. Memory Tic-Tac-Toe\n"
            << "0. Exit\n"
            << "Choose a game: ";


        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(std::numeric_limits<streamsize>::max(), '\n');
            continue;
        }


        if (choice == 0) break;


        switch (choice) {
        case 1:
            play_xo();
            break;
        case 2:
            play_numerical();
            break;
        case 3:
            play_memory();
            break;

        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}