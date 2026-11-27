#ifndef LIBRARY_TRANSACTION_H
#define LIBRARY_TRANSACTION_H

#include "Book.h"
#include "Date.h"
#include "Patron.h"

#include <iosfwd>

enum class Activity {
    // The integer values are persisted; keep their order stable.
    CheckOut,
    CheckIn
};

// An owned snapshot of one checkout or return event.
class Transaction {
public:
    Transaction(
        const Book& book,
        const Patron& patron,
        Activity activity,
        const Date& date,
        const Date& dueDate);

    const Book& book() const;
    const Patron& patron() const;
    Activity activity() const;
    const Date& date() const;
    const Date& dueDate() const;

private:
    Book book_;
    Patron patron_;
    Activity activity_;
    Date date_;
    Date dueDate_;
};

std::ostream& operator<<(std::ostream& output, const Transaction& transaction);

#endif
