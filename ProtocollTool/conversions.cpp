#include "conversions.h"

#include <vector>
#include <string>
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <boost/date_time/gregorian/gregorian.hpp>

tm get_localtime(const time_t& tt) {
#ifdef _WIN32
    tm tdm;
    localtime_s(&tdm, &tt);
    return tdm;
#else
    tm* tdm_ptr = localtime(&tt);
    return *tdm_ptr;
#endif
}

void remove_time(tm* datetime) {
    datetime->tm_sec = 0;
    datetime->tm_min = 0;
    datetime->tm_hour = 0;
}

CONV_ERROR str2int(int& i, char const* s, int base)
{
    char* end;
    long  l;
    errno = 0;
    l = strtol(s, &end, base);
    if ((errno == ERANGE && l == LONG_MAX) || l > INT_MAX) {
        return CONV_OVERFLOW;
    }
    if ((errno == ERANGE && l == LONG_MIN) || l < INT_MIN) {
        return CONV_UNDERFLOW;
    }
    if (*end != '\0') {
        return CONV_INCONVERTIBLE;
    }
    i = l;
    return CONV_SUCCESS;
}

CONV_ERROR str2float(float& f, char const* s)
{
    char* end;
    float ff;
    errno = 0;
    ff = strtof(s, &end);
    if (errno == ERANGE && ff == HUGE_VALF) {
        return CONV_OVERFLOW;
    }
    if (*s == '\0' || *end != '\0') {
        return CONV_INCONVERTIBLE;
    }
    f = ff;
    return CONV_SUCCESS;
}

// Boost throws for days that do not exist, for instance the 31st of June
static CONV_ERROR make_date(boost::gregorian::date& date, int year, int month, int day)
{
    try {
        date = boost::gregorian::date(static_cast<short unsigned int>(year), static_cast<short unsigned int>(month), static_cast<short unsigned int>(day));
    }
    catch (const std::out_of_range&) {
        std::cout << day << "." << month << "." << year << " is not a valid date." << std::endl;
        return CONV_INCONVERTIBLE;
    }
    return CONV_SUCCESS;
}

CONV_ERROR str2date(time_t& t, const std::string& s)
{
    // get current date
    time_t tt = std::time(NULL);
    tm tdm = get_localtime(tt);

    boost::gregorian::date today = boost::gregorian::date_from_tm(tdm);

    if (s == "now" || s == "today" || s == "t")
    {
        tdm = boost::gregorian::to_tm(today);
        t = mktime(&tdm);
        return CONV_SUCCESS;
    }
    else if (s == "yesterday" || s == "y")
    {
        boost::gregorian::date yesterday = today - boost::gregorian::days(1);
        tdm = boost::gregorian::to_tm(yesterday);
        t = mktime(&tdm);
        return CONV_SUCCESS;
    }
    else {
        std::vector<size_t> positions = std::vector<size_t>();
        size_t pos = s.find(".", 0);
        while (pos != std::string::npos) {
            positions.push_back(pos);
            pos = s.find(".", pos + 1);
        }

        boost::gregorian::date set_date;
        switch (positions.size())
        {
        
        case 0: // only day is given
            CONV_ERROR ret_day;
            int day;
            ret_day = str2int(day, s.c_str());

            if (ret_day != CONV_SUCCESS) {
                std::cout << "Given string " << s << " is not parsable to a date value." << std::endl;
                return CONV_INCONVERTIBLE;
            }
            if (day > 31 || day < 1) {
                std::cout << "Expected a day in the range of 1 to 31 but got " << day << std::endl;
                return CONV_INCONVERTIBLE;
            }
            

            if (make_date(set_date, today.year(), today.month(), day) != CONV_SUCCESS) {
                return CONV_INCONVERTIBLE;
            }
            tdm = boost::gregorian::to_tm(set_date);
            t = mktime(&tdm);
           
            break;
        case 1: // day and month
            CONV_ERROR ret_month;
            int month;
            ret_day = str2int(day, s.substr(0, positions.at(0)).c_str());
            ret_month = str2int(month, s.substr(positions.at(0) + 1).c_str());

            if (ret_day != CONV_SUCCESS || ret_month != CONV_SUCCESS) {
                std::cout << "Given string " << s << " is not parsable to a date value." << std::endl;
                return CONV_INCONVERTIBLE;
            }
            if (day > 31 || day < 1) {
                std::cout << "Expected a day in the range of 1 to 31 but got " << day << std::endl;
                return CONV_INCONVERTIBLE;
            }
            else if (month > 12 || month < 1) {
                std::cout << "Expected a month in the range of 1 to 12 but got " << month << std::endl;
                return CONV_INCONVERTIBLE;
            }
            

            if (make_date(set_date, today.year(), month, day) != CONV_SUCCESS) {
                return CONV_INCONVERTIBLE;
            }
            tdm = boost::gregorian::to_tm(set_date);
            t = mktime(&tdm);
            
            break;

        case 2: // day, month and year
            CONV_ERROR ret_year;
            int year;
            ret_day = str2int(day, s.substr(0, positions.at(0)).c_str());
            ret_month = str2int(month, s.substr(positions.at(0) + 1, positions.at(1) - positions.at(0) - 1).c_str());
            ret_year = str2int(year, s.substr(positions.at(1) + 1).c_str());

            if (ret_day != CONV_SUCCESS || ret_month != CONV_SUCCESS ||ret_year != CONV_SUCCESS) {
                std::cout << "Given string " << s << " is not parsable to a date value." << std::endl;
                return CONV_INCONVERTIBLE;
            }
            if (day > 31 || day < 1) {
                std::cout << "Expected a day in the range of 1 to 31 but got " << day << std::endl;
                return CONV_INCONVERTIBLE;
            }
            else if (month > 12 || month < 1) {
                std::cout << "Expected a month in the range of 1 to 12 but got " << month << std::endl;
                return CONV_INCONVERTIBLE;
            }

            if (make_date(set_date, year, month, day) != CONV_SUCCESS) {
                return CONV_INCONVERTIBLE;
            }
            tdm = boost::gregorian::to_tm(set_date);
            t = mktime(&tdm);
            

            break;
        default:
            std::cout << "Too many . separator in " << s << ". Could not parse the string to a date" << std::endl;
            return CONV_INCONVERTIBLE;
        }
  
        return CONV_SUCCESS;
    }

    
}

