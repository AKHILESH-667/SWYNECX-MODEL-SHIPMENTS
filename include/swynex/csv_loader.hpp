// csv_loader.hpp
// ---------------------------------------------------------------
// Reads practice-data.csv into ShipmentRecord objects.
// Rule from the learning guide: "do not silently replace missing
// values". So a bad row is NEVER repaired or defaulted - it is
// rejected and written to the rejects list with a reason.
// ---------------------------------------------------------------
#pragma once
#include <cstddef>
#include <istream>
#include <string>
#include <vector>

#include "swynex/shipment_record.hpp"

namespace swynex {

struct RowError {
    std::size_t line;    // line number in the file (header = line 1)
    std::string reason;  // why it was rejected
    std::string raw;     // original text of the row
};

struct LoadResult {
    std::vector<ShipmentRecord> records;  // accepted rows
    std::vector<RowError> errors;         // rejected rows
    bool fatal = false;                   // true if the whole file is unusable
    std::string fatalMessage;             // reason when fatal == true
    std::size_t dataRows = 0;             // number of data rows seen
};

LoadResult loadShipments(std::istream& in);
LoadResult loadShipmentsFromFile(const std::string& path);

// Output helpers (the "working output" of the workflow)
bool writeWorkingCsv(const std::vector<ShipmentRecord>& records, const std::string& path);
bool writeRejectsCsv(const std::vector<RowError>& errors, const std::string& path);

}  // namespace swynex
