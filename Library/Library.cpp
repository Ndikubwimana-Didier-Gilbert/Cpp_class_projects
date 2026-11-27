#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

enum class Genre {
    Fiction,
    Nonfiction,
    Periodical,
    Biography,
    Children
};

// Converts the enum value into the lowercase label printed for each book.
std::string genreName(Genre genre)
{
    switch (genre) {
    case Genre::Fiction:
        return "fiction";
    case Genre::Nonfiction:
        return "nonfiction";
    case Genre::Periodical:
        return "periodical";
    case Genre::Biography:
        return "biography";
    case Genre::Children:
        return "children";
    }
    return "unknown";
}

// A catalog entry; equality is based on ISBN, not the book's title or author.
class Book {
public:
    Book()
        : isbn_(), title_(), author_(), copyrightYear_(0),
          checkedOut_(false), genre_(Genre::Fiction)
    {
    }

    Book(
        const std::string& isbn,
        const std::string& title,
        const std::string& author,
        int copyrightYear,
        Genre genre)
        : isbn_(isbn), title_(title), author_(author),
          copyrightYear_(copyrightYear), checkedOut_(false), genre_(genre)
    {
    }

    const std::string& isbn() const { return isbn_; }
    const std::string& title() const { return title_; }
    const std::string& author() const { return author_; }
    int copyrightYear() const { return copyrightYear_; }
    bool isCheckedOut() const { return checkedOut_; }
    Genre genre() const { return genre_; }

    bool checkOut()
    {
        if (checkedOut_) {
            return false;
        }
        checkedOut_ = true;
        return true;
    }

    bool checkIn()
    {
        if (!checkedOut_) {
            return false;
        }
        checkedOut_ = false;
        return true;
    }

    bool operator==(const Book& other) const
    {
        return isbn_ == other.isbn_;
    }

    bool operator!=(const Book& other) const
    {
        return !(*this == other);
    }

private:
    std::string isbn_;
    std::string title_;
    std::string author_;
    int copyrightYear_;
    bool checkedOut_;
    Genre genre_;
};

// The assignment requires these four book details on separate output lines.
std::ostream& operator<<(std::ostream& output, const Book& book)
{
    output << "Title: " << book.title() << '\n'
           << "Author: " << book.author() << '\n'
           << "ISBN: " << book.isbn() << '\n'
           << "Genre: " << genreName(book.genre());
    return output;
}

// A registered reader and the fee balance used to approve borrowing.
class Patron {
public:
    Patron() : userName_(), cardNumber_(), owedFees_(0) {}

    Patron(const std::string& userName, const std::string& cardNumber)
        : userName_(userName), cardNumber_(cardNumber), owedFees_(0)
    {
    }

    const std::string& userName() const { return userName_; }
    const std::string& cardNumber() const { return cardNumber_; }
    int owedFees() const { return owedFees_; }
    bool owesFees() const { return owedFees_ > 0; }

    void setOwedFees(int fees)
    {
        if (fees < 0) {
            throw std::invalid_argument("Owed fees cannot be negative");
        }
        owedFees_ = fees;
    }

private:
    std::string userName_;
    std::string cardNumber_;
    int owedFees_;
};

struct Date {
    int day;
    int month;
    int year;

    Date() : day(1), month(1), year(2000) {}
    Date(int dayValue, int monthValue, int yearValue)
        : day(dayValue), month(monthValue), year(yearValue) {}
};

