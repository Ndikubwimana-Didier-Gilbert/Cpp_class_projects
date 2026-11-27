#include "Patron.h"

#include <stdexcept>

Patron::Patron() : userName_(), cardNumber_(), owedFees_(0) {}

Patron::Patron(const std::string& userName, const std::string& cardNumber)
    : userName_(userName), cardNumber_(cardNumber), owedFees_(0)
{
}

const std::string& Patron::userName() const { return userName_; }
const std::string& Patron::cardNumber() const { return cardNumber_; }
int Patron::owedFees() const { return owedFees_; }
bool Patron::owesFees() const { return owedFees_ > 0; }

void Patron::setOwedFees(int fees)
{
    if (fees < 0) {
        throw std::invalid_argument("Owed fees cannot be negative");
    }
    owedFees_ = fees;
}
