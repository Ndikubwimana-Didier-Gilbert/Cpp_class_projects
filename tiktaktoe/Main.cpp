#include <array>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using Board = std::array<std::array<char, 3>, 3>;

// Who controls player O. Player X is always a human.
enum class Mode { TwoPlayers, ComputerEasy, ComputerHard };

// How a single round ended.
enum class Result { XWins, OWins, Draw, InputEnded };

// Running totals kept across replays.
struct Scoreboard {
    int xWins = 0;
    int oWins = 0;
    int draws = 0;
};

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

// A cell is open while it still shows its number instead of X or O.
bool isOpen(const Board& board, int row, int column)
{
    return board[row][column] != 'X' && board[row][column] != 'O';
}

// A full board contains no numbered, unplayed cells.
bool isBoardFull(const Board& board)
{
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            if (isOpen(board, row, column)) {
                return false;
            }
        }
    }
    return true;
}

char otherPlayer(char player)
{
    return (player == 'X') ? 'O' : 'X';
}

// Reads one whole line holding a single number in [min, max].
// Re-prompts on bad input; returns false if input ends.
bool readNumber(const std::string& prompt, int min, int max, int& number)
{
    while (true) {
        std::string input;
        std::cout << prompt;
        if (!std::getline(std::cin, input)) {
            return false;
        }

        std::istringstream inputStream(input);
        char extraCharacter;
        if (!(inputStream >> number) || (inputStream >> extraCharacter)
            || number < min || number > max) {
            std::cout << "Invalid input. Enter one number from " << min << " to "
                      << max << ".\n";
            continue;
        }
        return true;
    }
}

// Reads a valid, unoccupied cell from a human; returns false if input ends.
bool readMove(const Board& board, char player, int& row, int& column)
{
    while (true) {
        int position;
        std::string prompt = "Player " + std::string(1, player) + ", enter a position (1-9): ";
        if (!readNumber(prompt, 1, 9, position)) {
            return false;
        }

        // Convert the numbered cell to zero-based row and column indexes.
        row = (position - 1) / 3;
        column = (position - 1) % 3;
        if (!isOpen(board, row, column)) {
            std::cout << "That position is already taken. Choose another.\n";
            continue;
        }
        return true;
    }
}

// Easy computer: picks any open cell at random.
void chooseRandomMove(const Board& board, int& row, int& column)
{
    std::vector<int> openCells;
    for (int cell = 0; cell < 9; ++cell) {
        if (isOpen(board, cell / 3, cell % 3)) {
            openCells.push_back(cell);
        }
    }

    static std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<std::size_t> pick(0, openCells.size() - 1);
    int cell = openCells[pick(generator)];
    row = cell / 3;
    column = cell % 3;
}

// Minimax search: scores the board from the computer's point of view, with
// `toMove` about to play. Wins score higher the sooner they happen and losses
// score higher the later they happen, so the computer wins fast and resists long.
int minimax(Board& board, char computer, char toMove, int depth)
{
    if (hasWon(board, computer)) {
        return 10 - depth;
    }
    if (hasWon(board, otherPlayer(computer))) {
        return depth - 10;
    }
    if (isBoardFull(board)) {
        return 0;
    }

    bool maximizing = (toMove == computer);
    int bestScore = maximizing ? -100 : 100;
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            if (!isOpen(board, row, column)) {
                continue;
            }
            // Try the move, score it, then restore the cell's number.
            char saved = board[row][column];
            board[row][column] = toMove;
            int score = minimax(board, computer, otherPlayer(toMove), depth + 1);
            board[row][column] = saved;

            if (maximizing ? score > bestScore : score < bestScore) {
                bestScore = score;
            }
        }
    }
    return bestScore;
}

// Hard computer: plays the minimax-best move, so it never loses.
void chooseBestMove(Board board, char computer, int& row, int& column)
{
    int bestScore = -100;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (!isOpen(board, r, c)) {
                continue;
            }
            char saved = board[r][c];
            board[r][c] = computer;
            int score = minimax(board, computer, otherPlayer(computer), 1);
            board[r][c] = saved;

            if (score > bestScore) {
                bestScore = score;
                row = r;
                column = c;
            }
        }
    }
}

// Runs one round starting with `firstPlayer` and reports how it ended.
Result playGame(Mode mode, char firstPlayer)
{
    Board board = createBoard();
    char player = firstPlayer;
    std::cout << "\nPlayer " << firstPlayer << " goes first.\n";
    displayBoard(board);

    while (true) {
        int row;
        int column;
        bool computerTurn = (mode != Mode::TwoPlayers && player == 'O');

        if (computerTurn) {
            if (mode == Mode::ComputerEasy) {
                chooseRandomMove(board, row, column);
            } else {
                chooseBestMove(board, player, row, column);
            }
            std::cout << "Computer (" << player << ") chooses " << row * 3 + column + 1
                      << ".\n";
        } else if (!readMove(board, player, row, column)) {
            return Result::InputEnded;
        }

        board[row][column] = player;
        displayBoard(board);

        if (hasWon(board, player)) {
            std::cout << (computerTurn ? "The computer" : "Player " + std::string(1, player))
                      << " wins!\n";
            return (player == 'X') ? Result::XWins : Result::OWins;
        }
        if (isBoardFull(board)) {
            std::cout << "The game is a draw.\n";
            return Result::Draw;
        }

        player = otherPlayer(player);
    }
}

// Asks which game mode to play; returns false if input ends.
bool chooseMode(Mode& mode)
{
    std::cout << "Choose a game mode:\n"
              << "  1. Two players\n"
              << "  2. Against the computer (easy)\n"
              << "  3. Against the computer (hard)\n";
    int choice;
    if (!readNumber("Enter 1, 2, or 3: ", 1, 3, choice)) {
        return false;
    }
    mode = (choice == 1) ? Mode::TwoPlayers
         : (choice == 2) ? Mode::ComputerEasy
                         : Mode::ComputerHard;
    if (mode != Mode::TwoPlayers) {
        std::cout << "You are X; the computer is O.\n";
    }
    return true;
}

// Adds a finished round to the totals and prints them.
void recordResult(Scoreboard& score, Result result)
{
    if (result == Result::XWins) {
        ++score.xWins;
    } else if (result == Result::OWins) {
        ++score.oWins;
    } else if (result == Result::Draw) {
        ++score.draws;
    }
    std::cout << "Score -> X: " << score.xWins << "  O: " << score.oWins
              << "  Draws: " << score.draws << '\n';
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
    std::cout << "Welcome to Tic-Tac-Toe!\n";
    Mode mode;
    if (!chooseMode(mode)) {
        return 0;
    }

    Scoreboard score;
    char firstPlayer = 'X';
    while (true) {
        Result result = playGame(mode, firstPlayer);
        if (result == Result::InputEnded) {
            std::cout << "\nInput ended. Exiting the game.\n";
            break;
        }
        recordResult(score, result);
        if (!askToReplay()) {
            break;
        }
        // Take turns going first so neither side keeps the opening advantage.
        firstPlayer = otherPlayer(firstPlayer);
    }

    std::cout << "Thanks for playing!\n";
    return 0;
}
