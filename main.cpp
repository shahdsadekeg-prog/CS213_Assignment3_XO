#include "BoardGame_Framework.h"
#include <iostream>
#include <limits>
#include "Numerical_Game.h"
#include "Memory_Game.h"
using namespace std;
using namespace bgf;

 static void play_memory() {
    auto ui = make_shared<MemoryConsoleUI>();
    auto board = make_shared<MemoryBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
 static void play_numerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();


    GameEngine<int> game(board, players, ui);
    game.run();
}


int main() {
    while (true) {
        cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Numerical Tic-Tac-Toe\n"
            << "2. Memory Tic-Tac-Toe\n"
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
            play_numerical();
            break;
        case 2:
            play_memory();
            break;

        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}