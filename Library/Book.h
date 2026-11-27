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

std::string genreName(Genre genre);

// A catalog entry. Books compare equal when their ISBNs match.
class Book {
public:
    Book();
    Book(
        const std::string& isbn,
        const std::string& title,
        const std::string& author,
        int copyrightYear,
        Genre genre);

    const std::string& isbn() const;
    const std::string& title() const;
    const std::string& author() const;
    int copyrightYear() const;
    bool isCheckedOut() const;
    Genre genre() const;

    // Change availability; return false when the book is already in that state.
    bool checkOut();
    bool checkIn();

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

std::ostream& operator<<(std::ostream& output, const Book& book);

#endif
