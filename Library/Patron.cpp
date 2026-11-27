#include "Patron.h"

#include <stdexcept>

// Patron implementation: identity fields and validation of fee balances.

// Create an empty patron record with no outstanding fees.
Patron::Patron() : userName_(), cardNumber_(), owedFees_(0) {}

// Create a patron with the supplied name and card identifier.
Patron::Patron(const std::string& userName, const std::string& cardNumber)
    : userName_(userName), cardNumber_(cardNumber), owedFees_(0)
{
}

// Return the patron's stored identity and fee information.
const std::string& Patron::userName() const { return userName_; }
const std::string& Patron::cardNumber() const { return cardNumber_; }
int Patron::owedFees() const { return owedFees_; }
bool Patron::owesFees() const { return owedFees_ > 0; }

void Patron::setOwedFees(int fees)
{
    // Keep invalid balances out of the model regardless of the caller.
    if (fees < 0) {
        throw std::invalid_argument("Owed fees cannot be negative");
    }
    owedFees_ = fees;
}
