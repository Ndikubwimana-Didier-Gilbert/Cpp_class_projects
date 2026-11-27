# Library Management System

This C++11 console application lets a librarian manage books, patrons, loans,
reservations, fees, and reading challenges. Data is saved in the plain-text
`library_data.txt` file in the directory where the program is run.

## Build and run

From the repository root, compile all application modules:

```sh
g++ -std=c++11 -Wall -Wextra -pedantic \
  Library/main.cpp Library/Book.cpp Library/Patron.cpp Library/Date.cpp \
  Library/Transaction.cpp Library/ReadingChallenge.cpp Library/Library.cpp \
  Library/LibraryReports.cpp Library/LibraryStorage.cpp -o /tmp/library_app
```

Run the app:

```sh
/tmp/library_app
```

On its first run, the app starts with an empty library. Use the menu to add
books and register patrons before checking books out or reserving them. Choose
`0` to save and exit. Successful changes are also saved as they happen, and
the app loads the saved records automatically at the next launch. Keep
`library_data.txt` to retain the library; back it up like any other important
data file.

## Menu

- **List books / List patrons:** display registered records and availability
  or fee balances.
- **Add a book / Register a patron:** enter book details or a patron's name
  and unique card number.
- **Check out / Return a book:** enter the book ISBN and patron card number.
  The application uses the computer's current date and applies the 14-day loan
  period and late fees.
- **Reserve a book:** queue a registered patron for a checked-out book.
- **Pay fees:** enter the patron card number and a payment amount in dollars.
- **Transaction history, patrons with fees, recommendations, dashboard:**
  view the corresponding library reports.
- **Start a reading challenge:** set a registered patron's return goal.

## Data file

`library_data.txt` is a readable, line-oriented text database. It stores books,
patrons and fee balances, transaction history, reservation order, and reading
challenge progress. The app writes a temporary file before replacing the
database to reduce the chance of losing the previous save if writing fails.
Do not edit the file while the program is running. If the file is malformed,
the program reports the problem rather than silently replacing its contents.

## Code guide

- `Book.h/.cpp` define book data, state changes, ISBN equality, and display.
- `Patron.h/.cpp` define patron data and fee handling.
- `Date.h/.cpp` define dates, loan due dates, and late-date calculations.
- `Transaction.h/.cpp` store and print checkout/check-in records.
- `ReadingChallenge.h/.cpp` track a patron's reading goal.
- `Library.h/.cpp` manage books, patrons, loans, fees, reservations, and
  challenges.
- `LibraryReports.h/.cpp` generate recommendations and the dashboard.
- `LibraryStorage.h/.cpp` load and save the plain-text database.
- `main.cpp` provides the interactive console menu.
