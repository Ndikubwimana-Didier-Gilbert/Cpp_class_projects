#include <iostream>
#include <stdexcept>
#include <string>

enum class Genre {
    Fiction,
    Nonfiction,
    Periodical,
    Biography,
    Children
};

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

class Book {
public:
    Book()
        : isbn_(), title_(), author_(), copyrightYear_(0),
          checkedOut_(false), genre_(Genre::Fiction)
    {
    }

    Book(
        const std::string& isbn,
        const std::string& title,
        const std::string& author,
        int copyrightYear,
        Genre genre)
        : isbn_(isbn), title_(title), author_(author),
          copyrightYear_(copyrightYear), checkedOut_(false), genre_(genre)
    {
    }

    const std::string& isbn() const { return isbn_; }
    const std::string& title() const { return title_; }
    const std::string& author() const { return author_; }
    int copyrightYear() const { return copyrightYear_; }
    bool isCheckedOut() const { return checkedOut_; }
    Genre genre() const { return genre_; }

    bool checkOut()
    {
        if (checkedOut_) {
            return false;
        }
        checkedOut_ = true;
        return true;
    }

    bool checkIn()
    {
        if (!checkedOut_) {
            return false;
        }
        checkedOut_ = false;
        return true;
    }

    bool operator==(const Book& other) const
    {
        return isbn_ == other.isbn_;
    }

    bool operator!=(const Book& other) const
    {
        return !(*this == other);
    }

private:
    std::string isbn_;
    std::string title_;
    std::string author_;
    int copyrightYear_;
    bool checkedOut_;
    Genre genre_;
};

std::ostream& operator<<(std::ostream& output, const Book& book)
{
    output << "Title: " << book.title() << '\n'
           << "Author: " << book.author() << '\n'
           << "ISBN: " << book.isbn() << '\n'
           << "Genre: " << genreName(book.genre());
    return output;
}

class Patron {
public:
    Patron() : userName_(), cardNumber_(), owedFees_(0) {}

    Patron(const std::string& userName, const std::string& cardNumber)
        : userName_(userName), cardNumber_(cardNumber), owedFees_(0)
    {
    }

    const std::string& userName() const { return userName_; }
    const std::string& cardNumber() const { return cardNumber_; }
    int owedFees() const { return owedFees_; }
    bool owesFees() const { return owedFees_ > 0; }

    void setOwedFees(int fees)
    {
        if (fees < 0) {
            throw std::invalid_argument("Owed fees cannot be negative");
        }
        owedFees_ = fees;
    }

private:
    std::string userName_;
    std::string cardNumber_;
    int owedFees_;
};

int main()
{
    const Book sampleBook(
        "978-0-7432-7356-5",
        "The Great Gatsby",
        "F. Scott Fitzgerald",
        1925,
        Genre::Fiction);
    const Patron samplePatron("Alex Reader", "CARD-1001");

    std::cout << sampleBook << "\n\n";
    std::cout << "Patron: " << samplePatron.userName()
              << " (" << samplePatron.cardNumber() << ")\n";
    return 0;
}
