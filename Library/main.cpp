#include "Library.h"
#include "LibraryReports.h"
#include "LibraryStorage.h"

#include <ctime>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Console application entry point and presentation layer for the Library model.

namespace {

// Read one full line so names and titles may contain spaces.
bool readLine(const std::string& prompt, std::string& value)
{
    std::cout << "  > " << prompt;
    return static_cast<bool>(std::getline(std::cin, value));
}

// Re-prompt until the user enters one complete integer or reaches end-of-input.
bool readInteger(const std::string& prompt, int& value)
{
    std::string line;
    while (readLine(prompt, line)) {
        std::istringstream input(line);
        input >> value;
        if (input && (input >> std::ws).eof()) {
            return true;
        }
        std::cout << "  [!] Please enter a whole number.\n";
    }
    return false;
}

// Convert the computer's local calendar date to the model's Date representation.
Date currentDate()
{
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    if (local == nullptr) {
        return Date(1, 1, 2000);
    }
    return Date(local->tm_mday, local->tm_mon + 1, local->tm_year + 1900);
}

// Draw a bordered heading used to separate menu sections and individual tasks.
void displaySection(const std::string& title)
{
    const std::size_t width = 54;
    std::cout << "\n+" << std::string(width, '-') << "+\n| "
              << title;
    if (title.size() < width - 2) {
        std::cout << std::string(width - 2 - title.size(), ' ');
    }
    std::cout << " |\n+" << std::string(width, '-') << "+\n";
}

// Print the complete menu, grouped by the kind of library operation.
void displayMenu()
{
    std::cout << "\n+------------------------------------------------------+\n"
              << "|                 LIBRARY MANAGEMENT                  |\n"
              << "+------------------------------------------------------+\n"
              << "| CATALOG & MEMBERS                                    |\n"
              << "|  1. Browse books          2. Add a book              |\n"
              << "|  3. Browse patrons        4. Register a patron       |\n"
              << "| LOANS & ACCOUNTS                                     |\n"
              << "|  5. Check out a book      6. Return a book           |\n"
              << "|  7. Reserve a book        8. Pay fees                |\n"
              << "| REPORTS & EXTRAS                                     |\n"
              << "|  9. Transaction history   10. Patrons with fees      |\n"
              << "| 11. Recommendations       12. Reading challenge      |\n"
              << "| 13. Library dashboard                                |\n"
              << "+------------------------------------------------------+\n"
              << "|  0. Save and exit                                    |\n"
              << "+------------------------------------------------------+\n";
}

// Display all catalog entries with their current availability.
void listBooks(const Library& library)
{
    displaySection("BOOK CATALOG");
    if (library.books().empty()) {
        std::cout << "  [INFO] No books are registered yet.\n";
        return;
    }
    for (const Book& book : library.books()) {
        std::cout << "\n  +--------------------------------------------------+\n"
                  << "  | " << book.title() << '\n'
                  << "  +--------------------------------------------------+\n"
                  << "  Author: " << book.author() << '\n'
                  << "  ISBN:   " << book.isbn() << '\n'
                  << "  Genre:  " << genreName(book.genre()) << '\n'
                  << "  Status: "
                  << (book.isCheckedOut() ? "[CHECKED OUT]" : "[AVAILABLE]")
                  << "\n  +--------------------------------------------------+\n";
    }
}

// Display registered patrons and their outstanding fee balances.
void listPatrons(const Library& library)
{
    displaySection("REGISTERED PATRONS");
    if (library.patrons().empty()) {
        std::cout << "  [INFO] No patrons are registered yet.\n";
        return;
    }
    for (const Patron& patron : library.patrons()) {
        std::cout << "  " << patron.userName() << "  [" << patron.cardNumber()
                  << "]  Fees owed: $" << patron.owedFees() << '\n';
    }
}

// Gather book details, validate required values, and add the catalog record.
bool addBook(Library& library)
{
    displaySection("ADD A BOOK");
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
    std::cout << "  Genres: 1) Fiction  2) Nonfiction  3) Periodical\n"
              << "          4) Biography  5) Children\n";
    if (!readInteger("Choose genre: ", genreChoice)) {
        return false;
    }
    if (genreChoice < 1 || genreChoice > 5) {
        std::cout << "  [!] Invalid genre choice.\n";
        return true;
    }
    if (isbn.empty() || title.empty() || author.empty() || year <= 0) {
        std::cout << "  [!] ISBN, title, author, and a positive copyright year are required.\n";
        return true;
    }
    const Genre genre = static_cast<Genre>(genreChoice - 1);
    if (!library.addBook(Book(isbn, title, author, year, genre))) {
        std::cout << "  [!] A book with that ISBN is already registered.\n";
    } else {
        std::cout << "  [OK] Book added to the catalog.\n";
        return true;
    }
    return true;
}

// Gather a patron's identity and register their unique card number.
bool addPatron(Library& library)
{
    displaySection("REGISTER A PATRON");
    std::string name;
    std::string cardNumber;
    if (!readLine("Patron name: ", name)
        || !readLine("Card number: ", cardNumber)) {
        return false;
    }
    if (name.empty() || cardNumber.empty()) {
        std::cout << "  [!] A patron name and card number are required.\n";
        return true;
    }
    if (library.addPatron(Patron(name, cardNumber))) {
        std::cout << "  [OK] Patron registered.\n";
    } else {
        std::cout << "  [!] A patron with that card number is already registered.\n";
    }
    return true;
}

// Read the two identifiers shared by checkout, return, and reservation actions.
bool promptIdentifiers(std::string& isbn, std::string& cardNumber)
{
    return readLine("Book ISBN: ", isbn)
        && readLine("Patron card number: ", cardNumber);
}

// Dispatch one menu selection; false means input ended or the model rejected it.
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
        displaySection("TRANSACTION HISTORY");
        if (library.transactions().empty()) {
            std::cout << "  [INFO] No transactions have been recorded.\n";
        }
        for (const Transaction& transaction : library.transactions()) {
            std::cout << '\n' << transaction << '\n';
        }
        return true;
    case 10: {
        displaySection("PATRONS WITH OUTSTANDING FEES");
        const std::vector<std::string> patrons = library.patronsOwingFees();
        if (patrons.empty()) {
            std::cout << "  [OK] No patrons currently owe fees.\n";
        }
        for (const std::string& name : patrons) {
            std::cout << "  - " << name << '\n';
        }
        return true;
    }
    case 11:
        displaySection("PERSONALIZED RECOMMENDATIONS");
        if (!readLine("Patron card number: ", cardNumber)) {
            return false;
        }
        {
            const std::vector<Book> recommendations =
                recommendBooks(library, cardNumber);
            if (recommendations.empty()) {
                std::cout << "  [INFO] No recommendations are available yet.\n";
            }
            for (const Book& book : recommendations) {
                std::cout << "  - " << book.title() << "  ["
                          << genreName(book.genre()) << "]\n";
            }
        }
        return true;
    case 12:
        displaySection("READING CHALLENGE");
        if (!readLine("Patron card number: ", cardNumber)
            || !readInteger("Number of books in the goal: ", amount)) {
            return false;
        }
        return library.startReadingChallenge(cardNumber, amount, std::cout);
    case 13:
        displaySection("LIBRARY DASHBOARD");
        displayDashboard(library, std::cout);
        return true;
    default:
        std::cout << "  [!] Choose one of the listed options.\n";
        return true;
    }
}

}  // namespace

// Load persisted state, run the menu until exit/EOF, then save the final state.
int main()
{
    const std::string dataFile = "library_data.txt";
    Library library;
    if (!LibraryStorage::load(dataFile, library, std::cout)) {
        return 1;
    }

    std::cout << "\n[INFO] Data file: " << dataFile << '\n';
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
    std::cout << "[OK] Library data saved. Goodbye!\n";
    return 0;
}
