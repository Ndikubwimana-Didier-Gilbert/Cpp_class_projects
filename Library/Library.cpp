#include "Library.h"

#include "Date.h"

#include <ostream>

// Library implementation: enforce circulation rules and update the owned records.

// Add a catalog entry unless another book already has the same ISBN.
bool Library::addBook(const Book& book)
{
    for (const Book& existing : books_) {
        if (existing == book) {
            return false;
        }
    }
    books_.push_back(book);
    return true;
}

// Register a patron unless their card number is already in use.
bool Library::addPatron(const Patron& patron)
{
    for (const Patron& existing : patrons_) {
        if (existing.cardNumber() == patron.cardNumber()) {
            return false;
        }
    }
    patrons_.push_back(patron);
    return true;
}

// Start one positive-goal challenge for an existing patron.
bool Library::startReadingChallenge(
    const std::string& cardNumber,
    int bookGoal,
    std::ostream& messages)
{
    if (findPatron(cardNumber) == nullptr) {
        messages << "[!] Cannot start challenge: patron is not registered.\n";
        return false;
    }
    if (bookGoal <= 0) {
        messages << "[!] Cannot start challenge: goal must be positive.\n";
        return false;
    }
    if (readingChallenges_.find(cardNumber) != readingChallenges_.end()) {
        messages << "[!] This patron already has a reading challenge.\n";
        return false;
    }

    readingChallenges_[cardNumber] = ReadingChallenge(bookGoal);
    messages << "[OK] Reading challenge started: return " << bookGoal
             << " book(s) to complete it.\n";
    return true;
}

// Apply a valid partial or full payment to a patron's current fee balance.
bool Library::payFees(
    const std::string& cardNumber,
    int amount,
    std::ostream& messages)
{
    Patron* payingPatron = findPatron(cardNumber);
    if (payingPatron == nullptr) {
        messages << "[!] Cannot process payment: patron is not registered.\n";
        return false;
    }
    if (amount <= 0 || amount > payingPatron->owedFees()) {
        messages << "[!] Cannot process payment: enter an amount from $1 to $"
                 << payingPatron->owedFees() << ".\n";
        return false;
    }

    payingPatron->setOwedFees(payingPatron->owedFees() - amount);
    messages << "[OK] " << payingPatron->userName() << " paid $" << amount
             << "; remaining fees: $" << payingPatron->owedFees() << ".\n";
    return true;
}

// Append an eligible patron to the queue for a currently checked-out book.
bool Library::reserveBook(
    const std::string& isbn,
    const std::string& cardNumber,
    std::ostream& messages)
{
    Book* requestedBook = findBook(isbn);
    if (requestedBook == nullptr) {
        messages << "[!] Cannot reserve: book is not in the library.\n";
        return false;
    }

    Patron* requestingPatron = findPatron(cardNumber);
    if (requestingPatron == nullptr) {
        messages << "[!] Cannot reserve: patron is not registered.\n";
        return false;
    }
    if (requestingPatron->owesFees()) {
        messages << "[!] Cannot reserve: patron has unpaid fees.\n";
        return false;
    }
    if (!requestedBook->isCheckedOut()) {
        messages << "[INFO] The book is available; check it out instead of reserving it.\n";
        return false;
    }

    std::vector<std::string>& queue = reservations_[isbn];
    for (const std::string& queuedCard : queue) {
        if (queuedCard == cardNumber) {
            messages << "[!] This patron is already on the reservation list.\n";
            return false;
        }
    }
    queue.push_back(cardNumber);
    messages << "[OK] " << requestingPatron->userName()
             << " joined the reservation queue for "
             << requestedBook->title() << ".\n";
    return true;
}

// Validate eligibility, update book state, consume a reservation, and record a loan.
bool Library::checkOutBook(
    const std::string& isbn,
    const std::string& cardNumber,
    const Date& date,
    std::ostream& messages)
{
    Book* requestedBook = findBook(isbn);
    if (requestedBook == nullptr) {
        messages << "[!] Cannot check out: book is not in the library.\n";
        return false;
    }

    Patron* requestingPatron = findPatron(cardNumber);
    if (requestingPatron == nullptr) {
        messages << "[!] Cannot check out: patron is not registered.\n";
        return false;
    }
    if (requestingPatron->owesFees()) {
        messages << "[!] Cannot check out: patron has unpaid fees.\n";
        return false;
    }

    std::map<std::string, std::vector<std::string> >::iterator reservation =
        reservations_.find(isbn);
    if (reservation != reservations_.end() && !reservation->second.empty()
        && reservation->second.front() != cardNumber) {
        messages << "[!] Cannot check out: book is reserved for card "
                 << reservation->second.front() << ".\n";
        return false;
    }
    if (!requestedBook->checkOut()) {
        messages << "[!] Cannot check out: book is already checked out.\n";
        return false;
    }

    if (reservation != reservations_.end() && !reservation->second.empty()) {
        reservation->second.erase(reservation->second.begin());
    }
    const Date dueDate = addDays(date, 14);
    transactions_.push_back(Transaction(
        *requestedBook, *requestingPatron, Activity::CheckOut, date, dueDate));
    messages << "[OK] Checkout recorded for " << requestingPatron->userName()
             << ": " << requestedBook->title() << ". Due "
             << dueDate.day << '/' << dueDate.month << '/' << dueDate.year << ".\n";
    return true;
}

