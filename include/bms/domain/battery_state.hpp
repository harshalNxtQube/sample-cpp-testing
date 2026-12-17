#pragma once

#include <cstdint>
#include <string_view>

namespace bms::domain
{

enum class OperatingMode
{
    Idle,
    Charging,
    Discharging
};

enum class InjectedFault
{
    None,
    OverTemperature,
    UnderTemperature,
    Overcurrent,
    LowVoltage,
    CellImbalance,
    SensorFailure,
    BmsFailure
};

enum class BatteryStatusFlag : std::uint16_t
{
    InUse = 1U << 0,
    Charging = 1U << 1,
    Charged = 1U << 2,
    NeedService = 1U << 3,
    BatteryFault = 1U << 4,
    Overheat = 1U << 5,
    Cold = 1U << 6,
    Overload = 1U << 7,
    BmsError = 1U << 8
};

struct BatteryState
{
    float voltage_v{};
    float current_a{};
    float temperature_c{};
    float remaining_capacity_wh{};
    float full_charge_capacity_wh{};
    float average_power_10sec_w{};
    float cell_voltage_min_v{};
    float cell_voltage_max_v{};
    std::uint8_t soc_percent{};
    std::uint8_t soh_percent{};
    OperatingMode mode{OperatingMode::Idle};
    InjectedFault injected_fault{InjectedFault::None};
    bool battery_in_use{};
    bool charging{};
    bool charged{};
    bool temperature_high{};
    bool temperature_low{};
    bool overload{};
    bool battery_fault{};
    bool bms_error{};
    bool temperature_sensor_fault{};
    bool cell_imbalance{};
    bool needs_service{};
};

std::uint16_t status_flags(const BatteryState &state) noexcept;
std::string_view to_string(OperatingMode mode) noexcept;
std::string_view to_string(InjectedFault fault) noexcept;

} // namespace bms::domain
