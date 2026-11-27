#ifndef LIBRARY_DATE_H
#define LIBRARY_DATE_H

// Calendar date represented as day/month/year.
struct Date {
    int day;
    int month;
    int year;

    // Default to 1 January 2000.
    Date();
    // Store a day/month/year value. Callers are responsible for valid dates.
    Date(int dayValue, int monthValue, int yearValue);
};

// Calendar helpers used to compute 14-day loan due dates and overdue fees.
// Return date advanced by positive days; zero or negative values leave it unchanged.
Date addDays(Date date, int days);
// Count overdue days; return zero when the return is on time or early.
int daysLate(const Date& dueDate, const Date& returnDate);

#endif
