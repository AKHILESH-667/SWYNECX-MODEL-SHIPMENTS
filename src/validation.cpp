// validation.cpp
// Runs every validation case against the real loader and writes
//   validation/validation-results.csv   (same columns as validation-template.csv)
//   validation/evidence/Txx.txt         (raw observed details for each test)
// Run from the project root:  ./validation_runner
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

#include "swynex/csv_loader.hpp"

namespace {

struct TestCase {
    std::string id, name, inputPath;
    bool expectFatal;
    std::string expectFatalContains;  // used when expectFatal
    std::size_t expectAccepted, expectRejected;
    std::string expectReasonContains;  // optional, checked against first rejection
    int expectLine;                    // optional (-1 = skip): line of first rejection
};

std::string csvEscape(const std::string& s) {
    std::string out = "\"";
    for (char c : s) out += (c == '"') ? std::string("\"\"") : std::string(1, c);
    return out + "\"";
}

std::string describeExpected(const TestCase& t) {
    std::ostringstream o;
    if (t.expectFatal) {
        o << "fatal error containing '" << t.expectFatalContains << "'; no records produced";
    } else {
        o << "accepted=" << t.expectAccepted << ", rejected=" << t.expectRejected;
        if (!t.expectReasonContains.empty()) o << "; first reason contains '" << t.expectReasonContains << "'";
        if (t.expectLine > 0) o << " at line " << t.expectLine;
    }
    return o.str();
}

}  // namespace

int main() {
    const std::string in = "validation/inputs/";
    const std::vector<TestCase> tests = {
        {"T01", "Normal input (practice-data.csv, 24 rows)", "input/practice-data.csv", false, "", 24, 0, "", -1},
        {"T02", "Missing/empty input: completely empty file", in + "T02_empty_file.csv", true, "empty", 0, 0, "", -1},
        {"T03", "Constraint violation: weight 120 kg > capacity 82 kg", in + "T03_weight_exceeds_capacity.csv", false, "", 2, 1, "exceeds vehicle capacity", 3},
        {"T04", "Missing input: header but no data rows", in + "T04_header_only.csv", true, "no data rows", 0, 0, "", -1},
        {"T05", "Missing value: blank weight field", in + "T05_missing_weight.csv", false, "", 2, 1, "empty (missing value)", 3},
        {"T06", "Invalid values: negative weight, zone D, priority 'urgent', weight 'abc'", in + "T06_invalid_values.csv", false, "", 1, 4, "greater than 0", 2},
        {"T07", "Duplicate shipment_id", in + "T07_duplicate_id.csv", false, "", 1, 1, "duplicate shipment_id", 3},
        {"T08", "Wrong header names", in + "T08_wrong_header.csv", true, "header must be", 0, 0, "", -1},
        {"T10", "Input file does not exist", in + "does_not_exist.csv", true, "cannot open", 0, 0, "", -1},
    };

    std::ofstream results("validation/validation-results.csv");
    results << "test_id,test_case,expected,observed,pass_fail,evidence\n";
    int failed = 0;

    auto record = [&](const std::string& id, const std::string& name, const std::string& expected,
                      const std::string& observed, bool pass, const std::string& evidencePath) {
        results << id << ',' << csvEscape(name) << ',' << csvEscape(expected) << ',' << csvEscape(observed)
                << ',' << (pass ? "PASS" : "FAIL") << ',' << csvEscape(evidencePath) << '\n';
        std::cout << (pass ? "[PASS] " : "[FAIL] ") << id << "  " << name << '\n';
        if (!pass) ++failed;
    };

    std::vector<std::pair<std::string, swynex::LoadResult>> cache;
    for (const auto& t : tests) {
        const swynex::LoadResult r = swynex::loadShipmentsFromFile(t.inputPath);
        cache.push_back({t.id, r});

        std::ostringstream observed, evidence;
        evidence << "Test " << t.id << ": " << t.name << "\nInput file: " << t.inputPath << "\n";
        bool pass = false;
        if (r.fatal) {
            observed << "fatal error: " << r.fatalMessage << "; accepted=" << r.records.size();
            pass = t.expectFatal && r.fatalMessage.find(t.expectFatalContains) != std::string::npos &&
                   r.records.empty();
            evidence << "FATAL: " << r.fatalMessage << "\n";
        } else {
            observed << "accepted=" << r.records.size() << ", rejected=" << r.errors.size();
            if (!r.errors.empty()) observed << "; first reason: " << r.errors[0].reason << " (line " << r.errors[0].line << ")";
            pass = !t.expectFatal && r.records.size() == t.expectAccepted && r.errors.size() == t.expectRejected;
            if (pass && !t.expectReasonContains.empty())
                pass = r.errors[0].reason.find(t.expectReasonContains) != std::string::npos;
            if (pass && t.expectLine > 0) pass = static_cast<int>(r.errors[0].line) == t.expectLine;
            evidence << "Data rows read: " << r.dataRows << "\nAccepted: " << r.records.size() << "\n";
            for (const auto& e : r.errors)
                evidence << "REJECTED line " << e.line << " [" << e.raw << "] -> " << e.reason << "\n";
        }
        std::ofstream(("validation/evidence/" + t.id + ".txt").c_str()) << evidence.str();
        record(t.id, t.name, describeExpected(t), observed.str(), pass, "validation/evidence/" + t.id + ".txt");
    }

    // T09: totals cross-check. Expected values were calculated independently
    // with Python on the same file (see README, "How expected values were obtained").
    {
        const auto& r = cache[0].second;  // T01 result
        double total = 0;
        std::map<std::string, int> zones, prios;
        for (const auto& rec : r.records) {
            total += rec.shipment().weight().value();
            ++zones[swynex::toString(rec.shipment().zone())];
            ++prios[swynex::toString(rec.shipment().priority())];
        }
        std::ostringstream observed;
        observed << "total=" << total << " kg; zones A=" << zones["A"] << " B=" << zones["B"] << " C=" << zones["C"]
                 << "; priorities high=" << prios["high"] << " medium=" << prios["medium"] << " low=" << prios["low"];
        const std::string expected =
            "total=221 kg; zones A=9 B=7 C=8; priorities high=10 medium=6 low=8";
        std::ofstream("validation/evidence/T09.txt") << "Test T09: totals cross-check on practice-data.csv\n"
                                                       << "Expected (independent Python calc): " << expected << "\n"
                                                       << "Observed (C++ model)              : " << observed.str() << "\n";
        record("T09", "Totals cross-check on practice-data.csv (independent calculation)", expected,
               observed.str(), observed.str() == expected, "validation/evidence/T09.txt");
    }

    std::cout << (failed == 0 ? "\nALL VALIDATION CASES PASSED\n" : "\nSOME VALIDATION CASES FAILED\n");
    return failed == 0 ? 0 : 1;
}
