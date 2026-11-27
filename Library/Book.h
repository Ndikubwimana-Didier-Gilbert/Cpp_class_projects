#ifndef LIBRARY_BOOK_H
#define LIBRARY_BOOK_H

#include <iosfwd>
#include <string>

enum class Genre {
    // These numeric values are stored in library_data.txt; keep their order stable.
    Fiction,
    Nonfiction,
    Periodical,
    Biography,
    Children
};

// Convert a genre enum to the lowercase label shown in the console.
std::string genreName(Genre genre);

// A catalog entry. Books compare equal when their ISBNs match.
class Book {
public:
    // Create an empty, available fiction book.
    Book();
    // Create an available book with the supplied catalog details.
    Book(
        const std::string& isbn,
        const std::string& title,
        const std::string& author,
        int copyrightYear,
        Genre genre);

    // Read-only accessors for the book's catalog details and state.
    const std::string& isbn() const;
    const std::string& title() const;
    const std::string& author() const;
    int copyrightYear() const;
    bool isCheckedOut() const;
    Genre genre() const;

    // Mark the book loaned or available; return false if already in that state.
    bool checkOut();
    bool checkIn();

    // Compare catalog identity by ISBN, not by title or other descriptive fields.
    bool operator==(const Book& other) const;
    bool operator!=(const Book& other) const;

private:
    std::string isbn_;
    std::string title_;
    std::string author_;
    int copyrightYear_;
    bool checkedOut_;
    Genre genre_;
};

// Write the book's title, author, ISBN, and genre to an output stream.
std::ostream& operator<<(std::ostream& output, const Book& book);

#endif
