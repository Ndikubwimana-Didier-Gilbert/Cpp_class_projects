#include "Library.h"
#include "LibraryReports.h"

#include <iostream>
#include <string>
#include <vector>

int main()
{
    const Book sampleBook(
        "978-0-7432-7356-5",
        "The Great Gatsby",
        "F. Scott Fitzgerald",
        1925,
        Genre::Fiction);
    const Book recommendedBookOne(
        "978-0-06-112008-4",
        "To Kill a Mockingbird",
        "Harper Lee",
        1960,
        Genre::Fiction);
    const Book recommendedBookTwo(
        "978-0-7432-7357-2",
        "The Catcher in the Rye",
        "J. D. Salinger",
        1951,
        Genre::Fiction);
    const Book otherGenreBook(
        "978-0-06-231500-7",
        "Sapiens",
        "Yuval Noah Harari",
        2011,
        Genre::Nonfiction);
    Patron samplePatron("Alex Reader", "CARD-1001");
    samplePatron.setOwedFees(5);

    Library library;
    library.addBook(sampleBook);
    library.addBook(recommendedBookOne);
    library.addBook(recommendedBookTwo);
    library.addBook(otherGenreBook);
    library.addPatron(samplePatron);
    const Patron eligiblePatron("Jordan Reader", "CARD-1002");
    library.addPatron(eligiblePatron);
    const Patron firstWaitlistedPatron("Casey Reader", "CARD-1003");
    const Patron secondWaitlistedPatron("Taylor Reader", "CARD-1004");
    library.addPatron(firstWaitlistedPatron);
    library.addPatron(secondWaitlistedPatron);

    library.startReadingChallenge(eligiblePatron.cardNumber(), 2, std::cout);
    std::cout << sampleBook << "\n\n";
    std::cout << "Patron: " << samplePatron.userName()
              << " (" << samplePatron.cardNumber() << ")\n";
    library.checkOutBook(
        sampleBook.isbn(), samplePatron.cardNumber(), Date(27, 11, 2026), std::cout);
    library.checkOutBook(
        sampleBook.isbn(), eligiblePatron.cardNumber(), Date(27, 11, 2026), std::cout);
    library.reserveBook(sampleBook.isbn(), firstWaitlistedPatron.cardNumber(), std::cout);
    library.reserveBook(sampleBook.isbn(), secondWaitlistedPatron.cardNumber(), std::cout);
    library.checkInBook(
        sampleBook.isbn(), samplePatron.cardNumber(), Date(28, 11, 2026), std::cout);
    library.checkInBook(
        sampleBook.isbn(), eligiblePatron.cardNumber(), Date(28, 11, 2026), std::cout);
    library.checkOutBook(
        sampleBook.isbn(), eligiblePatron.cardNumber(), Date(28, 11, 2026), std::cout);
    library.checkOutBook(
        sampleBook.isbn(), firstWaitlistedPatron.cardNumber(), Date(28, 11, 2026), std::cout);
    library.checkInBook(
        sampleBook.isbn(), firstWaitlistedPatron.cardNumber(), Date(20, 12, 2026), std::cout);
    library.checkOutBook(
        sampleBook.isbn(), secondWaitlistedPatron.cardNumber(), Date(29, 11, 2026), std::cout);
    library.checkInBook(
        sampleBook.isbn(), secondWaitlistedPatron.cardNumber(), Date(30, 12, 2026), std::cout);
    library.checkOutBook(
        recommendedBookOne.isbn(), eligiblePatron.cardNumber(), Date(31, 12, 2026), std::cout);
    library.checkInBook(
        recommendedBookOne.isbn(), eligiblePatron.cardNumber(), Date(1, 1, 2027), std::cout);
    library.payFees(firstWaitlistedPatron.cardNumber(), 8, std::cout);

    std::cout << "\nTransaction history:\n";
    for (const Transaction& transaction : library.transactions()) {
        std::cout << transaction << "\n\n";
    }
    std::cout << "Recommendations for " << eligiblePatron.userName() << ":\n";
    const std::vector<Book> recommendations =
        recommendBooks(library, eligiblePatron.cardNumber());
    if (recommendations.empty()) {
        std::cout << "No new recommendations are available.\n";
    } else {
        for (const Book& recommendation : recommendations) {
            std::cout << "- " << recommendation.title() << " ("
                      << genreName(recommendation.genre()) << ")\n";
        }
    }
    std::cout << "Patrons owing fees:\n";
    for (const std::string& name : library.patronsOwingFees()) {
        std::cout << "- " << name << '\n';
    }
    const ReadingChallenge* challenge =
        library.readingChallenge(eligiblePatron.cardNumber());
    if (challenge != nullptr) {
        std::cout << "Reading challenge: " << challenge->booksCompleted
                  << '/' << challenge->bookGoal << " books";
        if (challenge->isComplete()) {
            std::cout << " - completed";
        }
        std::cout << '\n';
    }
    displayDashboard(library, std::cout);
    return 0;
}
