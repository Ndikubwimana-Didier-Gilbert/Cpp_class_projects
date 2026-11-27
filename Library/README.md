# Library Management Demo

This C++11 program demonstrates the Library Management System assignment.
It models books, patrons, transactions, and library operations in
`Library.cpp`, then runs a predefined example from `main()`.

## Build and run

From the repository root, compile the program:

```sh
g++ -std=c++11 -Wall -Wextra -pedantic \
  Library/main.cpp Library/Book.cpp Library/Patron.cpp Library/Date.cpp \
  Library/Transaction.cpp Library/ReadingChallenge.cpp Library/Library.cpp \
  Library/LibraryReports.cpp -o /tmp/library_demo
```

Run the compiled program:

```sh
/tmp/library_demo
```

No extra libraries or input are required.

## Important: the example is not interactive

The program currently runs a fixed demonstration; it does not display a menu or
ask you to enter books, patrons, or dates. Each time it runs, it creates the
same sample library in memory and performs the example operations. The data is
not saved when the program exits.

To try different records or operations, edit the sample books, patrons, dates,
and method calls in `main()` in `main.cpp`, then compile and run again.

## What the demonstration does

When run, the example:

1. Creates several books and patrons, including one patron with unpaid fees.
2. Attempts a checkout for the patron with fees (rejected), then checks out a
   book for an eligible patron.
3. Adds two patrons to the reservation queue. On return, only the next patron
   in the queue can check out the book.
4. Records checkouts and returns with dates. Each checkout has a 14-day loan
   period; a late return adds a fee of $1 per overdue day.
5. Pays one patron's fees and shows the remaining balance.
6. Prints the transaction history, personalized book recommendations, patrons
   who still owe fees, reading-challenge progress, and a library dashboard.

## Features

- **Books:** store ISBN, title, author, copyright year, genre, and checkout
  status. Books compare equal when their ISBNs match.
- **Patrons:** store a name, card number, and fee balance. Patrons with unpaid
  fees cannot check out or reserve books.
- **Checkout and check-in:** require registered records, prevent double
  checkout, and ensure only the recorded borrower can return a book.
- **Reservations:** patrons can queue for a checked-out book. The queue is
  first-in, first-out.
- **Due dates and fees:** books are due 14 days after checkout; late fees are
  calculated at $1 per day. `payFees` accepts partial or full payments.
- **Transactions:** each checkout and check-in records the book, patron,
  activity, date, and due date.
- **Recommendations:** suggest available books in the genre a patron has
  borrowed most often, excluding books they have borrowed before.
- **Reading challenge:** a patron can set a return goal; successful check-ins
  advance their progress.
- **Dashboard:** summarizes book availability, patron fee balances, transaction
  count, and active reservations.

## Code guide

- `Book.h/.cpp` define book data, state changes, ISBN equality, and display.
- `Patron.h/.cpp` define patron data and fee handling.
- `Date.h/.cpp` define dates and loan/late-date calculations.
- `Transaction.h/.cpp` store and print checkout/check-in records.
- `ReadingChallenge.h/.cpp` track a patron's reading goal.
- `Library.h/.cpp` manage books, patrons, loans, fees, reservations, and
  challenges.
- `LibraryReports.h/.cpp` generate recommendations and the dashboard.
- `main.cpp` sets up and runs the fixed example.

To change the loan period or fee calculation, edit `Library.cpp`. To change
recommendation or dashboard logic, edit `LibraryReports.cpp`.
