#include "Library.h"
#include "LibraryReports.h"
#include "LibraryStorage.h"

#include <ctime>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

bool readLine(const std::string& prompt, std::string& value)
{
    std::cout << prompt;
    return static_cast<bool>(std::getline(std::cin, value));
}

bool readInteger(const std::string& prompt, int& value)
{
    std::string line;
    while (readLine(prompt, line)) {
        std::istringstream input(line);
        input >> value;
        if (input && (input >> std::ws).eof()) {
            return true;
        }
        std::cout << "Please enter a whole number.\n";
    }
    return false;
}

Date currentDate()
{
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    if (local == nullptr) {
        return Date(1, 1, 2000);
    }
    return Date(local->tm_mday, local->tm_mon + 1, local->tm_year + 1900);
}

void displayMenu()
{
    std::cout << "\nLibrary Management System\n"
              << "1. List books\n"
              << "2. Add a book\n"
              << "3. List patrons\n"
              << "4. Register a patron\n"
              << "5. Check out a book\n"
              << "6. Return a book\n"
              << "7. Reserve a book\n"
              << "8. Pay fees\n"
              << "9. View transaction history\n"
              << "10. View patrons with fees\n"
              << "11. Get book recommendations\n"
              << "12. Start a reading challenge\n"
              << "13. View dashboard\n"
              << "0. Save and exit\n";
}

void listBooks(const Library& library)
{
    if (library.books().empty()) {
        std::cout << "No books are registered.\n";
        return;
    }
    for (const Book& book : library.books()) {
        std::cout << '\n' << book << "\nStatus: "
                  << (book.isCheckedOut() ? "checked out" : "available") << '\n';
    }
}

void listPatrons(const Library& library)
{
    if (library.patrons().empty()) {
        std::cout << "No patrons are registered.\n";
        return;
    }
    for (const Patron& patron : library.patrons()) {
        std::cout << patron.userName() << " (" << patron.cardNumber()
                  << ") - fees owed: $" << patron.owedFees() << '\n';
    }
}

bool addBook(Library& library)
{
    std::string isbn;
    std::string title;
    std::string author;
    int year;
    int genreChoice;
    if (!readLine("ISBN: ", isbn)
        || !readLine("Title: ", title)
        || !readLine("Author: ", author)
        || !readInteger("Copyright year: ", year)) {
        return false;
    }
    std::cout << "Genre: 1. Fiction  2. Nonfiction  3. Periodical"
              << "  4. Biography  5. Children\n";
    if (!readInteger("Choose genre: ", genreChoice)) {
        return false;
    }
    if (genreChoice < 1 || genreChoice > 5) {
        std::cout << "Invalid genre choice.\n";
        return true;
    }
    if (isbn.empty() || title.empty() || author.empty() || year <= 0) {
        std::cout << "ISBN, title, author, and a positive copyright year are required.\n";
        return true;
    }
    const Genre genre = static_cast<Genre>(genreChoice - 1);
    if (!library.addBook(Book(isbn, title, author, year, genre))) {
        std::cout << "A book with that ISBN is already registered.\n";
    } else {
        std::cout << "Book added.\n";
        return true;
    }
    return true;
}

bool addPatron(Library& library)
{
    std::string name;
    std::string cardNumber;
    if (!readLine("Patron name: ", name)
        || !readLine("Card number: ", cardNumber)) {
        return false;
    }
    if (name.empty() || cardNumber.empty()) {
        std::cout << "A patron name and card number are required.\n";
        return true;
    }
    if (library.addPatron(Patron(name, cardNumber))) {
        std::cout << "Patron registered.\n";
    } else {
        std::cout << "A patron with that card number is already registered.\n";
    }
    return true;
}

bool promptIdentifiers(std::string& isbn, std::string& cardNumber)
{
    return readLine("Book ISBN: ", isbn)
        && readLine("Patron card number: ", cardNumber);
}

bool handleChoice(Library& library, int choice)
{
    std::string isbn;
    std::string cardNumber;
    int amount;
    switch (choice) {
    case 1:
        listBooks(library);
        return true;
    case 2:
        return addBook(library);
    case 3:
        listPatrons(library);
        return true;
    case 4:
        return addPatron(library);
    case 5:
        if (!promptIdentifiers(isbn, cardNumber)) {
            return false;
        }
        return library.checkOutBook(isbn, cardNumber, currentDate(), std::cout);
    case 6:
        if (!promptIdentifiers(isbn, cardNumber)) {
            return false;
        }
        return library.checkInBook(isbn, cardNumber, currentDate(), std::cout);
    case 7:
        if (!promptIdentifiers(isbn, cardNumber)) {
            return false;
        }
        return library.reserveBook(isbn, cardNumber, std::cout);
    case 8:
        if (!readLine("Patron card number: ", cardNumber)
            || !readInteger("Payment amount in dollars: ", amount)) {
            return false;
        }
        return library.payFees(cardNumber, amount, std::cout);
    case 9:
        if (library.transactions().empty()) {
            std::cout << "No transactions have been recorded.\n";
        }
        for (const Transaction& transaction : library.transactions()) {
            std::cout << '\n' << transaction << "\n\n";
        }
        return true;
    case 10: {
        const std::vector<std::string> patrons = library.patronsOwingFees();
        if (patrons.empty()) {
            std::cout << "No patrons currently owe fees.\n";
        }
        for (const std::string& name : patrons) {
            std::cout << "- " << name << '\n';
        }
        return true;
    }
    case 11:
        if (!readLine("Patron card number: ", cardNumber)) {
            return false;
        }
        {
            const std::vector<Book> recommendations =
                recommendBooks(library, cardNumber);
            if (recommendations.empty()) {
                std::cout << "No recommendations are available.\n";
            }
            for (const Book& book : recommendations) {
                std::cout << "- " << book.title() << " ("
                          << genreName(book.genre()) << ")\n";
            }
        }
        return true;
    case 12:
        if (!readLine("Patron card number: ", cardNumber)
            || !readInteger("Number of books in the goal: ", amount)) {
            return false;
        }
        return library.startReadingChallenge(cardNumber, amount, std::cout);
    case 13:
        displayDashboard(library, std::cout);
        return true;
    default:
        std::cout << "Choose one of the listed options.\n";
        return true;
    }
}

}  // namespace

int main()
{
    const std::string dataFile = "library_data.txt";
    Library library;
    if (!LibraryStorage::load(dataFile, library, std::cout)) {
        return 1;
    }

    std::cout << "Library data file: " << dataFile << '\n';
    bool running = true;
    while (running) {
        displayMenu();
        int choice;
        if (!readInteger("Select an option: ", choice)) {
            std::cout << '\n';
            break;
        }
        if (choice == 0) {
            running = false;
            continue;
        }
        const bool actionCompleted = handleChoice(library, choice);
        if (!actionCompleted && !std::cin) {
            break;
        }
        if (actionCompleted && ((choice >= 2 && choice <= 8) || choice == 12)) {
            LibraryStorage::save(dataFile, library, std::cout);
        }
    }
    if (!LibraryStorage::save(dataFile, library, std::cout)) {
        return 1;
    }
    std::cout << "Library data saved. Goodbye.\n";
    return 0;
}
