// shipment.hpp
// ---------------------------------------------------------------
// Shipment = one parcel/load that must be moved.
// Fields (see data-dictionary.csv):
//   shipment_id -> id_      (text, e.g. SHIPMENT-0001, kept as text)
//   zone        -> zone_    (A, B or C)
//   weight      -> weight_  (kilograms - assumption A1 in README)
//   priority    -> priority_(low / medium / high)
// The constructor validates everything, so an invalid Shipment
// object can never exist ("make illegal states unrepresentable").
// ---------------------------------------------------------------
#pragma once
#include <regex>
#include <string>
#include <utility>

#include "swynex/enums.hpp"
#include "swynex/units.hpp"

namespace swynex {

class Shipment {
public:
    Shipment(std::string id, Zone zone, Kilograms weight, Priority priority)
        : id_(std::move(id)), zone_(zone), weight_(weight), priority_(priority) {
        // Constraint C1: id must look like SHIPMENT-0001
        static const std::regex idPattern("^SHIPMENT-[0-9]{4}$");
        if (!std::regex_match(id_, idPattern)) {
            throw std::invalid_argument("shipment_id '" + id_ + "' must match SHIPMENT-NNNN");
        }
        // Constraint C2: weight must be strictly positive
        if (!(weight_ > Kilograms(0.0))) {
            throw std::invalid_argument("weight must be greater than 0 kg");
        }
    }

    const std::string& id() const { return id_; }
    Zone zone() const { return zone_; }
    Kilograms weight() const { return weight_; }
    Priority priority() const { return priority_; }

private:
    std::string id_;
    Zone zone_;
    Kilograms weight_;
    Priority priority_;
};

}  // namespace swynex
