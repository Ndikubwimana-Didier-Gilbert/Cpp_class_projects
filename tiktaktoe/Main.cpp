#include <array>
#include <iostream>
#include <sstream>
#include <string>

using Board = std::array<std::array<char, 3>, 3>;

// Builds a fresh 3x3 board with cells labeled 1-9 so players can pick by number.
Board createBoard()
{
    return {{{'1', '2', '3'}, {'4', '5', '6'}, {'7', '8', '9'}}};
}

// Prints the board as a grid, showing X/O for played cells and numbers for open ones.
void displayBoard(const Board& board)
{
    std::cout << '\n';
    for (int row = 0; row < 3; ++row) {
        std::cout << ' ' << board[row][0] << " | " << board[row][1] << " | "
                  << board[row][2] << '\n';
        if (row < 2) {
            std::cout << "---+---+---\n";
        }
    }
    std::cout << '\n';
}

// Checks every row, column, and diagonal for a three-in-a-row.
bool hasWon(const Board& board, char player)
{
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == player && board[i][1] == player && board[i][2] == player)
            || (board[0][i] == player && board[1][i] == player && board[2][i] == player)) {
            return true;
        }
    }

    return (board[0][0] == player && board[1][1] == player && board[2][2] == player)
        || (board[0][2] == player && board[1][1] == player && board[2][0] == player);
}

// A full board contains no numbered, unplayed cells.
bool isBoardFull(const Board& board)
{
    for (const auto& row : board) {
        for (char cell : row) {
            if (cell != 'X' && cell != 'O') {
                return false;
            }
        }
    }
    return true;
}

// Reads a valid, unoccupied cell; returns false if input ends.
bool readMove(const Board& board, char player, int& row, int& column)
{
    while (true) {
        std::string input;
        std::cout << "Player " << player << ", enter a position (1-9): ";

        if (!std::getline(std::cin, input)) {
            return false;
        }

        std::istringstream inputStream(input);
        int position;
        char extraCharacter;
        if (!(inputStream >> position) || (inputStream >> extraCharacter)) {
            std::cout << "Invalid input. Enter one number from 1 to 9.\n";
            continue;
        }

        if (position < 1 || position > 9) {
            std::cout << "Invalid position. Choose a number from 1 to 9.\n";
            continue;
        }

        // Convert the numbered cell to zero-based row and column indexes.
        row = (position - 1) / 3;
        column = (position - 1) % 3;
        if (board[row][column] == 'X' || board[row][column] == 'O') {
            std::cout << "That position is already taken. Choose another.\n";
            continue;
        }

        return true;
    }
}

// Runs one round and stops on a win, draw, or end of input.
void playGame()
{
    Board board = createBoard();
    char player = 'X';
    displayBoard(board);

    while (true) {
        int row;
        int column;
        if (!readMove(board, player, row, column)) {
            std::cout << "\nInput ended. Exiting the game.\n";
            return;
        }

        board[row][column] = player;
        displayBoard(board);

        if (hasWon(board, player)) {
            std::cout << "Player " << player << " wins!\n";
            return;
        }
        if (isBoardFull(board)) {
            std::cout << "The game is a draw.\n";
            return;
        }

        player = (player == 'X') ? 'O' : 'X';
    }
}

// Prompts until the replay choice is valid; returns false at end of input.
bool askToReplay()
{
    while (true) {
        // Read the whole line so no leftover newline reaches the next game's input.
        std::string answer;
        std::cout << "Play again? (y/n): ";
        if (!std::getline(std::cin, answer)) {
            return false;
        }
        if (answer == "y" || answer == "Y") {
            return true;
        }
        if (answer == "n" || answer == "N") {
            return false;
        }
        std::cout << "Please enter y or n.\n";
    }
}

int main()
{
    do {
        playGame();
    } while (std::cin && askToReplay());

    return 0;
}
