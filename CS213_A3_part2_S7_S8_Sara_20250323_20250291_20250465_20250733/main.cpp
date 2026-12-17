/*#include "BoardGame_Framework.h"
#include <iostream>
#include <limits>
#include "Numerical_Game.h"
#include "Memory_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "Misere_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"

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
 static void play_sus() {
    auto ui = make_shared<SUSConsoleUI>();
    auto board = make_shared<SUSBoard>();
    auto players = ui->setup_players();
    

    GameEngine<char> game(board, players, ui);
    game.run();
}
 static void play_four_in_a_row() {
    auto ui = make_shared<FourInARowConsoleUI>();
    auto board = make_shared<FourInARowBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
 static void play_misere() {
     auto ui = make_shared<MisereConsoleUI>();
     auto board = make_shared<MisereBoard>();
     auto players = ui->setup_players();
     GameEngine<char> game(board, players, ui);
     game.run();
 }
 void play_five_by_five() {
     auto ui = std::make_shared<FiveByFiveConsoleUI>();
     auto board = std::make_shared<FiveByFiveBoard>();
     auto players = ui->setup_players();

     bgf::GameEngine<char> game(board, players, ui);
     game.run();
 }
 static void play_word() {
     auto ui = make_shared<WordConsoleUI>();
     auto board = make_shared<WordBoard>();
     auto players = ui->setup_players();

     GameEngine<char> game(board, players, ui);
     game.run();
 }
int main() {
    while (true) {
        cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Numerical Tic-Tac-Toe\n"
            << "2. Memory Tic-Tac-Toe\n"
            << "3. SUS Tic-Tac-Toe\n"
			<< "4. Four in a Row\n"
			<< "5. Misere Tic-Tac-Toe\n"
            << "6. Five by Five\n"
            << "7. Word Tic-Tac-Toe\n"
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
		case 3:
			play_sus();
			break;
		case 4:
			play_four_in_a_row();
			break;
		case 5:
			play_misere();
			break;
        case 6:
            play_five_by_five();
            break;
        case 7:
            play_word();
            break;
        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }

    }
   return 0;
}*/