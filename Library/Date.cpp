#include "Date.h"

// Gregorian date helpers used by loan due-date and late-fee calculations.

Date::Date() : day(1), month(1), year(2000) {}

Date::Date(int dayValue, int monthValue, int yearValue)
    : day(dayValue), month(monthValue), year(yearValue)
{
}

namespace {

bool isLeapYear(int year)
{
    // Gregorian leap years are divisible by 4, except centuries not divisible by 400.
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

int daysInMonth(int month, int year)
{
    // February gains one day in leap years; other month lengths are fixed.
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

long long dateOrdinal(const Date& date)
{
    // Convert to an absolute day count so late returns work across month/year boundaries.
    const long long completedYears = date.year - 1;
    long long days = completedYears * 365
                   + completedYears / 4
                   - completedYears / 100
                   + completedYears / 400;
    for (int month = 1; month < date.month; ++month) {
        days += daysInMonth(month, date.year);
    }
    return days + date.day - 1;
}

}  // namespace

Date addDays(Date date, int days)
{
    // Consume whole month remainders, rolling into later months and years as needed.
    while (days > 0) {
        const int remainingInMonth = daysInMonth(date.month, date.year) - date.day;
        if (days <= remainingInMonth) {
            date.day += days;
            days = 0;
        } else {
            days -= remainingInMonth + 1;
            date.day = 1;
            if (++date.month > 12) {
                date.month = 1;
                ++date.year;
            }
        }
    }
    return date;
}

int daysLate(const Date& dueDate, const Date& returnDate)
{
    // Subtract absolute day counts so a return can cross month/year boundaries.
    const long long lateDays = dateOrdinal(returnDate) - dateOrdinal(dueDate);
    return lateDays > 0 ? static_cast<int>(lateDays) : 0;
}