// These helpers handle calendar rollover for loan periods and late-fee dates.
bool isLeapYear(int year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

int daysInMonth(int month, int year)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

long long dateOrdinal(const Date& date)
{
    const long long completedYears = date.year - 1;
    long long days = completedYears * 365
                   + completedYears / 4
                   - completedYears / 100
                   + completedYears / 400;
    for (int month = 1; month < date.month; ++month) {
        days += daysInMonth(month, date.year);
    }
    return days + date.day - 1;
}

int daysLate(const Date& dueDate, const Date& returnDate)
{
    const long long lateDays = dateOrdinal(returnDate) - dateOrdinal(dueDate);
    return lateDays > 0 ? static_cast<int>(lateDays) : 0;
}

Date addDays(Date date, int days)
{
    while (days > 0) {
        const int remainingInMonth = daysInMonth(date.month, date.year) - date.day;
        if (days <= remainingInMonth) {
            date.day += days;
            days = 0;
        } else {
            days -= remainingInMonth + 1;
            date.day = 1;
            if (++date.month > 12) {
                date.month = 1;
                ++date.year;
            }
        }
    }
    return date;
}

enum class Activity {
    CheckOut,
    CheckIn
};

// Stores snapshots of the book, patron, activity, and dates for a library event.
class Transaction {
public:
    Transaction(
        const Book& book,
        const Patron& patron,
        Activity activity,
        const Date& date,
        const Date& dueDate)
        : book_(book), patron_(patron), activity_(activity), date_(date),
          dueDate_(dueDate)
    {
    }

    const Book& book() const { return book_; }
    const Patron& patron() const { return patron_; }
    Activity activity() const { return activity_; }
    const Date& date() const { return date_; }
    const Date& dueDate() const { return dueDate_; }

private:
    Book book_;
    Patron patron_;
    Activity activity_;
    Date date_;
    Date dueDate_;
};

// Tracks how many successful returns a patron needs to meet their goal.
struct ReadingChallenge {
    int bookGoal;
    int booksCompleted;

    ReadingChallenge() : bookGoal(0), booksCompleted(0) {}

    explicit ReadingChallenge(int goal)
        : bookGoal(goal), booksCompleted(0) {}

    bool isComplete() const { return booksCompleted >= bookGoal; }
};

void printDate(std::ostream& output, const Date& date)
{
    output << date.day << '/' << date.month << '/' << date.year;
}

const char* activityName(Activity activity)
{
    return activity == Activity::CheckOut ? "Check out" : "Check in";
}

std::ostream& operator<<(std::ostream& output, const Transaction& transaction)
{
    output << "Activity: " << activityName(transaction.activity()) << '\n'
           << "Date: ";
    printDate(output, transaction.date());
    output << "\nDue date: ";
    printDate(output, transaction.dueDate());
    output << "\nBook: " << transaction.book().title()
           << " (ISBN " << transaction.book().isbn() << ")\n"
           << "Patron: " << transaction.patron().userName();
    return output;
}

// Owns catalog and patron records, loan history, reservations, and challenges.
class Library {
public:
    // An ISBN identifies a unique book in the catalog.
    bool addBook(const Book& book)
    {
        for (const Book& existing : books_) {
            if (existing == book) {
                return false;
            }
        }
        books_.push_back(book);
        return true;
    }

    // Card numbers uniquely identify patrons.
    bool addPatron(const Patron& patron)
    {
        for (const Patron& existing : patrons_) {
            if (existing.cardNumber() == patron.cardNumber()) {
                return false;
            }
        }
        patrons_.push_back(patron);
        return true;
    }

    bool startReadingChallenge(
        const std::string& cardNumber,
        int bookGoal,
        std::ostream& messages)
    {
        if (findPatron(cardNumber) == nullptr) {
            messages << "Cannot start challenge: patron is not registered.\n";
            return false;
        }
        if (bookGoal <= 0) {
            messages << "Cannot start challenge: goal must be positive.\n";
            return false;
        }
        if (readingChallenges_.find(cardNumber) != readingChallenges_.end()) {
            messages << "This patron already has a reading challenge.\n";
            return false;
        }

        readingChallenges_[cardNumber] = ReadingChallenge(bookGoal);
        messages << "Reading challenge started: return " << bookGoal
                 << " book(s) to complete it.\n";
        return true;
    }

    bool payFees(
        const std::string& cardNumber,
        int amount,
        std::ostream& messages)
    {
        Patron* payingPatron = findPatron(cardNumber);
        if (payingPatron == nullptr) {
            messages << "Cannot process payment: patron is not registered.\n";
            return false;
        }
        if (amount <= 0 || amount > payingPatron->owedFees()) {
            messages << "Cannot process payment: enter an amount from $1 to $"
                     << payingPatron->owedFees() << ".\n";
            return false;
        }

        payingPatron->setOwedFees(payingPatron->owedFees() - amount);
        messages << payingPatron->userName() << " paid $" << amount
                 << "; remaining fees: $" << payingPatron->owedFees() << ".\n";
        return true;
    }

    bool reserveBook(
        const std::string& isbn,
        const std::string& cardNumber,
        std::ostream& messages)
    {
        Book* requestedBook = findBook(isbn);
        if (requestedBook == nullptr) {
            messages << "Cannot reserve: book is not in the library.\n";
            return false;
        }

        Patron* requestingPatron = findPatron(cardNumber);
        if (requestingPatron == nullptr) {
            messages << "Cannot reserve: patron is not registered.\n";
            return false;
        }
        if (requestingPatron->owesFees()) {
            messages << "Cannot reserve: patron has unpaid fees.\n";
            return false;
        }
        if (!requestedBook->isCheckedOut()) {
            messages << "The book is available; check it out instead of reserving it.\n";
            return false;
        }

        std::vector<std::string>& queue = reservations_[isbn];
        for (const std::string& queuedCard : queue) {
            if (queuedCard == cardNumber) {
                messages << "This patron is already on the reservation list.\n";
                return false;
            }
        }
        queue.push_back(cardNumber);
        messages << requestingPatron->userName()
                 << " joined the reservation queue for "
                 << requestedBook->title() << ".\n";
        return true;
    }

    bool checkOutBook(
        const std::string& isbn,
        const std::string& cardNumber,
        const Date& date,
        std::ostream& messages)
    {
        Book* requestedBook = nullptr;
        for (Book& book : books_) {
            if (book.isbn() == isbn) {
                requestedBook = &book;
                break;
            }
        }
        if (requestedBook == nullptr) {
            messages << "Cannot check out: book is not in the library.\n";
            return false;
        }

        Patron* requestingPatron = nullptr;
        for (Patron& patron : patrons_) {
            if (patron.cardNumber() == cardNumber) {
                requestingPatron = &patron;
                break;
            }
        }
        if (requestingPatron == nullptr) {
            messages << "Cannot check out: patron is not registered.\n";
            return false;
        }
        if (requestingPatron->owesFees()) {
            messages << "Cannot check out: patron has unpaid fees.\n";
            return false;
        }
        const std::map<std::string, std::vector<std::string> >::iterator reservation =
            reservations_.find(isbn);
        if (reservation != reservations_.end() && !reservation->second.empty()
            && reservation->second.front() != cardNumber) {
            messages << "Cannot check out: book is reserved for card "
                     << reservation->second.front() << ".\n";
            return false;
        }
        if (!requestedBook->checkOut()) {
            messages << "Cannot check out: book is already checked out.\n";
            return false;
        }

        if (reservation != reservations_.end() && !reservation->second.empty()) {
            // Fulfill a reservation only after the checkout succeeds.
            reservation->second.erase(reservation->second.begin());
        }
        // Every loan lasts 14 days; the due date is saved with its transaction.
        const Date dueDate = addDays(date, 14);
        transactions_.push_back(Transaction(
            *requestedBook, *requestingPatron, Activity::CheckOut, date, dueDate));
        messages << "Checkout recorded for " << requestingPatron->userName()
                 << ": " << requestedBook->title() << ". Due "
                 << dueDate.day << '/' << dueDate.month << '/' << dueDate.year << ".\n";
        return true;
    }

    bool checkInBook(
        const std::string& isbn,
        const std::string& cardNumber,
        const Date& date,
        std::ostream& messages)
    {
        Book* requestedBook = nullptr;
        for (Book& book : books_) {
            if (book.isbn() == isbn) {
                requestedBook = &book;
                break;
            }
        }
        if (requestedBook == nullptr) {
            messages << "Cannot check in: book is not in the library.\n";
            return false;
        }

        Patron* returningPatron = nullptr;
        for (Patron& patron : patrons_) {
            if (patron.cardNumber() == cardNumber) {
                returningPatron = &patron;
                break;
            }
        }
        if (returningPatron == nullptr) {
            messages << "Cannot check in: patron is not registered.\n";
            return false;
        }
        if (!requestedBook->isCheckedOut()) {
            messages << "Cannot check in: book is not checked out.\n";
            return false;
        }

        std::string borrowerCard;
        bool checkoutFound = false;
        Date originalDueDate;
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
            messages << "Cannot check in: this patron did not check out the book.\n";
            return false;
        }
        if (!requestedBook->checkIn()) {
            messages << "Cannot check in: book is already available.\n";
            return false;
        }

        const int lateDays = daysLate(originalDueDate, date);
        // The late-fee policy is $1 for each day after the stored due date.
        const int lateFee = lateDays;
        if (lateFee > 0) {
            returningPatron->setOwedFees(returningPatron->owedFees() + lateFee);
        }
        transactions_.push_back(Transaction(
            *requestedBook, *returningPatron, Activity::CheckIn, date, originalDueDate));
        messages << "Check-in recorded for " << returningPatron->userName()
                 << ": " << requestedBook->title() << ".\n";
        if (lateFee > 0) {
            messages << "Returned " << lateDays << " day(s) late; $"
                     << lateFee << " added to fees.\n";
        } else {
            messages << "Returned on time; no late fee added.\n";
        }
        std::map<std::string, ReadingChallenge>::iterator challenge =
            readingChallenges_.find(cardNumber);
        if (challenge != readingChallenges_.end() && !challenge->second.isComplete()) {
            ++challenge->second.booksCompleted;
            messages << "Reading challenge: " << challenge->second.booksCompleted
                     << '/' << challenge->second.bookGoal << " books returned";
            if (challenge->second.isComplete()) {
                messages << " - goal completed!";
            }
            messages << '\n';
        }
        const std::map<std::string, std::vector<std::string> >::const_iterator reservation =
            reservations_.find(isbn);
        if (reservation != reservations_.end() && !reservation->second.empty()) {
            messages << "The book is now reserved for the next patron (card "
                     << reservation->second.front() << ").\n";
        }
        return true;
    }

    std::vector<std::string> patronsOwingFees() const
    {
        std::vector<std::string> names;
        for (const Patron& patron : patrons_) {
            if (patron.owesFees()) {
                names.push_back(patron.userName());
            }
        }
        return names;
    }

    const std::vector<Book>& books() const { return books_; }
    const std::vector<Patron>& patrons() const { return patrons_; }
    const std::vector<Transaction>& transactions() const { return transactions_; }
    const std::vector<std::string>& reservationQueue(const std::string& isbn) const
    {
        static const std::vector<std::string> noReservations;
        const std::map<std::string, std::vector<std::string> >::const_iterator queue =
            reservations_.find(isbn);
        return queue == reservations_.end() ? noReservations : queue->second;
    }

    const ReadingChallenge* readingChallenge(const std::string& cardNumber) const
    {
        const std::map<std::string, ReadingChallenge>::const_iterator challenge =
            readingChallenges_.find(cardNumber);
        return challenge == readingChallenges_.end() ? nullptr : &challenge->second;
    }

    std::size_t reservationCount() const
    {
        std::size_t count = 0;
        for (const auto& entry : reservations_) {
            count += entry.second.size();
        }
        return count;
    }

private:
    Book* findBook(const std::string& isbn)
    {
        for (Book& book : books_) {
            if (book.isbn() == isbn) {
                return &book;
            }
        }
        return nullptr;
    }

    Patron* findPatron(const std::string& cardNumber)
    {
        for (Patron& patron : patrons_) {
            if (patron.cardNumber() == cardNumber) {
                return &patron;
            }
        }
        return nullptr;
    }

    std::vector<Book> books_;
    std::vector<Patron> patrons_;
    std::vector<Transaction> transactions_;
    std::map<std::string, std::vector<std::string> > reservations_;
    std::map<std::string, ReadingChallenge> readingChallenges_;
};