CONV_ERROR str2date_short(time_t& t, const std::string& s)
{
    if (s.size() < 8) {
        return CONV_INCONVERTIBLE;
    }

    int day, month, year;
    CONV_ERROR ret1, ret2, ret3;
    ret1 = str2int(day, s.substr(0, 2).c_str());
    ret2 = str2int(month, s.substr(2, 2).c_str());
    ret3 = str2int(year, s.substr(4, 4).c_str());

    if (ret1 != CONV_SUCCESS || ret2 != CONV_SUCCESS || ret3 != CONV_SUCCESS)
    {
        return CONV_INCONVERTIBLE;
    }

    boost::gregorian::date set_date;
    if (make_date(set_date, year, month, day) != CONV_SUCCESS) {
        return CONV_INCONVERTIBLE;
    }
    tm tdm = boost::gregorian::to_tm(set_date);
    t = mktime(&tdm);

    return CONV_SUCCESS;
}

CONV_ERROR date2str(std::string& s, const time_t& t)
{
    tm ptm = get_localtime(t);
    char buffer[16];
    strftime(buffer, 16, "%a, %d.%m.%Y", &ptm);
    s = std::string(buffer);
    return CONV_SUCCESS;
}

CONV_ERROR date2str_medium(std::string& s, const time_t& t)
{
    tm ptm = get_localtime(t);
    char buffer[11];
    strftime(buffer, 11, "%d.%m.%Y", &ptm);
    s = std::string(buffer);
    return CONV_SUCCESS;
}


CONV_ERROR date2str_short(std::string& s, const time_t& t)
{
    tm ptm = get_localtime(t);;
    char buffer[9];
    strftime(buffer, 9, "%d%m%Y", &ptm);
    s = std::string(buffer);
    return CONV_SUCCESS;
}

CONV_ERROR date2str_long(std::string& s, const time_t& t)
{
    tm ptm = get_localtime(t);;
    char buffer[32];
    strftime(buffer, 32, "%a, %d.%m.%Y %H:%M:%S", &ptm);
    s = std::string(buffer);
    return CONV_SUCCESS;
}
