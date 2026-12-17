// vehicle.hpp
// ---------------------------------------------------------------
// Vehicle = a carrier with a maximum load, measured in kilograms.
// The CSV only gives `vehicle_capacity`, no vehicle id, so the
// Vehicle class stores just the capacity (assumption A2 in README).
// ---------------------------------------------------------------
#pragma once
#include "swynex/shipment.hpp"
#include "swynex/units.hpp"

namespace swynex {

class Vehicle {
public:
    explicit Vehicle(Kilograms capacity) : capacity_(capacity) {
        // Constraint C3: capacity must be strictly positive
        if (!(capacity_ > Kilograms(0.0))) {
            throw std::invalid_argument("vehicle_capacity must be greater than 0 kg");
        }
    }

    Kilograms capacity() const { return capacity_; }

    // true when the shipment is not heavier than the capacity
    bool canCarry(const Shipment& shipment) const { return shipment.weight() <= capacity_; }

    // how many kg are still free after loading this shipment
    Kilograms remainingAfter(const Shipment& shipment) const {
        return Kilograms(capacity_.value() - shipment.weight().value());
    }

private:
    Kilograms capacity_;
};

}  // namespace swynex
