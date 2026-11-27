#include "Book.h"

#include <ostream>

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

Book::Book()
    : isbn_(), title_(), author_(), copyrightYear_(0),
      checkedOut_(false), genre_(Genre::Fiction)
{
}

Book::Book(
    const std::string& isbn,
    const std::string& title,
    const std::string& author,
    int copyrightYear,
    Genre genre)
    : isbn_(isbn), title_(title), author_(author),
      copyrightYear_(copyrightYear), checkedOut_(false), genre_(genre)
{
}

const std::string& Book::isbn() const { return isbn_; }
const std::string& Book::title() const { return title_; }
const std::string& Book::author() const { return author_; }
int Book::copyrightYear() const { return copyrightYear_; }
bool Book::isCheckedOut() const { return checkedOut_; }
Genre Book::genre() const { return genre_; }

bool Book::checkOut()
{
    if (checkedOut_) {
        return false;
    }
    checkedOut_ = true;
    return true;
}

bool Book::checkIn()
{
    if (!checkedOut_) {
        return false;
    }
    checkedOut_ = false;
    return true;
}

bool Book::operator==(const Book& other) const
{
    return isbn_ == other.isbn_;
}

bool Book::operator!=(const Book& other) const
{
    return !(*this == other);
}

std::ostream& operator<<(std::ostream& output, const Book& book)
{
    output << "Title: " << book.title() << '\n'
           << "Author: " << book.author() << '\n'
           << "ISBN: " << book.isbn() << '\n'
           << "Genre: " << genreName(book.genre());
    return output;
}