// Validate the current borrower, assess any late fee, record the return, and
// advance the reader's challenge while preserving the next reservation.
bool Library::checkInBook(
    const std::string& isbn,
    const std::string& cardNumber,
    const Date& date,
    std::ostream& messages)
{
    Book* requestedBook = findBook(isbn);
    if (requestedBook == nullptr) {
        messages << "[!] Cannot check in: book is not in the library.\n";
        return false;
    }

    Patron* returningPatron = findPatron(cardNumber);
    if (returningPatron == nullptr) {
        messages << "[!] Cannot check in: patron is not registered.\n";
        return false;
    }
    if (!requestedBook->isCheckedOut()) {
        messages << "[!] Cannot check in: book is not checked out.\n";
        return false;
    }

    std::string borrowerCard;
    bool checkoutFound = false;
    Date originalDueDate;
    // The newest event for this ISBN identifies its active borrower and due date.
    for (std::vector<Transaction>::const_reverse_iterator transaction =
             transactions_.rbegin();
         transaction != transactions_.rend(); ++transaction) {
        if (transaction->book().isbn() == isbn) {
            if (transaction->activity() == Activity::CheckOut) {
                borrowerCard = transaction->patron().cardNumber();
                originalDueDate = transaction->dueDate();
                checkoutFound = true;
            }
            break;
        }
    }
    if (!checkoutFound || borrowerCard != cardNumber) {
        messages << "[!] Cannot check in: this patron did not check out the book.\n";
        return false;
    }
    if (!requestedBook->checkIn()) {
        messages << "[!] Cannot check in: book is already available.\n";
        return false;
    }

    const int lateDays = daysLate(originalDueDate, date);
    const int lateFee = lateDays;
    if (lateFee > 0) {
        returningPatron->setOwedFees(returningPatron->owedFees() + lateFee);
    }
    transactions_.push_back(Transaction(
        *requestedBook, *returningPatron, Activity::CheckIn, date, originalDueDate));
    messages << "[OK] Check-in recorded for " << returningPatron->userName()
             << ": " << requestedBook->title() << ".\n";
    if (lateFee > 0) {
        messages << "[!] Returned " << lateDays << " day(s) late; $"
                 << lateFee << " added to fees.\n";
    } else {
        messages << "[OK] Returned on time; no late fee added.\n";
    }

    std::map<std::string, ReadingChallenge>::iterator challenge =
        readingChallenges_.find(cardNumber);
    if (challenge != readingChallenges_.end() && !challenge->second.isComplete()) {
        ++challenge->second.booksCompleted;
        messages << "[CHALLENGE] Progress: " << challenge->second.booksCompleted
                 << '/' << challenge->second.bookGoal << " books returned";
        if (challenge->second.isComplete()) {
            messages << " - GOAL COMPLETED!";
        }
        messages << '\n';
    }

    const std::map<std::string, std::vector<std::string> >::const_iterator reservation =
        reservations_.find(isbn);
    if (reservation != reservations_.end() && !reservation->second.empty()) {
        messages << "[INFO] The book is now reserved for the next patron (card "
                 << reservation->second.front() << ").\n";
    }
    return true;
}

std::vector<std::string> Library::patronsOwingFees() const
{
    // Collect display names for patrons whose balances are non-zero.
    std::vector<std::string> names;
    for (const Patron& patron : patrons_) {
        if (patron.owesFees()) {
            names.push_back(patron.userName());
        }
    }
    return names;
}

// Provide const access to collections for reports, the menu, and persistence.
const std::vector<Book>& Library::books() const { return books_; }
const std::vector<Patron>& Library::patrons() const { return patrons_; }
const std::vector<Transaction>& Library::transactions() const { return transactions_; }

// Return the queue for an ISBN, or a shared empty vector when it has none.
const std::vector<std::string>& Library::reservationQueue(const std::string& isbn) const
{
    static const std::vector<std::string> noReservations;
    std::map<std::string, std::vector<std::string> >::const_iterator queue =
        reservations_.find(isbn);
    return queue == reservations_.end() ? noReservations : queue->second;
}

// Look up a patron's challenge without creating one as a side effect.
const ReadingChallenge* Library::readingChallenge(const std::string& cardNumber) const
{
    std::map<std::string, ReadingChallenge>::const_iterator challenge =
        readingChallenges_.find(cardNumber);
    return challenge == readingChallenges_.end() ? nullptr : &challenge->second;
}

// Sum the number of patrons waiting across every book's reservation queue.
std::size_t Library::reservationCount() const
{
    std::size_t count = 0;
    for (const auto& entry : reservations_) {
        count += entry.second.size();
    }
    return count;
}

// Find a mutable book record by its unique ISBN.
Book* Library::findBook(const std::string& isbn)
{
    for (Book& book : books_) {
        if (book.isbn() == isbn) {
            return &book;
        }
    }
    return nullptr;
}

// Find a mutable patron record by their unique card number.
Patron* Library::findPatron(const std::string& cardNumber)
{
    for (Patron& patron : patrons_) {
        if (patron.cardNumber() == cardNumber) {
            return &patron;
        }
    }
    return nullptr;
}
