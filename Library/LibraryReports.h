#ifndef LIBRARY_REPORTS_H
#define LIBRARY_REPORTS_H

#include "Book.h"
#include "Library.h"

#include <iosfwd>
#include <string>
#include <vector>

// Print aggregate counts and fee totals for the supplied library.
void displayDashboard(const Library& library, std::ostream& output);

// Recommend available books in the patron's most frequently borrowed genre.
std::vector<Book> recommendBooks(const Library& library, const std::string& cardNumber);

#endif
