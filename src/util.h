#ifndef SRC_UTIL_H
#define SRC_UTIL_H

#include <vector>
#include <string>
inline int ToNumber(std::string str)
{
    int n = 0;
    for (int i = 0; i < str.size(); ++i)
    {
        n = n * 10 + str[i] - '0';
    }
    return n;
}

#endif