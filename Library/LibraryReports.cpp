#include "LibraryReports.h"

#include "Transaction.h"

#include <ostream>

namespace {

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

}  // namespace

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

    output << "+------------------------------------------------------+\n"
           << "|                    LIBRARY SUMMARY                  |\n"
           << "+------------------------------------------------------+\n"
           << "  Books in collection : " << library.books().size() << '\n'
           << "  Available           : "
           << library.books().size() - checkedOutBooks << '\n'
           << "  On loan             : " << checkedOutBooks << '\n'
           << "  Registered patrons  : " << library.patrons().size() << '\n'
           << "  Patrons with fees   : " << patronsWithFees
           << " ($" << totalFeesOwed << " outstanding)\n"
           << "  Transactions        : " << library.transactions().size() << '\n'
           << "  Active reservations : " << library.reservationCount() << '\n'
           << "+------------------------------------------------------+\n";
}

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
