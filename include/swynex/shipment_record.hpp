// shipment_record.hpp
// ---------------------------------------------------------------
// ShipmentRecord = one CSV row = a Shipment together with the
// Vehicle capacity given on that row. This class enforces the key
// business rule:
//   Constraint C4: shipment weight must be <= vehicle capacity.
// ---------------------------------------------------------------
#pragma once
#include <sstream>

#include "swynex/shipment.hpp"
#include "swynex/vehicle.hpp"

namespace swynex {

class ShipmentRecord {
public:
    ShipmentRecord(Shipment shipment, Vehicle vehicle)
        : shipment_(std::move(shipment)), vehicle_(vehicle) {
        if (!vehicle_.canCarry(shipment_)) {
            std::ostringstream msg;
            msg << "weight " << shipment_.weight().value() << " kg exceeds vehicle capacity "
                << vehicle_.capacity().value() << " kg";
            throw std::invalid_argument(msg.str());
        }
    }

    const Shipment& shipment() const { return shipment_; }
    const Vehicle& vehicle() const { return vehicle_; }

    // How full the vehicle is, in percent (0 - 100]
    double utilisationPercent() const {
        return shipment_.weight().value() / vehicle_.capacity().value() * 100.0;
    }

private:
    Shipment shipment_;
    Vehicle vehicle_;
};

}  // namespace swynex
