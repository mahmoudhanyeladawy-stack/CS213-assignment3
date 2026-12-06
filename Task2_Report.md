# Task 2 Report – Numerical Tic-Tac-Toe

## 1. Introduction
Numerical Tic-Tac-Toe is a two-player mathematical game played on a 3×3 board. The first player uses odd numbers (1, 3, 5, 7, 9), while the second player uses even numbers (2, 4, 6, 8). The players alternate turns and each number can be used once. A player wins when their move completes a row, column, or diagonal whose sum is exactly 15. If the board becomes full without such a line, the game is a draw.

## 2. Object-Oriented Design
The implementation reuses the provided BGF framework:
- `NumericalBoard` inherits from `bgf::Board<int>`. It stores the 3×3 board, tracks used numbers, validates moves, and checks winning and draw conditions.
- `NumericalUI` inherits from `bgf::ConsoleUI<int>`. It collects player names and player types, reads human moves, and uses the framework's board display.
- `NumericalGame` creates the board and UI, sets up the two players, and starts `bgf::GameEngine<int>`.
- The framework's `bgf::Player<int>` is used for human players, and `bgf::RandomPlayer<int>` is available as a computer opponent.

## 3. Game Logic
Each move contains a row, column, and number. The board rejects a move if the coordinates are outside the board, the cell is occupied, the number is outside 1–9, the number was already used, or its parity does not match the current turn. After a valid move, the board checks all three rows, all three columns, and both diagonals. If any complete line sums to 15, the current player wins. If nine moves have been made and no winning line exists, the game is a draw.

## 4. Running and Testing
The program can be compiled using a C++17 compiler:
`g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o numerical_tic_tac_toe`

Suggested tests:
1. Try placing an even number on Player 1's turn; the move should be rejected.
2. Try using the same number twice; the second move should be rejected.
3. Try placing a number in an occupied cell or outside the board; the move should be rejected.
4. Complete a line such as 8 + 1 + 6 = 15; the player who places the final number should win.
5. Fill the board without a line totaling 15; the game should report a draw.

## 5. Challenges
The main implementation challenges are enforcing the correct odd/even number for each turn, preventing reuse of numbers, and checking all eight possible winning lines. These are handled in `NumericalBoard`, keeping the game rules separate from input and display code.

## 6. Screenshots
Add screenshots from your own program run in this section:
- Screenshot 1: the initial board and player setup.
- Screenshot 2: a game in progress showing both odd and even moves.
- Screenshot 3: a winning result or a draw result.

## 7. Conclusion
The game is implemented using inheritance from the supplied framework. The framework handles the game loop, player turns, and display flow, while the derived classes implement the rules and console input specific to Numerical Tic-Tac-Toe.
