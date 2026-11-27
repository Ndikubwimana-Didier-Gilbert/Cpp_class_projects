# Library Management System

A C++11 console application for managing a small library. A librarian can
maintain a book catalog and patron list, process loans and returns, manage
reservations and fees, and view reports. The program stores its data in
`library_data.txt` in the current working directory.

## Build and run

From the repository root, compile all source files:

```sh
g++ -std=c++11 -Wall -Wextra -pedantic \
  Library/main.cpp Library/Book.cpp Library/Patron.cpp Library/Date.cpp \
  Library/Transaction.cpp Library/ReadingChallenge.cpp Library/Library.cpp \
  Library/LibraryReports.cpp Library/LibraryStorage.cpp -o /tmp/library_app
```

Run the executable:

```sh
/tmp/library_app
```

The first run starts with an empty library. Add books and register patrons
before using checkout, return, or reservation actions. Choose `0` to save and
exit. Successful changes are saved immediately as well as on exit, and the
saved records are loaded automatically the next time the program starts.

## Using the menu

| Option | Action |
| --- | --- |
| 1 | Browse books and their availability |
| 2 | Add a book using its ISBN, title, author, copyright year, and genre |
| 3 | Browse registered patrons and fee balances |
| 4 | Register a patron with a unique card number |
| 5 | Check out a book using its ISBN and patron card number |
| 6 | Return a book using its ISBN and borrower card number |
| 7 | Join the reservation queue for a checked-out book |
| 8 | Pay some or all of a patron's outstanding fees |
| 9 | View transaction history |
| 10 | List patrons who owe fees |
| 11 | Get recommendations based on a patron's checkout history |
| 12 | Start a reading challenge for a patron |
| 13 | View library totals and active reservations |
| 0 | Save and exit |

Checkout and return dates come from the computer's local date. Fees and
payments are whole-dollar amounts.

## Program flow

`main.cpp` owns the interactive loop:

1. `LibraryStorage::load` reads the database into a `Library`. If no database
   exists yet, the app continues with an empty library. An invalid or
   unreadable database is reported and the app exits without overwriting it.
2. The menu reads a choice and gathers any required text or numeric input.
   Invalid numeric input is rejected and prompted again.
3. The selected operation is sent to the `Library` model or a reporting
   function. The model enforces the business rules and writes feedback to the
   output stream passed to it.
4. Successful changes are saved immediately. On option `0` or end-of-input,
   the complete library is saved once more before the program exits.

The user interface is intentionally kept in `main.cpp`; model classes do not
read from `std::cin` or print directly to `std::cout`. This keeps business
logic usable independently of the console menu.

## Modules and responsibilities

| Files | Responsibility |
| --- | --- |
| `main.cpp` | Menu, input parsing, display formatting, current-date lookup, and calls into the model |
| `Book.h/.cpp` | Book fields, checkout state, genre labels, ISBN-based equality, and stream display |
| `Patron.h/.cpp` | Patron identity and non-negative fee balance |
| `Date.h/.cpp` | Gregorian calendar calculations, adding loan days, and calculating overdue days |
| `Transaction.h/.cpp` | Snapshot of one checkout or return, including book, patron, activity, event date, and due date |
| `ReadingChallenge.h/.cpp` | Goal and completion count for one patron |
| `Library.h/.cpp` | Collections and library rules for catalog, patrons, loans, reservations, fees, and challenges |
| `LibraryReports.h/.cpp` | Dashboard totals and personalized book recommendations |
| `LibraryStorage.h/.cpp` | Persistence interface for loading and saving a `Library` |

The `Library` owns its records by value: vectors contain books, patrons, and
transactions. Reservations map an ISBN to an ordered vector of patron card
numbers. Reading challenges map a patron card number to its progress.
Transactions contain copies of books and patrons rather than references to
items in mutable vectors, so their records remain valid when those vectors
change.

## Business rules

- **Identity:** ISBN identifies a book; card number identifies a patron.
  Duplicate identifiers cannot be added through the model.
- **Checkout:** both records must exist, the patron must owe no fees, and the
  book must be available. If a reservation queue exists, only its first patron
  may check out the book. A successful checkout creates a transaction and a
  due date 14 days after the checkout date.
- **Return:** the book must be checked out by the patron attempting to return
  it. The most recent checkout transaction provides the original due date.
  Each overdue day adds a $1 fee to that patron's balance. A successful return
  creates a transaction and advances that patron's unfinished reading
  challenge.
- **Reservations:** only registered patrons with no fees can reserve a book,
  and only while it is checked out. A patron can appear only once in a
  book's queue. The queue is first-in, first-out and its head is removed when
  that patron checks the book out.
- **Fee payments:** payments must be positive and cannot exceed the patron's
  current balance. Partial payments are allowed.
- **Reading challenges:** a registered patron may have one challenge at a
  time. Goals must be positive. Each successful return by that patron advances
  the challenge until its goal is met.
- **Recommendations:** checkout transactions determine the patron's most
  frequently borrowed genre. Recommendations are available books in that
  genre that the patron has not previously checked out.

## Persistence and database format

The database is plain text, one record per line, with `|` between fields. Its
first line is the format/version marker `LIBRARY_DATA_V1`. Record types are:

```text
BOOK|isbn|title|author|copyrightYear|genreNumber|checkedOut
PATRON|userName|cardNumber|owedFees
TRANSACTION|isbn|cardNumber|activity|day|month|year|dueDay|dueMonth|dueYear
RESERVATION|isbn|cardNumber
CHALLENGE|cardNumber|bookGoal|booksCompleted
```

Text values escape `%`, `|`, carriage return, and newline as `%HH` hexadecimal
bytes so they remain within one record and retain their field boundaries.
Genre numbers follow the `Genre` order in `Book.h` (Fiction=0, Nonfiction=1,
Periodical=2, Biography=3, Children=4). Activity is `CheckOut=0` or
`CheckIn=1`. **Do not reorder these enum values** without adding a database
migration; existing saved data depends on those numbers.

`LibraryStorage::save` writes `library_data.txt.tmp`, flushes and closes it,
then renames it over the database file. This reduces the chance that an
interrupted write destroys the previous save. Keep a backup of the `.txt`
database. Do not edit it while the application is open. If its version marker
or a record is invalid, loading fails explicitly rather than silently
discarding or replacing the data.

When adding a persisted field or changing the record layout, update both the
writer and reader in `LibraryStorage.cpp`. Consider changing the version
marker and implementing migration logic if older user databases must remain
supported.

## Maintenance guide

- Add or change library business behavior in `Library.cpp`, not in the menu.
  Operations return whether they succeeded and write user-facing feedback to
  the supplied stream. `addBook` and `addPatron` instead report success via
  their return value; the menu supplies the user-facing message.
- Change prompts, menu navigation, or terminal formatting in `main.cpp`.
  Keep input/output concerns out of the model so it remains easy to test or
  reuse.
- Change dashboard or recommendation calculations in `LibraryReports.cpp`.
- Change loan duration or overdue-fee calculation where checkout/return call
  `addDays` and `daysLate` in `Library.cpp`.
- A new genre must be added consistently to the `Genre` enum, `genreName`,
  menu selection, reports' genre indexing, and storage validation. Preserve
  existing enum numbers for saved databases.
- For a new field in any saved model, update the corresponding text record
  writer and parser, validate it on load, and document the new record shape.
- Preserve the separation between `Library` model logic, console UI, reports,
  and persistence when adding features.
