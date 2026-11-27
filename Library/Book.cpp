#include "Book.h"

#include <ostream>

// Book implementation: genre labels, catalog identity, and loan availability.

// Map each supported genre to the label displayed in reports and the menu.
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

// Initialize a placeholder book with no identifying information.
Book::Book()
    : isbn_(), title_(), author_(), copyrightYear_(0),
      checkedOut_(false), genre_(Genre::Fiction)
{
}

// Initialize a new catalog entry as available for checkout.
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

// Return the stored catalog fields and current checkout state.
const std::string& Book::isbn() const { return isbn_; }
const std::string& Book::title() const { return title_; }
const std::string& Book::author() const { return author_; }
int Book::copyrightYear() const { return copyrightYear_; }
bool Book::isCheckedOut() const { return checkedOut_; }
Genre Book::genre() const { return genre_; }

bool Book::checkOut()
{
    // Refuse to transition an already-loaned book into the same state.
    if (checkedOut_) {
        return false;
    }
    checkedOut_ = true;
    return true;
}

bool Book::checkIn()
{
    // Refuse to transition an already-available book into the same state.
    if (!checkedOut_) {
        return false;
    }
    checkedOut_ = false;
    return true;
}

bool Book::operator==(const Book& other) const
{
    // ISBN is the catalog's unique key, so other metadata does not affect identity.
    return isbn_ == other.isbn_;
}

bool Book::operator!=(const Book& other) const
{
    return !(*this == other);
}

std::ostream& operator<<(std::ostream& output, const Book& book)
{
    // Keep this representation focused on the fields required for book display.
    output << "Title: " << book.title() << '\n'
           << "Author: " << book.author() << '\n'
           << "ISBN: " << book.isbn() << '\n'
           << "Genre: " << genreName(book.genre());
    return output;
}
