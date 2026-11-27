#include "LibraryStorage.h"

#include "Library.h"

#include <cerrno>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

namespace {

std::string encode(const std::string& value)
{
    // Escape record separators and line breaks while leaving ordinary text readable.
    static const char digits[] = "0123456789ABCDEF";
    std::string encoded;
    for (unsigned char character : value) {
        if (character == '%' || character == '|' || character == '\n'
            || character == '\r') {
            encoded += '%';
            encoded += digits[character >> 4];
            encoded += digits[character & 15];
        } else {
            encoded += static_cast<char>(character);
        }
    }
    return encoded;
}

int hexValue(char character)
{
    if (character >= '0' && character <= '9') {
        return character - '0';
    }
    if (character >= 'A' && character <= 'F') {
        return character - 'A' + 10;
    }
    if (character >= 'a' && character <= 'f') {
        return character - 'a' + 10;
    }
    return -1;
}

bool decode(const std::string& value, std::string& decoded)
{
    decoded.clear();
    for (std::size_t index = 0; index < value.size(); ++index) {
        if (value[index] != '%') {
            decoded += value[index];
            continue;
        }
        if (index + 2 >= value.size()) {
            return false;
        }
        const int high = hexValue(value[index + 1]);
        const int low = hexValue(value[index + 2]);
        if (high < 0 || low < 0) {
            return false;
        }
        decoded += static_cast<char>(high * 16 + low);
        index += 2;
    }
    return true;
}

std::vector<std::string> split(const std::string& line)
{
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        const std::size_t separator = line.find('|', start);
        fields.push_back(line.substr(
            start,
            separator == std::string::npos ? separator : separator - start));
        if (separator == std::string::npos) {
            return fields;
        }
        start = separator + 1;
    }
}

bool integer(const std::string& text, int& value)
{
    std::istringstream input(text);
    input >> value;
    return input && input.peek() == std::char_traits<char>::eof();
}

bool decodeField(
    const std::vector<std::string>& fields,
    std::size_t index,
    std::string& value)
{
    return index < fields.size() && decode(fields[index], value);
}

bool validDate(int day, int month, int year)
{
    return year > 0 && month >= 1 && month <= 12 && day >= 1 && day <= 31;
}

const Book* findBook(const Library& library, const std::string& isbn)
{
    for (const Book& book : library.books()) {
        if (book.isbn() == isbn) {
            return &book;
        }
    }
    return nullptr;
}

const Patron* findPatron(const Library& library, const std::string& cardNumber)
{
    for (const Patron& patron : library.patrons()) {
        if (patron.cardNumber() == cardNumber) {
            return &patron;
        }
    }
    return nullptr;
}

}  // namespace

