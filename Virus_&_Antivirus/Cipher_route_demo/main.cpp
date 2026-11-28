#include <algorithm>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

// In-memory console demonstration of reversible classical ciphers.
// This program deliberately has no file input or output.

namespace {

// The complete set of transformations applied once in a shuffled route.
enum class CipherMethod {
    Caesar,
    Affine,
    Substitution,
    Vigenere,
    Transposition,
    Hill,
    Playfair,
    OneTimePad,
    RailFence
};

// Return the letter alphabet used by substitution and other letter ciphers.
const std::string& alphabet()
{
    static const std::string letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    return letters;
}

// Fixed permutation used by this demonstration's monoalphabetic substitution.
const std::string& substitutionAlphabet()
{
    static const std::string shuffled = "QWERTYUIOPASDFGHJKLZXCVBNM";
    return shuffled;
}

// Fixed repeating key used by the Vigenere demonstration.
const std::string& vigenereKey()
{
    static const std::string key = "LEMON";
    return key;
}

// Return the label shown for a cipher in the encryption/decryption route.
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
    case CipherMethod::Hill:
        return "Hill";
    case CipherMethod::Playfair:
        return "Playfair";
    case CipherMethod::OneTimePad:
        return "One-time pad (demo)";
    case CipherMethod::RailFence:
        return "Rail Fence";
    }
    return "Unknown";
}

// Recognize ASCII English letters without locale-dependent character rules.
bool isAsciiLetter(char character)
{
    return (character >= 'A' && character <= 'Z')
        || (character >= 'a' && character <= 'z');
}

// Shift one ASCII letter while leaving punctuation and other bytes unchanged.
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

// Apply the fixed three-position Caesar shift or its inverse.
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

// Normalize a possibly negative remainder into the range [0, modulus).
int positiveModulo(int value, int modulus)
{
    const int remainder = value % modulus;
    return remainder < 0 ? remainder + modulus : remainder;
}

// Apply the fixed affine mapping to one letter in either direction.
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

// Apply the affine transformation to letters and preserve other characters.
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

// Apply or reverse the fixed monoalphabetic substitution.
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

// Apply the fixed repeating Vigenere key to letters only.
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

// Reverse each four-character block; the same operation decrypts it.
std::string applyTransposition(const std::string& text)
{
    const std::size_t blockSize = 4;
    std::string result = text;
    for (std::size_t start = 0; start < result.size(); start += blockSize) {
        const std::size_t end = std::min(start + blockSize, result.size());
        std::reverse(result.begin() + start, result.begin() + end);
    }
    return result;
}

// Transform adjacent letter pairs with a fixed invertible 2x2 matrix modulo 26.
std::string applyHill(const std::string& text, bool decrypt)
{
    // Use [[3,3],[2,5]] modulo 26; its determinant 9 has inverse 3 modulo 26.
    // The inverse matrix is [[15,17],[20,9]] modulo 26.
    std::string result = text;
    std::vector<std::size_t> letterPositions;
    for (std::size_t index = 0; index < result.size(); ++index) {
        if (isAsciiLetter(result[index])) {
            letterPositions.push_back(index);
        }
    }

    for (std::size_t index = 0; index + 1 < letterPositions.size(); index += 2) {
        const std::size_t firstPosition = letterPositions[index];
        const std::size_t secondPosition = letterPositions[index + 1];
        const char firstCharacter = result[firstPosition];
        const char secondCharacter = result[secondPosition];
        const char firstBase =
            firstCharacter >= 'A' && firstCharacter <= 'Z' ? 'A' : 'a';
        const char secondBase =
            secondCharacter >= 'A' && secondCharacter <= 'Z' ? 'A' : 'a';
        const int first = firstCharacter - firstBase;
        const int second = secondCharacter - secondBase;
        int transformedFirst;
        int transformedSecond;
        if (decrypt) {
            transformedFirst = positiveModulo(15 * first + 17 * second, 26);
            transformedSecond = positiveModulo(20 * first + 9 * second, 26);
        } else {
            transformedFirst = (3 * first + 3 * second) % 26;
            transformedSecond = (2 * first + 5 * second) % 26;
        }
        result[firstPosition] =
            static_cast<char>(firstBase + transformedFirst);
        result[secondPosition] =
            static_cast<char>(secondBase + transformedSecond);
    }
    return result;
}

