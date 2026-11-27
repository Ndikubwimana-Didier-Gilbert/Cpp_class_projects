#include <iostream>
#include <string>
#include <random>
#include <sstream>
#include <vector>
using namespace std;
// Hangman Game

int getRandomInt(int max) {
    // Seeded only once when the function is first called
    static std::random_device rd;
    static std::mt19937 gen(rd());

    std::uniform_int_distribution<int> distrib(0, max);
    return distrib(gen);
}

// Your original search function, now using cout instead of printf
void find_char(const char *arr[], int n, char target) {
    bool found = false;
    for (int i = 0; i < n; i++) {
        for (int j = 0; arr[i][j] != '\0'; j++) {
            if (arr[i][j] == target) {
                cout << "Found '" << target << "' at string[" << i << "], index " << j << "\n";
                found = true;
            }
        }
    }
    if (!found) cout << "'" << target << "' not found\n";
}

// Scans the secret word and reveals every matching hidden letter.
// Returns how many spots were revealed.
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

// Converts a string to lowercase.
string to_lower(string s) {
    for (char &character : s) {
        if (character >= 'A' && character <= 'Z')
            character = character - 'A' + 'a';
    }
    return s;
}

bool is_letter_word(const string &word) {
    if (word.empty())
        return false;
    for (char character : word) {
        if (character < 'a' || character > 'z')
            return false;
    }
    return true;
}

// Smart hint: the unguessed letter that appears most often in the hidden spots.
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

int main() {
    const char *categories[] = {"Countries", "Animals", "Fruits"};
    const int num_categories = 3;

    cout << "Letter 'i' in category names:\n";
    find_char(categories, num_categories, 'i');

    string countries[] = {"scotland", "denmark", "portugal", "ethiopia", "botswana","ghana","rwanda"};
    string animals[]   = {"elephant", "zebra", "goat", "hen", "cheetah"};
    string fruits[]    = {"mango", "orange", "apple", "maracuja", "avocado","pineapple"};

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
        "|     |       \n"
        "|     o       \n"
        "|             \n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |       \n"
        "|     o       \n"
        "|     |       \n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |       \n"
        "|     o       \n"
        "|    /|       \n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |       \n"
        "|     o       \n"
        "|    /|\\     \n"
        "|             \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |       \n"
        "|     o       \n"
        "|    /|\\     \n"
        "|    /        \n"
        "|             \n"
        "****************************\n",
        "--------------\n"
        "|     |       \n"
        "|     o       \n"
        "|    /|\\     \n"
        "|    / \\     \n"
        "|             \n"
        "****************************\n"
    };

    cout << "\n=== HANGMAN ===\n";
    cout << "1. Countries\n2. Animals\n3. Fruits\n";
    int option;
    if (!read_category_choice(num_categories, option)) {
        cout << "\nNo category selected. Exiting the game.\n";
        return 0;
    }

    // Simple "random" pick: use the number of characters typed in the category choice
    // combined with a fixed starting value. Each category has its own list.
    int pick_number = 3;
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
    bool guessed[26];
    for (int c = 0; c < 26; c++)
        guessed[c] = false;

    int wrong = 0;
    const int max_wrong = 7;
    int hints_left = 2;
    string incorrect_guesses;
    vector<string> incorrect_word_guesses;

    while (wrong < max_wrong && shown.find('_') != string::npos) {
        cout << "\n" << hang_tree[wrong];
        cout << "\nWord: ";
        for (int k = 0; k < (int)shown.size(); k++)
            cout << shown[k] << ' ';

        cout << "\nLives: " << (max_wrong - wrong) << " | Hints: " << hints_left;
        cout << '\n';
        display_incorrect_guesses(incorrect_guesses, incorrect_word_guesses);

        cout << "Guess a letter, the whole word, or '?' for a smart hint: ";
        string input;
        if (!(cin >> input)) {
            cout << "\nInput ended. Exiting the game.\n";
            return 0;
        }
        input = to_lower(input);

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

    cout << "\n" << hang_tree[wrong];
    display_incorrect_guesses(incorrect_guesses, incorrect_word_guesses);
    if (shown == secret)
        cout << "\nYou won! The word was '" << secret << "'.\n";
    else
        cout << "\nYou lost. The word was '" << secret << "'.\n";

    return 0;
}