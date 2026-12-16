
#include "../include/utils.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <climits>
using namespace std;
namespace Utils
{

    string getCurrentDateTime()
    {
        time_t now = time(nullptr);
        tm *localTime = localtime(&now);

        char buffer[30];

        strftime(
            buffer,
            sizeof(buffer),
            "%Y-%m-%d %H:%M:%S",
            localTime);

        return buffer;
    }

    bool isValidPhone(const string &phone)
    {
        if (phone.empty())
            return false;

        for (char c : phone)
        {
            if (!isdigit(static_cast<unsigned char>(c)) && c != '+')
                return false;
        }

        return true;
    }

    string toLowerCase(string text)
    {
        transform(
            text.begin(),
            text.end(),
            text.begin(),
            [](unsigned char c)
            {
                return tolower(c);
            });

        return text;
    }
    bool isValidNonNegativeInteger(const string &value)
    {
        if (value.empty())
            return false;

        int number = 0;

        for (char c : value)
        {
            if (c < '0' || c > '9')
                return false;

            int digit = c - '0';

            if (number > (INT_MAX - digit) / 10)
                return false;

            number = number * 10 + digit;
        }

        return true;
    }
}
