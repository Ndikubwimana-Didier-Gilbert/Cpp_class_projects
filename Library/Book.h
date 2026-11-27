#ifndef LIBRARY_BOOK_H
#define LIBRARY_BOOK_H

#include <iosfwd>
#include <string>

enum class Genre {
    Fiction,
    Nonfiction,
    Periodical,
    Biography,
    Children
};

std::string genreName(Genre genre);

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
