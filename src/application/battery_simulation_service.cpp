#include "bms/application/battery_simulation_service.hpp"

namespace bms::application
{

BatterySimulationService::BatterySimulationService(
    domain::BatterySimulator &simulator,
    BatteryPublisher &publisher) noexcept
    : simulator_(simulator),
      publisher_(publisher)
{
}

domain::BatteryState BatterySimulationService::publish_next(
    domain::OperatingMode mode)
{
    domain::BatteryState state = simulator_.advance(mode);
    publisher_.publish(state);
    return state;
}

} // namespace bms::application
