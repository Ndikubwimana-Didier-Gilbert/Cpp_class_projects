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
    // ISBN and card number are the respective uniqueness keys.
    bool addBook(const Book& book);
    bool addPatron(const Patron& patron);

    // Mutating operations write a user-facing result to messages.
    bool startReadingChallenge(
        const std::string& cardNumber,
        int bookGoal,
        std::ostream& messages);
    bool payFees(
        const std::string& cardNumber,
        int amount,
        std::ostream& messages);
    bool reserveBook(
        const std::string& isbn,
        const std::string& cardNumber,
        std::ostream& messages);
    bool checkOutBook(
        const std::string& isbn,
        const std::string& cardNumber,
        const Date& date,
        std::ostream& messages);
    bool checkInBook(
        const std::string& isbn,
        const std::string& cardNumber,
        const Date& date,
        std::ostream& messages);

    std::vector<std::string> patronsOwingFees() const;

    const std::vector<Book>& books() const;
    const std::vector<Patron>& patrons() const;
    const std::vector<Transaction>& transactions() const;
    const std::vector<std::string>& reservationQueue(const std::string& isbn) const;
    const ReadingChallenge* readingChallenge(const std::string& cardNumber) const;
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
