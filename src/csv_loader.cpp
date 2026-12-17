#include "swynex/csv_loader.hpp"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>

namespace swynex {
namespace {

const char* const kHeader[5] = {"shipment_id", "zone", "weight", "priority", "vehicle_capacity"};

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    const auto e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// Simple splitter: fields separated by commas. (Quoted fields are NOT
// supported - listed under Limitations in the README.)
std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    std::istringstream ss(line);
    while (std::getline(ss, cur, ',')) out.push_back(trim(cur));
    if (!line.empty() && line.back() == ',') out.push_back("");  // trailing empty field
    return out;
}

// Strict number parsing: whole text must be a number ("12abc" is rejected).
double parseNumber(const std::string& field, const std::string& text) {
    char* end = nullptr;
    const double v = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0') {
        throw std::invalid_argument(field + " '" + text + "' is not a valid number");
    }
    return v;
}

}  // namespace

LoadResult loadShipments(std::istream& in) {
    LoadResult result;
    std::string line;
    std::size_t lineNo = 0;

    // ---- header ----
    if (!std::getline(in, line)) {
        result.fatal = true;
        result.fatalMessage = "input is empty: no header line found";
        return result;
    }
    ++lineNo;
    if (line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);  // UTF-8 BOM
    const auto header = split(trim(line));
    bool headerOk = header.size() == 5;
    for (std::size_t i = 0; headerOk && i < 5; ++i) headerOk = (header[i] == kHeader[i]);
    if (!headerOk) {
        result.fatal = true;
        result.fatalMessage =
            "header must be exactly: shipment_id,zone,weight,priority,vehicle_capacity";
        return result;
    }

    // ---- data rows ----
    std::set<std::string> seenIds;
    while (std::getline(in, line)) {
        ++lineNo;
        if (trim(line).empty()) continue;  // ignore blank lines (e.g. trailing newline)
        ++result.dataRows;
        try {
            const auto f = split(trim(line));
            if (f.size() != 5) {
                throw std::invalid_argument("expected 5 fields but found " + std::to_string(f.size()));
            }
            for (int i = 0; i < 5; ++i) {
                if (f[i].empty()) {
                    throw std::invalid_argument(std::string("field '") + kHeader[i] +
                                                "' is empty (missing value)");
                }
            }
            Shipment shipment(f[0], parseZone(f[1]), Kilograms(parseNumber("weight", f[2])),
                              parsePriority(f[3]));
            Vehicle vehicle(Kilograms(parseNumber("vehicle_capacity", f[4])));
            ShipmentRecord record(shipment, vehicle);  // enforces weight <= capacity
            if (!seenIds.insert(record.shipment().id()).second) {
                throw std::invalid_argument("duplicate shipment_id '" + record.shipment().id() + "'");
            }
            result.records.push_back(record);
        } catch (const std::exception& e) {
            result.errors.push_back({lineNo, e.what(), trim(line)});
        }
    }

    if (result.dataRows == 0) {
        result.fatal = true;
        result.fatalMessage = "input has a header but no data rows";
    }
    return result;
}

LoadResult loadShipmentsFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        LoadResult r;
        r.fatal = true;
        r.fatalMessage = "cannot open input file: " + path;
        return r;
    }
    return loadShipments(file);
}

bool writeWorkingCsv(const std::vector<ShipmentRecord>& records, const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;
    out << "shipment_id,zone,weight_kg,priority,vehicle_capacity_kg,utilisation_percent\n";
    for (const auto& r : records) {
        out << r.shipment().id() << ',' << toString(r.shipment().zone()) << ','
            << r.shipment().weight().value() << ',' << toString(r.shipment().priority()) << ','
            << r.vehicle().capacity().value() << ',' << std::fixed << std::setprecision(2)
            << r.utilisationPercent() << std::defaultfloat << '\n';
    }
    return true;
}

bool writeRejectsCsv(const std::vector<RowError>& errors, const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;
    out << "line,reason,raw_row\n";
    for (const auto& e : errors) out << e.line << ",\"" << e.reason << "\",\"" << e.raw << "\"\n";
    return true;
}

}  // namespace swynex
