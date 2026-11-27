#include "Transaction.h"

#include <ostream>

Transaction::Transaction(
    const Book& book,
    const Patron& patron,
    Activity activity,
    const Date& date,
    const Date& dueDate)
    : book_(book), patron_(patron), activity_(activity), date_(date),
      dueDate_(dueDate)
{
}

const Book& Transaction::book() const { return book_; }
const Patron& Transaction::patron() const { return patron_; }
Activity Transaction::activity() const { return activity_; }
const Date& Transaction::date() const { return date_; }
const Date& Transaction::dueDate() const { return dueDate_; }

namespace {

const char* activityName(Activity activity)
{
    return activity == Activity::CheckOut ? "Check out" : "Check in";
}

void printDate(std::ostream& output, const Date& date)
{
    output << date.day << '/' << date.month << '/' << date.year;
}

}  // namespace

std::ostream& operator<<(std::ostream& output, const Transaction& transaction)
{
    output << "+-- TRANSACTION --------------------------------------+\n"
           << "  Activity: " << activityName(transaction.activity()) << '\n'
           << "  Date: ";
    printDate(output, transaction.date());
    output << "\n  Due date: ";
    printDate(output, transaction.dueDate());
    output << "\n  Book: " << transaction.book().title()
           << " (ISBN " << transaction.book().isbn() << ")\n"
           << "  Patron: " << transaction.patron().userName() << '\n'
           << "+------------------------------------------------------+\n";
    return output;
}
