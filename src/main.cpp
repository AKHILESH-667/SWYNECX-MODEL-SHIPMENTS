// main.cpp - the "original-to-output" workflow
//   input/practice-data.csv  --(load + validate)-->  output/practice-data-working.csv
//                                                    output/rejected-rows.csv
// Usage:  ./shipments_app <input.csv> <output_dir>
// Exit codes: 0 = all rows accepted, 1 = file unusable, 2 = some rows rejected
#include <iostream>
#include <map>

#include "swynex/csv_loader.hpp"

int main(int argc, char** argv) {
    const std::string input = (argc > 1) ? argv[1] : "input/practice-data.csv";
    const std::string outDir = (argc > 2) ? argv[2] : "output";

    const swynex::LoadResult result = swynex::loadShipmentsFromFile(input);
    if (result.fatal) {
        std::cerr << "ERROR: " << result.fatalMessage << '\n';
        return 1;
    }

    swynex::writeWorkingCsv(result.records, outDir + "/practice-data-working.csv");
    swynex::writeRejectsCsv(result.errors, outDir + "/rejected-rows.csv");

    double total = 0;
    std::map<std::string, int> perZone, perPriority;
    for (const auto& r : result.records) {
        total += r.shipment().weight().value();
        ++perZone[swynex::toString(r.shipment().zone())];
        ++perPriority[swynex::toString(r.shipment().priority())];
    }

    std::cout << "Input file      : " << input << '\n'
              << "Data rows read  : " << result.dataRows << '\n'
              << "Accepted        : " << result.records.size() << '\n'
              << "Rejected        : " << result.errors.size() << '\n'
              << "Total weight    : " << total << " kg\n";
    for (const auto& z : perZone) std::cout << "Zone " << z.first << "          : " << z.second << " shipments\n";
    for (const auto& p : perPriority) std::cout << "Priority " << p.first << " : " << p.second << " shipments\n";
    for (const auto& e : result.errors) std::cout << "REJECTED line " << e.line << ": " << e.reason << '\n';

    return result.errors.empty() ? 0 : 2;
}
