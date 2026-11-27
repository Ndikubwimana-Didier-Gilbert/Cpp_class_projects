#ifndef LIBRARY_DATE_H
#define LIBRARY_DATE_H

struct Date {
    int day;
    int month;
    int year;

    Date();
    Date(int dayValue, int monthValue, int yearValue);
};

Date addDays(Date date, int days);
int daysLate(const Date& dueDate, const Date& returnDate);

#endif
