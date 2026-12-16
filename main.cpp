#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Infinity_XO.h"
#include "NumericalTicTacToe.h"
#include "Misere_XO.h"
#include "Diamond_XO.h"
#include "Memory_XO.h"
#include "FourByFour_XO.h"
#include "Pyramid_XO.h"
#include "Connect_Four.h"
#include "SUS.H"
#include "Word_XO.h"
#include "XO_5x5.h"
#include "SmartAIPlayer.h"
#include <iostream>
#include <limits>

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Word_XO() {
    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_XO_5x5() {
    auto ui = std::make_shared<XO5x5ConsoleUI>();
    auto board = std::make_shared<XO5x5Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_SUS() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_memory_xo() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_by_four_xo() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid_xo() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


void play_infinity_xo() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical_xo() {
    NumericalGame game;
    game.start();
}

void play_misere_xo() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond_xo() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Connect_Four() {
    auto ui = std::make_shared<FourConsoleUI>();
    auto board = std::make_shared<FourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Classic X-O (3x3)\n"
            << "2. Infinity Tic-Tac-Toe (3x3)\n"
            << "3. Numerical Tic-Tac-Toe (3x3)\n"
            << "4. Memory X-O (3x3)\n"
            << "5. Misere X-O (3x3)\n"
            << "6. Diamond X-O\n"
            << "7. Four-by-Four X-O\n"
            << "8. Pyramid X-O\n"
            << "9. Connect Four\n"
            << "10. Word X-O\n"
            << "11. X-O 5x5\n"
            << "12. SUS\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_xo();
            break;
        case 2:
            play_infinity_xo();
            break;
        case 3:
            play_numerical_xo();
            break;
        case 4:
            play_memory_xo();
            break;
        case 5:
            play_misere_xo();
            break;
        case 6:
            play_diamond_xo();
            break;
        case 7:
            play_four_by_four_xo();
            break;
        case 8:
            play_pyramid_xo();
            break;
        case 9:
            play_Connect_Four();
            break;
        case 10:
            play_Word_XO();
            break;
        case 11:
            play_XO_5x5();
            break;
        case 12:
            play_SUS(); 
            break;       
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
