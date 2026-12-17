// enums.hpp
// ---------------------------------------------------------------
// Zone and Priority are fixed sets of values, so we model them as
// `enum class` (type-safe enums) instead of free text strings.
// Parsing is strict: only the exact spellings found in
// data-dictionary.csv / practice-data.csv are accepted.
// ---------------------------------------------------------------
#pragma once
#include <stdexcept>
#include <string>

namespace swynex {

enum class Zone { A, B, C };
enum class Priority { Low, Medium, High };

inline std::string toString(Zone z) {
    switch (z) {
        case Zone::A: return "A";
        case Zone::B: return "B";
        case Zone::C: return "C";
    }
    return "?";
}

inline std::string toString(Priority p) {
    switch (p) {
        case Priority::Low:    return "low";
        case Priority::Medium: return "medium";
        case Priority::High:   return "high";
    }
    return "?";
}

inline Zone parseZone(const std::string& text) {
    if (text == "A") return Zone::A;
    if (text == "B") return Zone::B;
    if (text == "C") return Zone::C;
    throw std::invalid_argument("zone '" + text + "' is not one of A, B, C");
}

inline Priority parsePriority(const std::string& text) {
    if (text == "low")    return Priority::Low;
    if (text == "medium") return Priority::Medium;
    if (text == "high")   return Priority::High;
    throw std::invalid_argument("priority '" + text + "' is not one of low, medium, high");
}

}  // namespace swynex