// Build the keyed 5x5 Playfair alphabet once for reuse.
const std::string& playfairSquare()
{
    static std::string square;
    if (square.empty()) {
        // Use the classic keyed 5x5 alphabet; J is left unchanged to avoid lossy I/J merging.
        const std::string key = "MONARCHY";
        const std::string symbols = "ABCDEFGHIKLMNOPQRSTUVWXYZ";
        for (char character : key + symbols) {
            if (character != 'J' && square.find(character) == std::string::npos) {
                square += character;
            }
        }
    }
    return square;
}

// Check whether a character participates in this reversible Playfair variant.
bool isPlayfairLetter(char character)
{
    return isAsciiLetter(character) && character != 'J' && character != 'j';
}

// Transform one Playfair digraph character using the other character's position.
char applyPlayfairSymbol(
    char character,
    char other,
    bool decrypt)
{
    const std::string& square = playfairSquare();
    const char upper = character >= 'a' && character <= 'z'
        ? static_cast<char>(character - 'a' + 'A')
        : character;
    const char otherUpper = other >= 'a' && other <= 'z'
        ? static_cast<char>(other - 'a' + 'A')
        : other;
    const std::size_t position = square.find(upper);
    const std::size_t otherPosition = square.find(otherUpper);
    const int row = static_cast<int>(position / 5);
    const int column = static_cast<int>(position % 5);
    const int otherRow = static_cast<int>(otherPosition / 5);
    const int otherColumn = static_cast<int>(otherPosition % 5);
    const int direction = decrypt ? -1 : 1;
    int transformedRow = row;
    int transformedColumn = column;

    if (row == otherRow) {
        transformedColumn = (column + direction + 5) % 5;
    } else if (column == otherColumn) {
        transformedRow = (row + direction + 5) % 5;
    } else {
        transformedColumn = otherColumn;
    }

    char transformed =
        square[static_cast<std::size_t>(transformedRow * 5 + transformedColumn)];
    if (character >= 'a' && character <= 'z') {
        transformed = static_cast<char>(transformed - 'A' + 'a');
    }
    return transformed;
}

// Apply Playfair to adjacent eligible letters; punctuation and J remain unchanged.
std::string applyPlayfair(const std::string& text, bool decrypt)
{
    std::string result = text;
    std::vector<std::size_t> positions;
    for (std::size_t index = 0; index < result.size(); ++index) {
        if (isPlayfairLetter(result[index])) {
            positions.push_back(index);
        }
    }
    for (std::size_t index = 0; index + 1 < positions.size(); index += 2) {
        const std::size_t first = positions[index];
        const std::size_t second = positions[index + 1];
        const char firstCharacter = result[first];
        const char secondCharacter = result[second];
        result[first] = applyPlayfairSymbol(
            firstCharacter, secondCharacter, decrypt);
        result[second] = applyPlayfairSymbol(
            secondCharacter, firstCharacter, decrypt);
    }
    return result;
}

// Apply or reverse the demonstration's additive pad modulo 128.
std::string applyOneTimePad(
    const std::string& text,
    const std::string& pad,
    bool decrypt)
{
    // Treat each ASCII byte as a number modulo 128; the key is kept only in memory.
    std::string result = text;
    for (std::size_t index = 0; index < result.size(); ++index) {
        const int value = static_cast<unsigned char>(result[index]);
        const int key = static_cast<unsigned char>(pad[index]);
        const int transformed = decrypt
            ? (value - key + 128) % 128
            : (value + key) % 128;
        result[index] = static_cast<char>(transformed);
    }
    return result;
}

// Generate and retain one pad value per input byte for the current run only.
std::string createOneTimePad(std::size_t length, std::mt19937& generator)
{
    // This standard-library PRNG is for demonstration, not cryptographic security.
    std::uniform_int_distribution<int> byteValue(0, 127);
    std::string pad(length, '\0');
    for (char& keyByte : pad) {
        keyByte = static_cast<char>(byteValue(generator));
    }
    return pad;
}

