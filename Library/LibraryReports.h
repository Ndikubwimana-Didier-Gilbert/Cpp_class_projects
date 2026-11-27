#ifndef LIBRARY_REPORTS_H
#define LIBRARY_REPORTS_H

#include "Book.h"
#include "Library.h"

#include <iosfwd>
#include <string>
#include <vector>

void displayDashboard(const Library& library, std::ostream& output);
std::vector<Book> recommendBooks(const Library& library, const std::string& cardNumber);

#endif
