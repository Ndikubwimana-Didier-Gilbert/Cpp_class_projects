#ifndef LIBRARY_PATRON_H
#define LIBRARY_PATRON_H

#include <string>

// A registered borrower. Fee balances are non-negative whole-dollar amounts.
class Patron {
public:
    Patron();
    Patron(const std::string& userName, const std::string& cardNumber);

    const std::string& userName() const;
    const std::string& cardNumber() const;
    int owedFees() const;
    bool owesFees() const;
    void setOwedFees(int fees);

private:
    std::string userName_;
    std::string cardNumber_;
    int owedFees_;
};

#endif
