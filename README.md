# Numerical Tic-Tac-Toe (CS213 Assignment 3)

## Files
- `Framework.h`: the framework supplied for the assignment (kept separate).
- `NumericalTicTacToe.h`: game-specific classes derived from the framework.
- `main.cpp`: program entry point.

## Requirements
- C++17 or later.
- Compile with:
  `g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o numerical_tic_tac_toe`
- Run:
  `./numerical_tic_tac_toe` (Windows: `numerical_tic_tac_toe.exe`)

## How to play
- Player 1 uses odd numbers: 1, 3, 5, 7, 9.
- Player 2 uses even numbers: 2, 4, 6, 8.
- Players take turns. Enter `row column number`, using zero-based row/column indexes (0, 1, 2).
- A completed row, column, or diagonal totaling 15 wins.
- If all nine cells are filled without a 15-line, the result is a draw.
- Each number can be used only once.

## Design
`NumericalBoard` inherits from `bgf::Board<int>` and implements move validation, win detection, draw detection, and valid move generation for the random player.

`NumericalUI` inherits from `bgf::ConsoleUI<int>` and implements player setup and human input.

`NumericalGame` connects the board, UI, and the framework's `bgf::GameEngine<int>`. The framework's `bgf::Player<int>` and `bgf::RandomPlayer<int>` are used for human and random-computer players.

## Notes
The framework's move object stores the selected number as its `symbol`. The board checks turn parity using the move count, so an odd number is accepted on Player 1's turn and an even number on Player 2's turn.
