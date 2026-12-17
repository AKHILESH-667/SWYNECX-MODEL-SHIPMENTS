# Task 01 – Model shipments (C++ Developer Internship, Swynex)

**Author:** Akhilesh
**Language / standard:** C++17 (tested with g++ 13.3)
**Data:** `input/practice-data.csv` (24 records, 5 fields) – fictional practice data, no personal or real client data.

## 1. What this project does
It defines a **class model** for shipments and vehicles with **explicit units (kilograms)**,
loads `practice-data.csv` into that model, validates every row, and writes a working output
plus a list of rejected rows. A separate validation runner proves the model works with
**10 validation cases** (expected result, observed result, evidence).

## 2. Class model

```
 Kilograms  (units.hpp)            Zone {A,B,C}   Priority {low,medium,high}  (enums.hpp)
     |                                   |                    |
     +-----------+-----------------------+--------------------+
                 |                                            |
          Shipment (shipment.hpp)                     Vehicle (vehicle.hpp)
          id, zone, weight[kg], priority              capacity[kg]
          checks: id format, weight > 0               checks: capacity > 0
                 \                                    /
                  \                                  /
                   ShipmentRecord (shipment_record.hpp)
                   = Shipment + Vehicle (one CSV row)
                   check: weight <= capacity
                   utilisationPercent()
                                |
                       csv_loader (csv_loader.hpp/.cpp)
                       loadShipments() -> LoadResult { records, errors, fatal }
```

| Class | Field (CSV name) | Type | Unit | Rule |
|---|---|---|---|---|
| `Shipment` | `shipment_id` | `std::string` | – (text, kept as text) | must match `SHIPMENT-NNNN` |
| `Shipment` | `zone` | `enum class Zone` | – | `A`, `B` or `C` |
| `Shipment` | `weight` | `Kilograms` | **kg** | finite and > 0 |
| `Shipment` | `priority` | `enum class Priority` | – | `low`, `medium`, `high` |
| `Vehicle` | `vehicle_capacity` | `Kilograms` | **kg** | finite and > 0 |
| `ShipmentRecord` | – | Shipment + Vehicle | – | `weight <= vehicle_capacity` |

Design idea: the constructors validate their input, so an **invalid object can never exist**.
Units are part of the type (`Kilograms`), so a weight cannot be mixed up with another number.

## 3. Constraints (documented, used by validation)
| ID | Constraint |
|---|---|
| C1 | `shipment_id` matches `SHIPMENT-` + 4 digits; ids are unique |
| C2 | `weight` is a number greater than 0 |
| C3 | `vehicle_capacity` is a number greater than 0 |
| C4 | `weight` ≤ `vehicle_capacity` |
| C5 | `zone` ∈ {A,B,C}; `priority` ∈ {low,medium,high} (exact spelling) |
| C6 | no field may be empty – missing values are **never** replaced silently |

## 4. Assumptions and limitations
- **A1 – Unit:** `data-dictionary.csv` only says "fictional practice value" and gives no unit.
  I assumed **kilograms** for both `weight` and `vehicle_capacity`. To change the unit, edit only `units.hpp` and the CSV column names written by the loader.
- **A2 – Vehicle:** the CSV has no vehicle id, so each row carries its own vehicle capacity; `Vehicle` stores only capacity.
- **A3 – Zones/priorities:** only the values seen in the data dictionary/practice data are accepted.
- **L1:** the CSV reader does not support quoted fields containing commas (not needed for this data).
- **L2:** blank lines are ignored; rows are rejected, never auto-corrected.
- **L3:** this task is the **model** only – no allocation algorithm is included.

## 5. Setup and how to reproduce
Requirements: `g++` (C++17) and `make`.
```bash
make run          # builds both programs, runs the workflow and all validation cases
```
Or step by step:
```bash
make
mkdir -p output validation/evidence
./shipments_app input/practice-data.csv output     # original -> working output
./validation_runner                                # regenerates validation results + evidence
```
Without make: `g++ -std=c++17 -Iinclude src/main.cpp src/csv_loader.cpp -o shipments_app`
(Windows/MinGW works the same; use `shipments_app.exe`).

## 6. Original-to-output workflow
```
input/practice-data.csv (ORIGINAL, never modified)
        |  loadShipments(): parse -> validate (C1..C6) -> build ShipmentRecord objects
        v
output/practice-data-working.csv   accepted rows, units in column names (weight_kg ...)
                                   + utilisation_percent = weight / capacity * 100
output/rejected-rows.csv           rejected rows with line number and reason
                                   (header only here: 0 rows were rejected)
```
Original SHA-256: `8704ad8a84052c7643b8aa8f06dd7db05d1fece99fc2ef6f867038e7118e420a`
(identical to the supplied file). **Changes made to the data:** none to values; the working file only
renames columns to include units and adds `utilisation_percent`.

Result on practice data: 24 read, 24 accepted, 0 rejected, total weight 221 kg;
zones A=9, B=7, C=8; priorities high=10, medium=6, low=8.

## 7. Validation evidence
Full table: `validation/validation-results.csv` (same columns as `validation-template.csv`).
Raw evidence per test: `validation/evidence/Txx.txt`. Synthetic test inputs: `validation/inputs/`.

| ID | Case | Expected | Observed | Result |
|---|---|---|---|---|
| T01 | Normal input (24 rows) | accepted=24, rejected=0 | accepted=24, rejected=0 | PASS |
| T02 | Empty file | fatal error "empty" | fatal: input is empty | PASS |
| T03 | Constraint violation (120 kg > 82 kg) | 2 accepted, 1 rejected, line 3 | same; "weight 120 kg exceeds vehicle capacity 82 kg" | PASS |
| T04 | Header only | fatal "no data rows" | fatal: no data rows | PASS |
| T05 | Blank weight | 1 rejected, "empty (missing value)" | same, line 3 | PASS |
| T06 | Negative weight, zone D, priority urgent, weight abc | accepted=1, rejected=4 | same, 4 distinct reasons | PASS |
| T07 | Duplicate id | 1 rejected, "duplicate" | same, line 3 | PASS |
| T08 | Wrong header | fatal "header must be" | fatal: header must be exactly … | PASS |
| T09 | Totals cross-check | total=221 kg, zones 9/7/8, priorities 10/6/8 | identical | PASS |
| T10 | Input file missing | fatal "cannot open" | fatal: cannot open input file | PASS |

**How expected values were obtained:** T01/T09 totals were computed independently with Python
(`csv.DictReader`) on the same file (24 rows, 221 kg, A=9/B=7/C=8, high=10/medium=6/low=8).
Other expectations follow directly from the constraints C1–C6 and the hand-written synthetic inputs
(each synthetic file is a few lines and labelled by test id).

## 8. Folder structure
```
include/swynex/   units.hpp enums.hpp shipment.hpp vehicle.hpp shipment_record.hpp csv_loader.hpp
src/              csv_loader.cpp  main.cpp  validation.cpp
input/            practice-data.csv (original)  data-dictionary.csv
output/           practice-data-working.csv  rejected-rows.csv
validation/       validation-results.csv  validation-template.csv  inputs/  evidence/
Makefile  README.md
```
