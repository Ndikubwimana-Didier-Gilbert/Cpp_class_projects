#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif

namespace {

std::string workingDirectory()
{
    char path[4096];
#ifdef _WIN32
    return _getcwd(path, sizeof(path)) == nullptr
        ? std::string("(unable to determine)")
        : std::string(path);
#else
    return getcwd(path, sizeof(path)) == nullptr
        ? std::string("(unable to determine)")
        : std::string(path);
#endif
}

char directorySeparator()
{
#ifdef _WIN32
    return '\\';
#else
    return '/';
#endif
}

std::string sourceDirectory()
{
    const std::string sourcePath = __FILE__;
    const std::string::size_type separator =
        sourcePath.find_last_of("/\\");
    if (separator == std::string::npos) {
        return workingDirectory();
    }

    std::string directory = sourcePath.substr(0, separator);
    const bool absolutePath = sourcePath[0] == '/'
        || sourcePath[0] == '\\'
        || (sourcePath.size() > 2 && sourcePath[1] == ':'
            && (sourcePath[2] == '/' || sourcePath[2] == '\\'));
    if (absolutePath) {
        if (directory.size() == 2 && directory[1] == ':') {
            directory += directorySeparator();
        }
        return directory;
    }

    if (directory.empty()) {
        return workingDirectory();
    }
    return workingDirectory() + directorySeparator() + directory;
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

bool readFileName(const std::string& prompt, std::string& fileName)
{
    std::cout << prompt;
    if (!std::getline(std::cin, fileName)) {
        return false;
    }
    if (fileName.empty()
        || fileName.find('/') != std::string::npos
        || fileName.find('\\') != std::string::npos) {
        std::cout << "Enter a file name only; files are read beside main.cpp.\n";
        return false;
    }
    return true;
}

bool fileExists(const std::string& fileName)
{
    std::ifstream file(fileName.c_str(), std::ios::binary);
    return file.good();
}

bool readFile(const std::string& fileName, std::string& contents)
{
    std::ifstream input(fileName.c_str(), std::ios::binary);
    if (!input.is_open()) {
        std::cout << "Could not open input file: " << fileName
                  << "\nProgram source directory: " << sourceDirectory() << '\n';
        return false;
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();
    if (input.bad()) {
        std::cout << "Error while reading input file: " << fileName << '\n';
        return false;
    }
    contents = buffer.str();
    return true;
}

bool writeNewFile(const std::string& fileName, const std::string& contents)
{
    if (fileExists(fileName)) {
        std::cout << "Output already exists; it was left unchanged: "
                  << fileName << '\n';
        return false;
    }

    std::ofstream output(fileName.c_str(), std::ios::binary | std::ios::out);
    if (!output.is_open()) {
        std::cout << "Could not create output file: " << fileName << '\n';
        return false;
    }

    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    output.flush();
    if (!output) {
        output.close();
        std::remove(fileName.c_str());
        std::cout << "Error writing output file: " << fileName << '\n';
        return false;
    }
    output.close();
    if (!output) {
        std::remove(fileName.c_str());
        std::cout << "Error closing output file: " << fileName << '\n';
        return false;
    }
    return true;
}

std::string copyName(const std::string& inputName, bool decrypt)
{
    const std::string::size_type extension = inputName.find_last_of('.');
    std::string baseName = extension == std::string::npos || extension == 0
        ? inputName
        : inputName.substr(0, extension);
    const std::string fileExtension = extension == std::string::npos || extension == 0
        ? std::string()
        : inputName.substr(extension);

    if (decrypt) {
        const std::string encryptedMarker = "-enc";
        if (baseName.size() >= encryptedMarker.size()
            && baseName.compare(
                baseName.size() - encryptedMarker.size(),
                encryptedMarker.size(),
                encryptedMarker) == 0) {
            baseName.erase(baseName.size() - encryptedMarker.size());
        }
    }
    return baseName + (decrypt ? "-dec" : "-enc") + fileExtension;
}

bool processFile(bool decrypt)
{
    std::string inputName;
    if (!readFileName("Text file name: ", inputName)) {
        return static_cast<bool>(std::cin);
    }

    int shift;
    if (!readInteger("Shift amount (use the same amount to decrypt): ", shift)) {
        return static_cast<bool>(std::cin);
    }

    const std::string sourcePath =
        sourceDirectory() + directorySeparator() + inputName;
    std::string originalText;
    if (!readFile(sourcePath, originalText)) {
        return true;
    }

    const std::string outputName = copyName(inputName, decrypt);
    const std::string outputPath =
        sourceDirectory() + directorySeparator() + outputName;
    const std::string transformedText =
        transformText(originalText, shift, decrypt);
    if (writeNewFile(outputPath, transformedText)) {
        std::cout << (decrypt ? "Decrypted copy created: "
                              : "Encrypted copy created: ")
                  << outputName << "\nOriginal file preserved: "
                  << inputName << '\n';
    }
    return true;
}

}  // namespace

int main()
{
    std::cout << "\n+------------------------------------------------------+\n"
              << "|              CAESAR CIPHER FILE TOOL                |\n"
              << "+------------------------------------------------------+\n"
              << "| Reads and writes files beside main.cpp.              |\n"
              << "| Originals are preserved; existing outputs are kept.  |\n"
              << "| For learning only - not secure encryption.           |\n"
              << "+------------------------------------------------------+\n"
              << "Program source directory: " << sourceDirectory() << '\n';

    while (true) {
        std::cout << "\n+-------------------- MAIN MENU -----------------------+\n"
                  << "| ENCRYPT                                              |\n"
                  << "|  1. Create a -enc copy of a text file                |\n"
                  << "| DECRYPT                                              |\n"
                  << "|  2. Create a -dec copy of an encrypted file          |\n"
                  << "|  0. Exit                                             |\n"
                  << "+------------------------------------------------------+\n";

        int choice;
        if (!readInteger("  Select an option: ", choice)) {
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
            std::cout << "[!] Choose 1, 2, or 0.\n";
            continue;
        }
        if (!processFile(choice == 2) && !std::cin) {
            std::cout << '\n';
            return 0;
        }
    }
}
