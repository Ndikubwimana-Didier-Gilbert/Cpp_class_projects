#include <iostream>
#include <sstream>
#include <string>

namespace {

bool readInteger(const std::string& prompt, int& value)
{
    std::string line;
    std::cout << prompt;
    if (!std::getline(std::cin, line)) {
        return false;
    }

    std::istringstream input(line);
    input >> value;
    if (input && (input >> std::ws).eof()) {
        return true;
    }
    std::cout << "Please enter a whole number.\n";
    return false;
}

std::string transformText(const std::string& text, int shift, bool decrypt)
{
    int normalizedShift = shift % 26;
    if (normalizedShift < 0) {
        normalizedShift += 26;
    }
    if (decrypt) {
        normalizedShift = (26 - normalizedShift) % 26;
    }

    std::string result = text;
    for (char& character : result) {
        if (character >= 'A' && character <= 'Z') {
            const int letter = character - 'A';
            character = static_cast<char>('A' + (letter + normalizedShift) % 26);
        } else if (character >= 'a' && character <= 'z') {
            const int letter = character - 'a';
            character = static_cast<char>('a' + (letter + normalizedShift) % 26);
        }
    }
    return result;
}

}  // namespace

int main()
{
    std::cout << "Caesar Cipher Learning Demo\n"
              << "This demo transforms text in memory; it does not read or write files.\n";

    while (true) {
        std::cout << "\n1. Encrypt text\n"
                  << "2. Decrypt text\n"
                  << "0. Exit\n";

        int choice;
        if (!readInteger("Choose an option: ", choice)) {
            if (!std::cin) {
                std::cout << '\n';
                return 0;
            }
            continue;
        }
        if (choice == 0) {
            return 0;
        }
        if (choice != 1 && choice != 2) {
            std::cout << "Choose 1, 2, or 0.\n";
            continue;
        }

        std::string text;
        std::cout << "Enter text: ";
        if (!std::getline(std::cin, text)) {
            std::cout << '\n';
            return 0;
        }

        int shift;
        if (!readInteger("Enter shift amount: ", shift)) {
            if (!std::cin) {
                std::cout << '\n';
                return 0;
            }
            continue;
        }

        std::cout << "Result: " << transformText(text, shift, choice == 2) << '\n'
                  << "Note: Caesar cipher is for learning only, not secure encryption.\n";
    }
}
