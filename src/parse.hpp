#pragma once

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

inline int get_index(int number, int size) {
    // OBJ indices start at 1, hence the - 1.
    int index = number > 0 ? number - 1 : size + number;

    if (number == 0 || index < 0 || index >= size) {
        std::cerr << "Face uses " << number << ", but there are only " << size << " so far\n";
        std::exit(1);
    }

    return index;
}

inline int stoicheck(const std::string& point) {
    try {
        return std::stoi(point);
    } catch (const std::exception&) {
        std::cerr << point << " is not an int " << "\n";
        std::exit(1);
    }
}

inline double stodcheck(const std::string& point) {
    try {
        return std::stod(point);
    } catch (const std::exception&) {
        std::cerr << point << " is not an double " << "\n";
        std::exit(1);
    }
}