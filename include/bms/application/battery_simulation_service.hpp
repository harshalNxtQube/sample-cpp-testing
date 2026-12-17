#pragma once

#include "bms/application/battery_publisher.hpp"
#include "bms/domain/battery_simulator.hpp"

namespace bms::application
{

class BatterySimulationService
{
public:
    BatterySimulationService(domain::BatterySimulator &simulator,
                             BatteryPublisher &publisher) noexcept;

    domain::BatteryState publish_next(domain::OperatingMode mode);

private:
    domain::BatterySimulator &simulator_;
    BatteryPublisher &publisher_;
};

} // namespace bms::application