void displayDashboard(const Library& library, std::ostream& output)
{
    std::size_t checkedOutBooks = 0;
    for (const Book& book : library.books()) {
        if (book.isCheckedOut()) {
            ++checkedOutBooks;
        }
    }

    std::size_t patronsWithFees = 0;
    int totalFeesOwed = 0;
    for (const Patron& patron : library.patrons()) {
        if (patron.owesFees()) {
            ++patronsWithFees;
            totalFeesOwed += patron.owedFees();
        }
    }

    output << "\nLibrary dashboard\n"
           << "Books: " << library.books().size()
           << " total, " << library.books().size() - checkedOutBooks
           << " available, " << checkedOutBooks << " checked out\n"
           << "Registered patrons: " << library.patrons().size() << '\n'
           << "Patrons owing fees: " << patronsWithFees
           << " ($" << totalFeesOwed << " total)\n"
           << "Transactions recorded: " << library.transactions().size() << '\n'
           << "Active reservations: " << library.reservationCount() << '\n';
}

int genreIndex(Genre genre)
{
    switch (genre) {
    case Genre::Fiction:
        return 0;
    case Genre::Nonfiction:
        return 1;
    case Genre::Periodical:
        return 2;
    case Genre::Biography:
        return 3;
    case Genre::Children:
        return 4;
    }
    return -1;
}

