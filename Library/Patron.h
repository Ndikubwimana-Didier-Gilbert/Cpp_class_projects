#ifndef LIBRARY_PATRON_H
#define LIBRARY_PATRON_H

#include <string>

// A registered borrower. Fee balances are non-negative whole-dollar amounts.
class Patron {
public:
    // Create a patron with empty identifiers and no fees.
    Patron();
    // Register a patron; new patrons start with a zero balance.
    Patron(const std::string& userName, const std::string& cardNumber);

    // Read-only accessors for the patron's identity and fee state.
    const std::string& userName() const;
    const std::string& cardNumber() const;
    int owedFees() const;
    // Return true when the patron has a positive outstanding balance.
    bool owesFees() const;
    // Set the balance; throws std::invalid_argument if fees is negative.
    void setOwedFees(int fees);

private:
    std::string userName_;
    std::string cardNumber_;
    int owedFees_;
};

#endif