// Apply or reverse the three-rail zigzag transposition.
std::string applyRailFence(const std::string& text, bool decrypt)
{
    // A three-rail zigzag is a positional permutation, so decryption rebuilds
    // the same rail pattern and reads the characters back along it.
    const std::size_t railCount = 3;
    if (text.size() < 2) {
        return text;
    }

    std::vector<std::size_t> railForPosition(text.size());
    std::size_t rail = 0;
    int direction = 1;
    for (std::size_t index = 0; index < text.size(); ++index) {
        railForPosition[index] = rail;
        if (rail == 0) {
            direction = 1;
        } else if (rail == railCount - 1) {
            direction = -1;
        }
        rail = static_cast<std::size_t>(
            static_cast<int>(rail) + direction);
    }

    if (!decrypt) {
        std::vector<std::string> rails(railCount);
        for (std::size_t index = 0; index < text.size(); ++index) {
            rails[railForPosition[index]] += text[index];
        }
        std::string result;
        for (const std::string& line : rails) {
            result += line;
        }
        return result;
    }

    std::vector<std::size_t> railLengths(railCount, 0);
    for (std::size_t positionRail : railForPosition) {
        ++railLengths[positionRail];
    }
    std::vector<std::string> rails(railCount);
    std::size_t offset = 0;
    for (std::size_t currentRail = 0; currentRail < railCount; ++currentRail) {
        rails[currentRail] = text.substr(offset, railLengths[currentRail]);
        offset += railLengths[currentRail];
    }

    std::vector<std::size_t> railOffsets(railCount, 0);
    std::string result;
    result.reserve(text.size());
    for (std::size_t positionRail : railForPosition) {
        result += rails[positionRail][railOffsets[positionRail]++];
    }
    return result;
}

// Print the ciphertext while rendering control characters as visible escapes.
void displayEscaped(const std::string& text)
{
    static const char hex[] = "0123456789ABCDEF";
    for (unsigned char character : text) {
        if (character >= 32 && character <= 126 && character != '\\') {
            std::cout << static_cast<char>(character);
        } else if (character == '\\') {
            std::cout << "\\\\";
        } else if (character == '\n') {
            std::cout << "\\n";
        } else if (character == '\r') {
            std::cout << "\\r";
        } else if (character == '\t') {
            std::cout << "\\t";
        } else {
            std::cout << "\\x" << hex[character >> 4] << hex[character & 15];
        }
    }
}

// Dispatch one route step to its matching encryption/decryption implementation.
std::string applyCipher(
    const std::string& text,
    CipherMethod method,
    bool decrypt,
    const std::string& pad)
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
    case CipherMethod::Hill:
        return applyHill(text, decrypt);
    case CipherMethod::Playfair:
        return applyPlayfair(text, decrypt);
    case CipherMethod::OneTimePad:
        return applyOneTimePad(text, pad, decrypt);
    case CipherMethod::RailFence:
        return applyRailFence(text, decrypt);
    }
    return text;
}

// Reject non-ASCII input so each cipher operates on the documented character set.
bool isAsciiText(const std::string& text)
{
    for (unsigned char character : text) {
        if (character > 127) {
            return false;
        }
    }
    return true;
}

// Read one whole-number menu choice, rejecting trailing non-numeric text.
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

// Display the options and remind users that the demo never accesses files.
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

// Randomize all methods, display the route, then reverse it and compare results.
void demonstrateRoute(const std::string& original)
{
    std::vector<CipherMethod> route;
    route.push_back(CipherMethod::Caesar);
    route.push_back(CipherMethod::Affine);
    route.push_back(CipherMethod::Substitution);
    route.push_back(CipherMethod::Vigenere);
    route.push_back(CipherMethod::Transposition);
    route.push_back(CipherMethod::Hill);
    route.push_back(CipherMethod::Playfair);
    route.push_back(CipherMethod::OneTimePad);
    route.push_back(CipherMethod::RailFence);

    std::random_device randomDevice;
    std::mt19937 generator(randomDevice());
    std::shuffle(route.begin(), route.end(), generator);

    std::cout << "\nEncryption route: ";
    std::string encrypted = original;
    std::string oneTimePad;
    for (std::size_t index = 0; index < route.size(); ++index) {
        if (index != 0) {
            std::cout << " -> ";
        }
        std::cout << methodName(route[index]);
        if (route[index] == CipherMethod::OneTimePad) {
            oneTimePad = createOneTimePad(encrypted.size(), generator);
        }
        encrypted = applyCipher(encrypted, route[index], false, oneTimePad);
    }

    std::cout << "\nEncrypted message: ";
    if (encrypted.empty()) {
        std::cout << "(empty)";
    } else {
        displayEscaped(encrypted);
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
        decrypted = applyCipher(decrypted, *method, true, oneTimePad);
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

// Repeat the menu until the user exits or closes standard input.
int main()
{
    std::cout << "+------------------------------------------------------+\n"
              << "| This is an educational ASCII cipher demonstration. |\n"
              << "| No files are used; the random pad is not secure.    |\n"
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
