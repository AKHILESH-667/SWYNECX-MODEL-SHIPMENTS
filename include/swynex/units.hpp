// units.hpp
// ---------------------------------------------------------------
// Explicit units: the task brief says "define shipment and vehicle
// types with explicit units". Instead of passing a bare `double`
// around (which could be kg, lb, tonnes...), we wrap the number in a
// small class called Kilograms. Now a weight can NEVER be confused
// with some other number, and the unit is visible in the code.
// ---------------------------------------------------------------
#pragma once
#include <cmath>
#include <stdexcept>

namespace swynex {

class Kilograms {
public:
    // `explicit` stops accidental conversions such as: Kilograms w = 5;
    explicit Kilograms(double value) : value_(value) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("kilogram value must be a finite number");
        }
    }

    double value() const { return value_; }

    bool operator<=(const Kilograms& other) const { return value_ <= other.value_; }
    bool operator>(const Kilograms& other) const { return value_ > other.value_; }

private:
    double value_;
};

}  // namespace swynex
