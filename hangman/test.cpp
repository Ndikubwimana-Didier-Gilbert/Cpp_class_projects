#include <iostream>
#include <string>
#include <random>
#include <sstream>
#include <vector>
using namespace std;

// Each finished round returns these values so the session loop can update
// the total score and streak without needing access to the hidden word.

struct RoundResult {
    bool completed;
    bool won;
    int max_wrong;
    int mistakes;
    int hints_used;
    int word_length;
    int score;

    RoundResult()
        : completed(false), won(false), max_wrong(0), mistakes(0),
          hints_used(0), word_length(0), score(0) {}
};

// Wins earn points for word length, difficulty, and remaining lives.
// Losing rounds always score zero.
int calculate_round_score(const RoundResult &result) {
    if (!result.won)
        return 0;

    int difficulty_bonus = 100;
    if (result.max_wrong == 7)
        difficulty_bonus = 200;
    else if (result.max_wrong == 5)
        difficulty_bonus = 300;

    const int remaining_lives = result.max_wrong - result.mistakes;
    return result.word_length * 100 + difficulty_bonus + remaining_lives * 50;
}

// Converts the mistake limit back to the difficulty name shown on the board.
const char *difficulty_name(int max_wrong) {
    if (max_wrong == 9)
        return "Easy";
    if (max_wrong == 7)
        return "Medium";
    return "Hard";
}

// Prints round details together with totals kept by the session loop.
void display_scoreboard(const RoundResult &result, int total_score,
                        int current_streak, int best_streak) {
    cout << "\n--- Round scoreboard ---\n";
    cout << "Result: " << (result.won ? "Win" : "Loss") << '\n';
    cout << "Difficulty: " << difficulty_name(result.max_wrong) << '\n';
    cout << "Round score: " << result.score << '\n';
    cout << "Total score: " << total_score << '\n';
    cout << "Hints used: " << result.hints_used << '\n';
    cout << "Win streak: " << current_streak
         << " | Best streak: " << best_streak << '\n';
}

// Returns a uniformly selected integer in the inclusive range [0, max].
int getRandomInt(int max) {
    // Seeded only once when the function is first called
    static std::random_device rd;
    static std::mt19937 gen(rd());

    std::uniform_int_distribution<int> distrib(0, max);
    return distrib(gen);
}

// Reveals every hidden occurrence of letter and returns how many were found.
int reveal_char(const string &secret, string &shown, char letter) {
    int count = 0;
    for (int j = 0; j < (int)secret.size(); j++) {
        if (secret[j] == letter && shown[j] == '_') {
            shown[j] = letter;
            count++;
        }
    }
    return count;
}

// Converts ASCII uppercase letters to lowercase for case-insensitive guesses.
string to_lower(string s) {
    for (char &character : s) {
        if (character >= 'A' && character <= 'Z')
            character = character - 'A' + 'a';
    }
    return s;
}

// Whole-word guesses must contain only lowercase alphabetic characters.
bool is_letter_word(const string &word) {
    if (word.empty())
        return false;
    for (char character : word) {
        if (character < 'a' || character > 'z')
            return false;
    }
    return true;
}

// Picks the most frequent hidden letter; ties are resolved alphabetically.
char smart_hint(const string &secret, const string &shown, bool guessed[26]) {
    int freq[26];
    for (int c = 0; c < 26; c++)
        freq[c] = 0;

    for (int j = 0; j < (int)secret.size(); j++) {
        if (shown[j] == '_' && secret[j] >= 'a' && secret[j] <= 'z')
            freq[secret[j] - 'a']++;
    }

    int best = -1;
    for (int c = 0; c < 26; c++) {
        if (!guessed[c] && freq[c] > 0) {
            if (best == -1 || freq[c] > freq[best])
                best = c;
        }
    }

    if (best == -1)
        return '\0';
    return 'a' + best;
}

// Shows wrong letter and whole-word attempts in separate lists.
void display_incorrect_guesses(const string &letters, const vector<string> &words) {
    cout << "Incorrect guesses: ";
    if (letters.empty()) {
        cout << "none";
    } else {
        for (char letter : letters)
            cout << letter << ' ';
    }

    cout << "\nIncorrect word guesses: ";
    if (words.empty()) {
        cout << "none";
    } else {
        for (const string &word : words)
            cout << word << ' ';
    }
    cout << '\n';
}

