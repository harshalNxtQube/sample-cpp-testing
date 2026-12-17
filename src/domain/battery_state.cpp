#include "bms/domain/battery_state.hpp"

namespace bms::domain
{
namespace
{
constexpr std::uint16_t bits(BatteryStatusFlag flag) noexcept
{
    return static_cast<std::uint16_t>(flag);
}
}

std::uint16_t status_flags(const BatteryState &state) noexcept
{
    std::uint16_t result = 0;
    if (state.battery_in_use)
        result |= bits(BatteryStatusFlag::InUse);
    if (state.charging)
        result |= bits(BatteryStatusFlag::Charging);
    if (state.charged)
        result |= bits(BatteryStatusFlag::Charged);
    if (state.needs_service)
        result |= bits(BatteryStatusFlag::NeedService);
    if (state.battery_fault)
        result |= bits(BatteryStatusFlag::BatteryFault);
    if (state.temperature_high)
        result |= bits(BatteryStatusFlag::Overheat);
    if (state.temperature_low)
        result |= bits(BatteryStatusFlag::Cold);
    if (state.overload)
        result |= bits(BatteryStatusFlag::Overload);
    if (state.bms_error)
        result |= bits(BatteryStatusFlag::BmsError);
    return result;
}

std::string_view to_string(OperatingMode mode) noexcept
{
    switch (mode)
    {
    case OperatingMode::Idle:
        return "idle";
    case OperatingMode::Charging:
        return "charging";
    case OperatingMode::Discharging:
        return "discharging";
    }
    return "unknown";
}

std::string_view to_string(InjectedFault fault) noexcept
{
    switch (fault)
    {
    case InjectedFault::None:
        return "none";
    case InjectedFault::OverTemperature:
        return "over-temperature";
    case InjectedFault::UnderTemperature:
        return "under-temperature";
    case InjectedFault::Overcurrent:
        return "overcurrent";
    case InjectedFault::LowVoltage:
        return "low-voltage";
    case InjectedFault::CellImbalance:
        return "cell-imbalance";
    case InjectedFault::SensorFailure:
        return "sensor-failure";
    case InjectedFault::BmsFailure:
        return "bms-failure";
    }
    return "unknown";
}

} // namespace bms::domain