// Chooses the genre a patron has checked out most often, then suggests
// available books in that genre that the patron has not borrowed before.
std::vector<Book> recommendBooks(const Library& library, const std::string& cardNumber)
{
    int genreCounts[5] = {};
    for (const Transaction& transaction : library.transactions()) {
        if (transaction.activity() == Activity::CheckOut
            && transaction.patron().cardNumber() == cardNumber) {
            const int index = genreIndex(transaction.book().genre());
            if (index >= 0) {
                ++genreCounts[index];
            }
        }
    }

    int favoriteGenre = -1;
    for (int i = 0; i < 5; ++i) {
        if (genreCounts[i] > 0
            && (favoriteGenre == -1 || genreCounts[i] > genreCounts[favoriteGenre])) {
            favoriteGenre = i;
        }
    }
    if (favoriteGenre == -1) {
        return std::vector<Book>();
    }

    std::vector<std::string> previouslyBorrowed;
    for (const Transaction& transaction : library.transactions()) {
        if (transaction.activity() == Activity::CheckOut
            && transaction.patron().cardNumber() == cardNumber) {
            previouslyBorrowed.push_back(transaction.book().isbn());
        }
    }

    std::vector<Book> recommendations;
    for (const Book& book : library.books()) {
        if (book.isCheckedOut() || genreIndex(book.genre()) != favoriteGenre) {
            continue;
        }
        bool alreadyBorrowed = false;
        for (const std::string& isbn : previouslyBorrowed) {
            if (isbn == book.isbn()) {
                alreadyBorrowed = true;
                break;
            }
        }
        if (!alreadyBorrowed) {
            recommendations.push_back(book);
        }
    }
    return recommendations;
}

int main()
{
    // This fixed example demonstrates library operations without interactive input.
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
    library.payFees(
        firstWaitlistedPatron.cardNumber(), 8, std::cout);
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