// Reads a complete category line and rejects malformed or out-of-range values.
bool read_category_choice(int category_count, int &option) {
    while (true) {
        cout << "Choose a category: ";
        string input;
        if (!getline(cin, input))
            return false;

        istringstream input_stream(input);
        char extra_character;
        if (!(input_stream >> option) || (input_stream >> extra_character)
            || option < 1 || option > category_count) {
            cout << "Invalid choice. Enter a number from 1 to "
                 << category_count << ".\n";
            continue;
        }
        return true;
    }
}

// Maps the player's choice to its allowed number of mistakes.
bool read_difficulty(int &max_wrong) {
    while (true) {
        cout << "Choose difficulty (1. Easy - 9 mistakes, 2. Medium - 7, "
                "3. Hard - 5): ";
        string input;
        if (!getline(cin, input))
            return false;

        istringstream input_stream(input);
        char extra_character;
        int option;
        if (!(input_stream >> option) || (input_stream >> extra_character)
            || option < 1 || option > 3) {
            cout << "Invalid choice. Enter 1, 2, or 3.\n";
            continue;
        }

        if (option == 1)
            max_wrong = 9;
        else if (option == 2)
            max_wrong = 7;
        else
            max_wrong = 5;
        return true;
    }
}

// Runs one round. The returned result is incomplete if input ends early.
RoundResult play_game() {
    RoundResult result;
    const int num_categories = 3;
    const int max_drawing_stage = 9;

    // Keep category word lists together here so adding words is straightforward.
    string countries[] = {"scotland", "denmark", "portugal", "ethiopia", "botswana","ghana","rwanda"};
    string animals[]   = {"elephant", "zebra", "goat", "hen", "cheetah"};
    string fruits[]    = {"mango", "orange", "apple", "maracuja", "avocado","pineapple"};

    // Drawing snapshots are indexed from 0 to 9, independently of difficulty.
    string hang_tree[] = {
        "--------------\n"
        "|             \n"
        "|             \n"
        "|             \n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |       \n"
        "|             \n"
        "|             \n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |-----\n"
        "|             \n"
        "|             \n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |-----|\n"
        "|           |\n"
        "|             \n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |-----|\n"
        "|           |\n"
        "|           o\n"
        "|             \n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |-----|\n"
        "|           |\n"
        "|           o\n"
        "|           |\n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |-----|\n"
        "|           |\n"
        "|           o\n"
        "|          /|\n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |-----|\n"
        "|           |\n"
        "|           o\n"
        "|          /|\\\n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |-----|\n"
        "|           |\n"
        "|           o\n"
        "|          /|\\\n"
        "|          /\n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |-----|\n"
        "|           |\n"
        "|           o\n"
        "|          /|\\\n"
        "|          / \\\n"
        "|             \n"
        "****************************\n"
    };

    cout << "\n=== HANGMAN ===\n";
    int max_wrong;
    if (!read_difficulty(max_wrong))
        return result;
    result.max_wrong = max_wrong;

    cout << "1. Countries\n2. Animals\n3. Fruits\n";
    int option;
    if (!read_category_choice(num_categories, option)) {
        return result;
    }

    int index;
    string secret;


    if (option == 1) {
        index = getRandomInt(6);
        secret = countries[index];
    } else if (option == 2) {
        index = getRandomInt(4);
        secret = animals[index];
    } else {
        index = getRandomInt(5);
        secret = fruits[index];
    }

    string shown(secret.size(), '_');
    result.word_length = static_cast<int>(secret.size());
    bool guessed[26];
    for (int c = 0; c < 26; c++)
        guessed[c] = false;

    int wrong = 0;
    int hints_left = 2;
    string incorrect_guesses;
    vector<string> incorrect_word_guesses;

    while (wrong < max_wrong && shown.find('_') != string::npos) {
        // Scale mistakes onto the ten drawing stages; hard levels advance faster.
        const int drawing_stage = wrong * max_drawing_stage / max_wrong;
        cout << "\n" << hang_tree[drawing_stage];
        cout << "\nWord: ";
        for (int k = 0; k < (int)shown.size(); k++)
            cout << shown[k] << ' ';

        cout << "\nLives: " << (max_wrong - wrong) << " | Hints: " << hints_left;
        cout << '\n';
        display_incorrect_guesses(incorrect_guesses, incorrect_word_guesses);

        cout << "Guess a letter, the whole word, or '?' for a smart hint: ";
        string input;
        if (!getline(cin, input)) {
            cout << "\nInput ended. Exiting the game.\n";
            return result;
        }
        input = to_lower(input);
        if (input.empty()) {
            cout << "Please enter a guess.\n";
            continue;
        }

        // Smart hint: costs one life, reveals the most useful letter
        if (input == "?") {
            if (hints_left == 0) {
                cout << "No hints left.\n";
                continue;
            }
            char h = smart_hint(secret, shown, guessed);
            if (h == '\0') {
                cout << "Nothing left to hint.\n";
                continue;
            }
            hints_left--;
            // A hint reveals a letter but also uses one mistake, as described in the prompt.
            wrong++;
            guessed[h - 'a'] = true;
            int n = reveal_char(secret, shown, h);
            cout << "Hint (costs 1 life): '" << h << "' fills " << n << " spot(s).\n";
            continue;
        }

        // Whole-word guess: all or nothing
        if (input.size() > 1) {
            if (!is_letter_word(input)) {
                cout << "Enter letters only.\n";
                continue;
            }
            if (input == secret) {
                shown = secret;
            } else {
                bool already_guessed = false;
                for (const string& word : incorrect_word_guesses) {
                    if (word == input) {
                        already_guessed = true;
                        break;
                    }
                }

                if (already_guessed) {
                    cout << "You already tried that word.\n";
                } else {
                    incorrect_word_guesses.push_back(input);
                    wrong++;
                    cout << "That's not the word.\n";
                }
            }
            continue;
        }

        // Single letter guess
        char letter = input[0];
        if (letter < 'a' || letter > 'z') {
            cout << "Letters only, please.\n";
            continue;
        }
        if (guessed[letter - 'a']) {
            cout << "You already guessed that.\n";
            continue;
        }

        guessed[letter - 'a'] = true;
        if (reveal_char(secret, shown, letter) > 0) {
            cout << "Good guess!\n";
        } else {
            wrong++;
            incorrect_guesses += letter;
            cout << "No '" << letter << "' in the word.\n";
        }
    }

    const int final_drawing_stage = wrong * max_drawing_stage / max_wrong;
    cout << "\n" << hang_tree[final_drawing_stage];
    display_incorrect_guesses(incorrect_guesses, incorrect_word_guesses);
    result.completed = true;
    result.won = shown == secret;
    result.mistakes = wrong;
    result.hints_used = 2 - hints_left;
    result.score = calculate_round_score(result);
    if (result.won)
        cout << "\nYou won! The word was '" << secret << "'.\n";
    else
        cout << "\nYou lost. The word was '" << secret << "'.\n";

    return result;
}

// Keeps asking until the player chooses y/n or input ends.
bool ask_to_play_again() {
    while (true) {
        cout << "Play again? (y/n): ";
        string answer;
        if (!getline(cin, answer))
            return false;
        if (answer == "y" || answer == "Y")
            return true;
        if (answer == "n" || answer == "N")
            return false;
        cout << "Please enter y or n.\n";
    }
}

// Runs multiple rounds while maintaining scores and win streaks for this session.
int main() {
    cout << "Welcome to Hangman!\n";
    int total_score = 0;
    int current_streak = 0;
    int best_streak = 0;
    while (true) {
        const RoundResult result = play_game();
        if (!result.completed)
            break;
        total_score += result.score;
        if (result.won) {
            current_streak++;
            if (current_streak > best_streak)
                best_streak = current_streak;
        } else {
            current_streak = 0;
        }
        display_scoreboard(result, total_score, current_streak, best_streak);
        if (!ask_to_play_again())
            break;
    }
    return 0;
}