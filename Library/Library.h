#ifndef LIBRARY_LIBRARY_H
#define LIBRARY_LIBRARY_H

#include "Book.h"
#include "Patron.h"
#include "ReadingChallenge.h"
#include "Transaction.h"

#include <iosfwd>
#include <map>
#include <string>
#include <vector>

class LibraryStorage;

// Owns library records and enforces checkout, return, reservation, fee,
// and reading-challenge rules. Operations return true only on success.
class Library {
public:
    // Add a book or patron; reject duplicate ISBNs or card numbers.
    bool addBook(const Book& book);
    bool addPatron(const Patron& patron);

    // Create one positive-goal challenge for an existing patron.
    bool startReadingChallenge(
        const std::string& cardNumber,
        int bookGoal,
        std::ostream& messages);
    // Apply a positive partial/full payment that does not exceed the balance.
    bool payFees(
        const std::string& cardNumber,
        int amount,
        std::ostream& messages);
    // Add an eligible patron to the FIFO queue for a checked-out book.
    bool reserveBook(
        const std::string& isbn,
        const std::string& cardNumber,
        std::ostream& messages);
    // Loan an available book to an eligible patron and record a due date/event.
    bool checkOutBook(
        const std::string& isbn,
        const std::string& cardNumber,
        const Date& date,
        std::ostream& messages);
    // Return a book from its current borrower, assess any late fee, and record it.
    bool checkInBook(
        const std::string& isbn,
        const std::string& cardNumber,
        const Date& date,
        std::ostream& messages);

    // Return names of patrons whose current fee balance is positive.
    std::vector<std::string> patronsOwingFees() const;

    // Read-only views of the library's primary collections.
    const std::vector<Book>& books() const;
    const std::vector<Patron>& patrons() const;
    const std::vector<Transaction>& transactions() const;
    // Read a book's reservation queue; an unknown ISBN has an empty queue.
    const std::vector<std::string>& reservationQueue(const std::string& isbn) const;
    // Return a patron's challenge, or nullptr if they have none.
    const ReadingChallenge* readingChallenge(const std::string& cardNumber) const;
    // Count patrons currently waiting in all reservation queues.
    std::size_t reservationCount() const;

private:
    // Persistence is the only non-Library class allowed to restore full state.
    friend class LibraryStorage;

    Book* findBook(const std::string& isbn);
    Patron* findPatron(const std::string& cardNumber);

    std::vector<Book> books_;
    std::vector<Patron> patrons_;
    std::vector<Transaction> transactions_;
    std::map<std::string, std::vector<std::string> > reservations_;
    std::map<std::string, ReadingChallenge> readingChallenges_;
};

#endif
