# Game #11: Infinity Tic-Tac-Toe (Group Game)

## 1. Game Overview & Rules
**Infinity Tic-Tac-Toe** is a dynamic variant of classic $3 \times 3$ Tic-Tac-Toe in which old moves periodically vanish from the board. During the first six moves, marks are placed normally on empty cells. Starting from the seventh move onward, the oldest active mark on the board disappears immediately after each new valid move, ensuring that no player ever holds more than three marks on the grid simultaneously. A player wins by aligning three of their symbols horizontally, vertically, or diagonally before any of those marks vanish. Because cells continuously free up, the game eliminates traditional board-fill draws and continues until a winning alignment is achieved.

---

## 2. Design & Implementation Details
To adhere strictly to the **Open/Closed Principle (OCP)**, the game was implemented in `Infinity_XO.h` and `Infinity_XO.cpp` by extending `BoardGame_Framework.h` inside `namespace bgf` without modifying a single line of the core framework:

* **`InfinityBoard` (inherits from `bgf::Board<char>`):**
  * Manages the $3 \times 3$ grid initialized with a blank space character (`' '`).
  * Maintains a chronological move queue (`std::deque<std::pair<int, int>> move_history`) that records the coordinates of each valid move in insertion order.
  * **`update_board(const bgf::Move<char>& move)`:** Validates cell bounds and availability, places the player's symbol, appends the coordinates to `move_history`, and checks if `move_history.size() > 6`. Once exceeded, it pops the oldest entry from the front of the deque and resets that cell to blank.
  * **`is_win(const bgf::Player<char>& player)`:** Evaluates all three rows, three columns, and two main diagonals after the board state updates.
  * **`is_draw(const bgf::Player<char>& player)`:** Returns `false` because the sliding window of six active marks prevents the grid from permanently filling up.
  * **`get_valid_moves(char symbol)` & `clone()`:** Exposes all currently blank cells as candidate moves—allowing `bgf::RandomPlayer<char>` to work automatically out of the box—and supports deep state cloning for future AI extensions.

* **`InfinityConsoleUI` (inherits from `bgf::ConsoleUI<char>`):**
  * **`setup_players()`:** Prompts for player names and types (`Human` or `Random Computer`) and instantiates the corresponding `bgf::Player<char>` or `bgf::RandomPlayer<char>` objects.
  * **`get_human_move(const bgf::Player<char>& player)`:** Reads and validates $(x, y)$ coordinates in the range $[0, 2]$ while separating console I/O completely from board rules.

* **Menu Integration (`main.cpp`):**
  * Integrated into the unified application menu via `play_infinity_xo()`, wiring `InfinityBoard`, `InfinityConsoleUI`, and the configured players into `bgf::GameEngine<char>::run()`.

---

## 3. Application of OOP Principles (A-PIE)
* **Abstraction:** `bgf::Board<T>` and `bgf::UI<T>` define abstract contracts (`update_board`, `is_win`, `is_draw`, `get_human_move`) that allow `bgf::GameEngine<char>` to execute the game loop without knowing the internal rules of Infinity Tic-Tac-Toe.
* **Polymorphism:** Through virtual method overriding and `std::shared_ptr` base-class pointers (`Board<char>`, `Player<char>`, `UI<char>`), the game engine dynamically dispatches calls to `InfinityBoard`, `InfinityConsoleUI`, and `bgf::RandomPlayer<char>` at runtime.
* **Inheritance:** `InfinityBoard` reuses grid storage, dimension tracking, and `in_bounds()` validation from `bgf::Board<char>`, while `InfinityConsoleUI` inherits formatted ASCII matrix rendering from `bgf::ConsoleUI<char>`.
* **Encapsulation:** Internal board state (`board`), chronological history (`move_history`), and the `MAX_ACTIVE_MOVES = 6` constraint are kept `private`/`protected`, ensuring board mutations occur exclusively through validated `update_board()` calls.

---

## 4. What Was Special or Challenging
* **Temporal State Tracking:** Unlike standard Tic-Tac-Toe where placed marks are permanent, `InfinityBoard` requires tracking the exact chronological order of moves. Using `std::deque` provided $O(1)$ insertion at the back and $O(1)$ removal of the oldest move from the front.
* **Order of Operations in `update_board()`:** A key edge case is ensuring the oldest mark is removed *before* `GameEngine::submit_move()` checks `is_win()`. Applying the move, evicting the 7th-oldest mark immediately inside `update_board()`, and then evaluating win conditions guarantees that vanished marks never contribute to a false win.
* **Rethinking Draw Conditions:** Standard $3 \times 3$ boards check `n_moves == 9` for a draw. In Infinity Tic-Tac-Toe, `n_moves` grows indefinitely while active cells never exceed six, requiring `is_draw()` to be redesigned around the game's non-terminating grid capacity.

---

## 5. Execution Snapshots
> **[Insert 2–3 screenshots here showing:]**
> 1. Player setup and initial moves (Moves 1–6).
> 2. Move 7+ demonstrating the disappearance of the oldest mark on the $3 \times 3$ grid.
> 3. Final winning alignment and victory message from `GameEngine`.