#ifndef LIBRARY_DATE_H
#define LIBRARY_DATE_H

// Calendar date represented as day/month/year.
struct Date {
    int day;
    int month;
    int year;

    Date();
    Date(int dayValue, int monthValue, int yearValue);
};

// Calendar helpers used to compute 14-day loan due dates and overdue fees.
Date addDays(Date date, int days);
int daysLate(const Date& dueDate, const Date& returnDate);

#endif
