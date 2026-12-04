# Tic-Tac-Toe

A two-player, console-based Tic-Tac-Toe game written in C++. Players take
turns placing `X` and `O` on a numbered 3×3 board. The game checks for a win
or draw after each move and offers a replay option when the round ends.

## Build and run

From the repository root, compile the program with a C++11-compatible
compiler:

```bash
g++ -std=c++11 -Wall -Wextra -pedantic \
  tiktaktoe/Main.cpp -o /tmp/tictactoe
/tmp/tictactoe
```

## How to play

At the start of each round, the board shows the positions to choose:

```text
 1 | 2 | 3
---+---+---
 4 | 5 | 6
---+---+---
 7 | 8 | 9
```

Player `X` goes first. Enter the number for an open square when prompted.
Players alternate turns, and the board updates after every valid move. Enter
`y` when asked to play again to start a fresh round, or `n` to exit.

The game rejects non-numeric input, positions outside 1–9, and positions
already occupied. A player wins by placing three marks in a row horizontally,
vertically, or diagonally. If all nine squares are occupied without a winner,
the game declares a draw.

## Assignment requirements

This program implements the Tic-Tac-Toe assignment in
`assignments/Assignments_and_Lab.md`:

| Requirement | Implementation |
| --- | --- |
| Numbered 3×3 board | `createBoard` initializes cells with `1` through `9`; `displayBoard` prints them. |
| Two players | `playGame` alternates between `X` and `O`. |
| Validate moves | `readMove` checks that input is one number in range and that the cell is free. |
| Show the updated board | `playGame` displays the board after each accepted move. |
| Detect wins and draws | `hasWon` checks rows, columns, and diagonals; `isBoardFull` detects a draw. |
| Replay | `askToReplay` asks whether to start another round. |
| Organized and commented code | The implementation is divided into focused functions with comments for key logic. |

## Source guide

All game code is in `Main.cpp`:

- `Board` is a fixed 3×3 array of characters.
- `createBoard` creates a fresh numbered board for each round.
- `displayBoard` prints the current board.
- `readMove` reads and validates a player's chosen square, then converts it
  into row and column indexes.
- `hasWon` checks all eight possible winning lines.
- `isBoardFull` checks whether any numbered square remains.
- `playGame` manages turns and ends the round after a win, draw, or
  end-of-input.
- `askToReplay` handles the replay prompt.
- `main` repeats rounds while the players choose to continue.

The program uses only the C++ standard library and does not save game data.
