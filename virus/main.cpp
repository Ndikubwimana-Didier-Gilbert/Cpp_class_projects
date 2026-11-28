#include <algorithm>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

enum class CipherMethod {
    Caesar,
    Affine,
    Substitution,
    Vigenere,
    Transposition
};

const std::string& alphabet()
{
    static const std::string letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    return letters;
}

const std::string& substitutionAlphabet()
{
    static const std::string shuffled = "QWERTYUIOPASDFGHJKLZXCVBNM";
    return shuffled;
}

const std::string& vigenereKey()
{
    static const std::string key = "LEMON";
    return key;
}

const char* methodName(CipherMethod method)
{
    switch (method) {
    case CipherMethod::Caesar:
        return "Caesar";
    case CipherMethod::Affine:
        return "Affine";
    case CipherMethod::Substitution:
        return "Substitution";
    case CipherMethod::Vigenere:
        return "Vigenere";
    case CipherMethod::Transposition:
        return "Block transposition";
    }
    return "Unknown";
}

bool isAsciiLetter(char character)
{
    return (character >= 'A' && character <= 'Z')
        || (character >= 'a' && character <= 'z');
}

char shiftLetter(char character, int shift)
{
    if (character >= 'A' && character <= 'Z') {
        const int position = character - 'A';
        return static_cast<char>('A' + (position + shift + 26) % 26);
    }
    if (character >= 'a' && character <= 'z') {
        const int position = character - 'a';
        return static_cast<char>('a' + (position + shift + 26) % 26);
    }
    return character;
}

std::string applyCaesar(const std::string& text, bool decrypt)
{
    // Shift ASCII letters by three places; decryption applies the inverse shift.
    const int shift = decrypt ? -3 : 3;
    std::string result = text;
    for (char& character : result) {
        character = shiftLetter(character, shift);
    }
    return result;
}

int positiveModulo(int value, int modulus)
{
    const int remainder = value % modulus;
    return remainder < 0 ? remainder + modulus : remainder;
}

char applyAffineToLetter(char character, bool decrypt)
{
    // Use E(x)=(5x+8) mod 26; 21 is the inverse of 5 modulo 26.
    const char base = character >= 'A' && character <= 'Z' ? 'A' : 'a';
    const int position = character - base;
    if (decrypt) {
        const int decoded = 21 * positiveModulo(position - 8, 26) % 26;
        return static_cast<char>(base + decoded);
    }
    return static_cast<char>(base + (5 * position + 8) % 26);
}

std::string applyAffine(const std::string& text, bool decrypt)
{
    std::string result = text;
    for (char& character : result) {
        if (isAsciiLetter(character)) {
            character = applyAffineToLetter(character, decrypt);
        }
    }
    return result;
}

std::string applySubstitution(const std::string& text, bool decrypt)
{
    // Map letters through one fixed alphabet permutation, reversing it to decrypt.
    const std::string& plain = alphabet();
    const std::string& cipher = substitutionAlphabet();
    std::string result = text;
    for (char& character : result) {
        if (!isAsciiLetter(character)) {
            continue;
        }

        const bool lowercase = character >= 'a' && character <= 'z';
        const char upper = lowercase
            ? static_cast<char>(character - 'a' + 'A')
            : character;
        const std::size_t position = decrypt
            ? cipher.find(upper)
            : plain.find(upper);
        char transformed = decrypt ? plain[position] : cipher[position];
        if (lowercase) {
            transformed = static_cast<char>(transformed - 'A' + 'a');
        }
        character = transformed;
    }
    return result;
}

std::string applyVigenere(const std::string& text, bool decrypt)
{
    // Apply the repeating LEMON key to letters only; punctuation does not advance it.
    const std::string& key = vigenereKey();
    std::string result = text;
    std::size_t keyPosition = 0;
    for (char& character : result) {
        if (!isAsciiLetter(character)) {
            continue;
        }

        int shift = key[keyPosition % key.size()] - 'A';
        if (decrypt) {
            shift = -shift;
        }
        character = shiftLetter(character, shift);
        ++keyPosition;
    }
    return result;
}