bool LibraryStorage::load(
    const std::string& fileName,
    Library& library,
    std::ostream& messages)
{
    errno = 0;
    std::ifstream input(fileName.c_str());
    if (!input.is_open()) {
        if (errno == ENOENT) {
            messages << "[INFO] No saved data found; starting with an empty library.\n";
            return true;
        }
        messages << "[ERROR] Unable to open data file: " << fileName << ".\n";
        return false;
    }

    std::string line;
    if (!std::getline(input, line) || line != "LIBRARY_DATA_V1") {
        messages << "[ERROR] Invalid library data file header.\n";
        return false;
    }

    // Parse into temporary state so a malformed file cannot partially replace library.
    Library restored;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        if (line.empty()) {
            continue;
        }

        const std::vector<std::string> fields = split(line);
        int first = 0;
        int second = 0;
        int third = 0;
        int fourth = 0;
        int fifth = 0;
        std::string firstText;
        std::string secondText;
        std::string thirdText;
        bool valid = false;

        if (fields[0] == "BOOK" && fields.size() == 7
            && decodeField(fields, 1, firstText)
            && decodeField(fields, 2, secondText)
            && decodeField(fields, 3, thirdText)
            && integer(fields[4], first)
            && integer(fields[5], second)
            && integer(fields[6], third)
            && second >= 0 && second <= 4 && (third == 0 || third == 1)) {
            Book book(firstText, secondText, thirdText, first,
                      static_cast<Genre>(second));
            if (third == 1) {
                book.checkOut();
            }
            valid = restored.addBook(book);
        } else if (fields[0] == "PATRON" && fields.size() == 4
                   && decodeField(fields, 1, firstText)
                   && decodeField(fields, 2, secondText)
                   && integer(fields[3], first) && first >= 0) {
            Patron patron(firstText, secondText);
            patron.setOwedFees(first);
            valid = restored.addPatron(patron);
        } else if (fields[0] == "TRANSACTION" && fields.size() == 10
                   && decodeField(fields, 1, firstText)
                   && decodeField(fields, 2, secondText)
                   && integer(fields[3], first)
                   && integer(fields[4], second)
                   && integer(fields[5], third)
                   && integer(fields[6], fourth)
                   && integer(fields[7], fifth)) {
            int dueMonth = 0;
            int dueYear = 0;
            if (integer(fields[8], dueMonth)
                && integer(fields[9], dueYear)
                && (first == 0 || first == 1)
                && validDate(second, third, fourth)
                && validDate(fifth, dueMonth, dueYear)) {
                const Book* book = findBook(restored, firstText);
                const Patron* patron = findPatron(restored, secondText);
                if (book != nullptr && patron != nullptr) {
                    Book transactionBook(*book);
                    const Activity activity = first == 0
                        ? Activity::CheckOut : Activity::CheckIn;
                    if (activity == Activity::CheckOut && !transactionBook.isCheckedOut()) {
                        transactionBook.checkOut();
                    } else if (activity == Activity::CheckIn
                               && transactionBook.isCheckedOut()) {
                        transactionBook.checkIn();
                    }
                    restored.transactions_.push_back(Transaction(
                        transactionBook,
                        *patron,
                        activity,
                        Date(second, third, fourth),
                        Date(fifth, dueMonth, dueYear)));
                    valid = true;
                }
            }
        } else if (fields[0] == "RESERVATION" && fields.size() == 3
                   && decodeField(fields, 1, firstText)
                   && decodeField(fields, 2, secondText)) {
            if (findBook(restored, firstText) != nullptr
                && findPatron(restored, secondText) != nullptr) {
                restored.reservations_[firstText].push_back(secondText);
                valid = true;
            }
        } else if (fields[0] == "CHALLENGE" && fields.size() == 4
                   && decodeField(fields, 1, firstText)
                   && integer(fields[2], first)
                   && integer(fields[3], second)
                   && first > 0 && second >= 0
                   && findPatron(restored, firstText) != nullptr
                   && restored.readingChallenges_.find(firstText)
                       == restored.readingChallenges_.end()) {
            ReadingChallenge challenge(first);
            challenge.booksCompleted = second;
            restored.readingChallenges_[firstText] = challenge;
            valid = true;
        }

        if (!valid) {
            messages << "[ERROR] Invalid library data at line " << lineNumber
                     << "; no saved data was loaded.\n";
            return false;
        }
    }
    if (input.bad()) {
        messages << "[ERROR] Could not read data file: " << fileName << ".\n";
        return false;
    }

    library = restored;
    messages << "[OK] Library data loaded from " << fileName << ".\n";
    return true;
}

bool LibraryStorage::save(
    const std::string& fileName,
    const Library& library,
    std::ostream& messages)
{
    const std::string temporaryFile = fileName + ".tmp";
    std::ofstream output(temporaryFile.c_str(), std::ios::trunc);
    if (!output.is_open()) {
        messages << "[ERROR] Unable to write data file: " << temporaryFile << ".\n";
        return false;
    }

    output << "LIBRARY_DATA_V1\n";
    for (const Book& book : library.books_) {
        output << "BOOK|" << encode(book.isbn()) << '|'
               << encode(book.title()) << '|' << encode(book.author()) << '|'
               << book.copyrightYear() << '|'
               << static_cast<int>(book.genre()) << '|'
               << (book.isCheckedOut() ? 1 : 0) << '\n';
    }
    for (const Patron& patron : library.patrons_) {
        output << "PATRON|" << encode(patron.userName()) << '|'
               << encode(patron.cardNumber()) << '|'
               << patron.owedFees() << '\n';
    }
    for (const Transaction& transaction : library.transactions_) {
        output << "TRANSACTION|" << encode(transaction.book().isbn()) << '|'
               << encode(transaction.patron().cardNumber()) << '|'
               << (transaction.activity() == Activity::CheckOut ? 0 : 1) << '|'
               << transaction.date().day << '|' << transaction.date().month << '|'
               << transaction.date().year << '|' << transaction.dueDate().day << '|'
               << transaction.dueDate().month << '|' << transaction.dueDate().year
               << '\n';
    }
    for (const auto& entry : library.reservations_) {
        for (const std::string& cardNumber : entry.second) {
            output << "RESERVATION|" << encode(entry.first) << '|'
                   << encode(cardNumber) << '\n';
        }
    }
    for (const auto& entry : library.readingChallenges_) {
        output << "CHALLENGE|" << encode(entry.first) << '|'
               << entry.second.bookGoal << '|'
               << entry.second.booksCompleted << '\n';
    }

    output.flush();
    if (!output) {
        output.close();
        std::remove(temporaryFile.c_str());
        messages << "[ERROR] Error writing data file: " << temporaryFile << ".\n";
        return false;
    }
    output.close();
    if (!output) {
        std::remove(temporaryFile.c_str());
        messages << "[ERROR] Error closing data file: " << temporaryFile << ".\n";
        return false;
    }
    // Rename only after the complete file has been flushed and closed.
    if (std::rename(temporaryFile.c_str(), fileName.c_str()) != 0) {
        std::remove(temporaryFile.c_str());
        messages << "[ERROR] Unable to replace data file: " << fileName << ".\n";
        return false;
    }
    return true;
}