std::string applyTransposition(const std::string& text)
{
    // Reverse each four-character block; the same operation decrypts it.
    const std::size_t blockSize = 4;
    std::string result = text;
    for (std::size_t start = 0; start < result.size(); start += blockSize) {
        const std::size_t end = std::min(start + blockSize, result.size());
        std::reverse(result.begin() + start, result.begin() + end);
    }
    return result;
}

std::string applyCipher(
    const std::string& text,
    CipherMethod method,
    bool decrypt)
{
    switch (method) {
    case CipherMethod::Caesar:
        return applyCaesar(text, decrypt);
    case CipherMethod::Affine:
        return applyAffine(text, decrypt);
    case CipherMethod::Substitution:
        return applySubstitution(text, decrypt);
    case CipherMethod::Vigenere:
        return applyVigenere(text, decrypt);
    case CipherMethod::Transposition:
        return applyTransposition(text);
    }
    return text;
}

bool isAsciiText(const std::string& text)
{
    for (unsigned char character : text) {
        if (character > 127) {
            return false;
        }
    }
    return true;
}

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
    std::cout << "[!] Please enter a whole number.\n";
    return false;
}

void displayMenu()
{
    std::cout << "\n+------------------------------------------------------+\n"
              << "|        CLASSICAL CIPHER ROUTE DEMONSTRATION          |\n"
              << "+------------------------------------------------------+\n"
              << "|  1. Enter text, encrypt, and test the round trip     |\n"
              << "|  0. Exit                                             |\n"
              << "+------------------------------------------------------+\n"
              << "| The program works in memory and does not use files. |\n"
              << "+------------------------------------------------------+\n";
}

void demonstrateRoute(const std::string& original)
{
    // Shuffle all five methods once, then undo them in the opposite order.
    std::vector<CipherMethod> route;
    route.push_back(CipherMethod::Caesar);
    route.push_back(CipherMethod::Affine);
    route.push_back(CipherMethod::Substitution);
    route.push_back(CipherMethod::Vigenere);
    route.push_back(CipherMethod::Transposition);

    std::random_device randomDevice;
    std::mt19937 generator(randomDevice());
    std::shuffle(route.begin(), route.end(), generator);

    std::cout << "\nEncryption route: ";
    std::string encrypted = original;
    for (std::size_t index = 0; index < route.size(); ++index) {
        if (index != 0) {
            std::cout << " -> ";
        }
        std::cout << methodName(route[index]);
        encrypted = applyCipher(encrypted, route[index], false);
    }

    std::cout << "\nEncrypted message: ";
    if (encrypted.empty()) {
        std::cout << "(empty)";
    } else {
        std::cout << encrypted;
    }
    std::cout << "\nDecryption route: ";

    std::string decrypted = encrypted;
    for (std::vector<CipherMethod>::const_reverse_iterator method =
             route.rbegin();
         method != route.rend(); ++method) {
        if (method != route.rbegin()) {
            std::cout << " -> ";
        }
        std::cout << methodName(*method);
        decrypted = applyCipher(decrypted, *method, true);
    }

    std::cout << "\nDecrypted message: ";
    if (decrypted.empty()) {
        std::cout << "(empty)";
    } else {
        std::cout << decrypted;
    }
    if (decrypted == original) {
        std::cout << "\n[PASS] Decrypted text matches the original.\n";
    } else {
        std::cout << "\n[FAIL] Decrypted text does not match the original.\n";
    }
}

}  // namespace

int main()
{
    std::cout << "+------------------------------------------------------+\n"
              << "| This is an educational ASCII cipher demonstration. |\n"
              << "| It is not secure encryption and does not use files. |\n"
              << "+------------------------------------------------------+\n";

    while (true) {
        displayMenu();
        int choice;
        if (!readInteger("Select an option: ", choice)) {
            if (!std::cin) {
                std::cout << '\n';
                return 0;
            }
            continue;
        }
        if (choice == 0) {
            return 0;
        }
        if (choice != 1) {
            std::cout << "[!] Choose 1 or 0.\n";
            continue;
        }

        std::string original;
        std::cout << "Enter ASCII text: ";
        if (!std::getline(std::cin, original)) {
            std::cout << '\n';
            return 0;
        }
        if (!isAsciiText(original)) {
            std::cout << "[!] Please use ASCII characters for this demonstration.\n";
            continue;
        }
        demonstrateRoute(original);
    }
}
