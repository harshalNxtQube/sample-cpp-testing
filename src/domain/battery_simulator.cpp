#include "bms/domain/battery_simulator.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <stdexcept>

namespace bms::domain
{
namespace
{
struct VoltagePoint
{
    float soc_percent;
    float voltage_v;
};

float open_circuit_cell_voltage(float soc_percent,
                                const BatteryPackSpec &pack)
{
    const VoltagePoint curve[] = {
        {0.0f, pack.minimum_cell_voltage_v},
        {5.0f, pack.cell_voltage_at_5pct_v},
        {20.0f, pack.cell_voltage_at_20pct_v},
        {80.0f, pack.cell_voltage_at_80pct_v},
        {95.0f, pack.cell_voltage_at_95pct_v},
        {100.0f, pack.maximum_cell_voltage_v}
    };

    for (std::size_t i = 1; i < sizeof(curve) / sizeof(curve[0]); ++i)
    {
        if (soc_percent <= curve[i].soc_percent)
        {
            const float fraction =
                (soc_percent - curve[i - 1].soc_percent) /
                (curve[i].soc_percent - curve[i - 1].soc_percent);
            return curve[i - 1].voltage_v +
                   fraction * (curve[i].voltage_v - curve[i - 1].voltage_v);
        }
    }
    return pack.maximum_cell_voltage_v;
}

bool fault_causes_battery_fault(InjectedFault fault) noexcept
{
    return fault == InjectedFault::OverTemperature ||
           fault == InjectedFault::UnderTemperature ||
           fault == InjectedFault::Overcurrent ||
           fault == InjectedFault::LowVoltage ||
           fault == InjectedFault::CellImbalance;
}

bool all_finite(std::initializer_list<float> values) noexcept
{
    return std::all_of(values.begin(), values.end(),
                       [](float value) { return std::isfinite(value); });
}
}

BatterySimulator::BatterySimulator(BatteryPackSpec pack,
                                   SimulationProfile profile,
                                   InjectedFault fault)
    : pack_(pack),
      profile_(profile),
      fault_(fault),
      soc_percent_(profile.initial_soc_percent),
      temperature_c_(profile.ambient_temperature_c)
{
    validate_configuration();
}

void BatterySimulator::validate_configuration() const
{
    if (!all_finite({
            pack_.cell_capacity_ah,
            pack_.nominal_cell_voltage_v,
            pack_.minimum_cell_voltage_v,
            pack_.cell_voltage_at_5pct_v,
            pack_.cell_voltage_at_20pct_v,
            pack_.cell_voltage_at_80pct_v,
            pack_.cell_voltage_at_95pct_v,
            pack_.maximum_cell_voltage_v,
            pack_.cell_internal_resistance_ohm}) ||
        pack_.series_cells == 0 || pack_.parallel_cells == 0 ||
        pack_.cell_capacity_ah <= 0.0f ||
        pack_.minimum_cell_voltage_v <= 0.0f ||
        pack_.nominal_cell_voltage_v <= pack_.minimum_cell_voltage_v ||
        pack_.maximum_cell_voltage_v <= pack_.nominal_cell_voltage_v ||
        pack_.minimum_cell_voltage_v >= pack_.cell_voltage_at_5pct_v ||
        pack_.cell_voltage_at_20pct_v >= pack_.nominal_cell_voltage_v ||
        pack_.nominal_cell_voltage_v >= pack_.cell_voltage_at_80pct_v ||
        pack_.cell_voltage_at_5pct_v >= pack_.cell_voltage_at_20pct_v ||
        pack_.cell_voltage_at_20pct_v >= pack_.cell_voltage_at_80pct_v ||
        pack_.cell_voltage_at_80pct_v >= pack_.cell_voltage_at_95pct_v ||
        pack_.cell_voltage_at_95pct_v >= pack_.maximum_cell_voltage_v ||
        pack_.cell_internal_resistance_ohm < 0.0f ||
        pack_.state_of_health_percent == 0 ||
        pack_.state_of_health_percent > 100)
    {
        throw std::invalid_argument("Invalid battery pack specification");
    }

    const float capacity_ah = pack_.pack_capacity_ah();
    const float nominal_energy_wh = pack_.nominal_energy_wh();
    const float pack_resistance = pack_.pack_internal_resistance_ohm();
    if (!std::isfinite(capacity_ah) || capacity_ah <= 0.0f ||
        !std::isfinite(nominal_energy_wh) || nominal_energy_wh <= 0.0f ||
        !std::isfinite(pack_resistance))
    {
        throw std::invalid_argument("Battery pack specification overflows");
    }

    if (!all_finite({
            profile_.initial_soc_percent,
            profile_.charging_current_a,
            profile_.discharging_current_a,
            profile_.overload_current_limit_a,
            profile_.overcurrent_fault_current_a,
            profile_.ambient_temperature_c,
            profile_.thermal_resistance_c_per_w,
            profile_.thermal_time_constant_seconds,
            profile_.step_seconds,
            profile_.charging_temperature_low_c,
            profile_.charging_temperature_high_c,
            profile_.discharging_temperature_low_c,
            profile_.discharging_temperature_high_c,
            profile_.overtemperature_fault_c,
            profile_.undertemperature_fault_c,
            profile_.low_voltage_fault_soc_percent,
            profile_.cell_imbalance_delta_v}) ||
        profile_.initial_soc_percent < 0.0f ||
        profile_.initial_soc_percent > 100.0f ||
        profile_.charging_current_a <= 0.0f ||
        profile_.discharging_current_a <= 0.0f ||
        profile_.overload_current_limit_a <=
            std::max(profile_.charging_current_a, profile_.discharging_current_a) ||
        profile_.overcurrent_fault_current_a <=
            profile_.overload_current_limit_a ||
        profile_.thermal_resistance_c_per_w < 0.0f ||
        profile_.thermal_time_constant_seconds <= 0.0f ||
        profile_.step_seconds <= 0.0f ||
        profile_.charging_temperature_low_c >=
            profile_.charging_temperature_high_c ||
        profile_.discharging_temperature_low_c >=
            profile_.discharging_temperature_high_c ||
        profile_.overtemperature_fault_c <=
            std::max(profile_.charging_temperature_high_c,
                     profile_.discharging_temperature_high_c) ||
        profile_.undertemperature_fault_c >=
            std::min(profile_.charging_temperature_low_c,
                     profile_.discharging_temperature_low_c) ||
        profile_.low_voltage_fault_soc_percent < 0.0f ||
        profile_.low_voltage_fault_soc_percent > 100.0f ||
        profile_.cell_imbalance_delta_v < 0.0f)
    {
        throw std::invalid_argument("Invalid battery simulation profile");
    }

    const float peak_current =
        std::max(profile_.overcurrent_fault_current_a,
                 std::max(profile_.charging_current_a,
                          profile_.discharging_current_a));
    const float peak_voltage =
        pack_.maximum_cell_voltage_v * static_cast<float>(pack_.series_cells);
    const float peak_heat =
        peak_current * peak_current * pack_resistance *
        profile_.thermal_resistance_c_per_w;
    if (!std::isfinite(peak_current * peak_voltage) ||
        !std::isfinite(peak_heat) ||
        !std::isfinite(profile_.ambient_temperature_c + peak_heat))
    {
        throw std::invalid_argument("Battery simulation profile overflows");
    }

    switch (fault_)
    {
    case InjectedFault::None:
    case InjectedFault::OverTemperature:
    case InjectedFault::UnderTemperature:
    case InjectedFault::Overcurrent:
    case InjectedFault::LowVoltage:
    case InjectedFault::CellImbalance:
    case InjectedFault::SensorFailure:
    case InjectedFault::BmsFailure:
        break;
    default:
        throw std::invalid_argument("Unknown injected battery fault");
    }
}

BatteryState BatterySimulator::advance(OperatingMode mode)
{
    if (mode != OperatingMode::Idle &&
        mode != OperatingMode::Charging &&
        mode != OperatingMode::Discharging)
    {
        throw std::invalid_argument("Unknown battery operating mode");
    }

    float current_a = 0.0f;
    if (mode == OperatingMode::Charging)
        current_a = -profile_.charging_current_a;
    else if (mode == OperatingMode::Discharging)
        current_a = profile_.discharging_current_a;

    if (fault_ == InjectedFault::Overcurrent)
        current_a = profile_.overcurrent_fault_current_a;

    if (fault_ == InjectedFault::LowVoltage)
    {
        soc_percent_ = profile_.low_voltage_fault_soc_percent;
    }
    else
    {
        const float effective_capacity_ah =
            pack_.pack_capacity_ah() * pack_.state_of_health_percent / 100.0f;
        soc_percent_ -= current_a / effective_capacity_ah * 100.0f *
                        profile_.step_seconds / 3600.0f;
        soc_percent_ = std::clamp(soc_percent_, 0.0f, 100.0f);
        if (fault_ != InjectedFault::Overcurrent &&
            ((current_a < 0.0f && soc_percent_ >= 100.0f) ||
             (current_a > 0.0f && soc_percent_ <= 0.0f)))
        {
            current_a = 0.0f;
        }
    }

    const float pack_resistance = pack_.pack_internal_resistance_ohm();
    const float heat_w = current_a * current_a * pack_resistance;
    const float thermal_target =
        profile_.ambient_temperature_c +
        heat_w * profile_.thermal_resistance_c_per_w;
    temperature_c_ += (thermal_target - temperature_c_) *
                      (1.0f - std::exp(-profile_.step_seconds /
                                       profile_.thermal_time_constant_seconds));

    if (fault_ == InjectedFault::OverTemperature)
        temperature_c_ = profile_.overtemperature_fault_c;
    else if (fault_ == InjectedFault::UnderTemperature)
        temperature_c_ = profile_.undertemperature_fault_c;

    const float open_circuit_voltage =
        open_circuit_cell_voltage(soc_percent_, pack_) * pack_.series_cells;
    const float pack_voltage = std::clamp(
        open_circuit_voltage - current_a * pack_resistance,
        pack_.minimum_cell_voltage_v * pack_.series_cells,
        pack_.maximum_cell_voltage_v * pack_.series_cells);
    const float average_cell_voltage =
        pack_voltage / static_cast<float>(pack_.series_cells);
    const float power_w = pack_voltage * current_a;

    power_sample_sum_w_ -= power_samples_[power_sample_index_];
    power_samples_[power_sample_index_] = power_w;
    power_sample_sum_w_ += power_w;
    power_sample_index_ = (power_sample_index_ + 1) % power_samples_.size();
    power_sample_count_ = std::min(power_sample_count_ + 1,
                                   power_samples_.size());

    BatteryState state;
    state.voltage_v = pack_voltage;
    state.current_a = current_a;
    state.temperature_c = temperature_c_;
    state.full_charge_capacity_wh =
        pack_.nominal_energy_wh() * pack_.state_of_health_percent / 100.0f;
    state.remaining_capacity_wh =
        state.full_charge_capacity_wh * soc_percent_ / 100.0f;
    state.average_power_10sec_w =
        power_sample_sum_w_ / static_cast<float>(power_sample_count_);
    state.cell_voltage_min_v = average_cell_voltage;
    state.cell_voltage_max_v = average_cell_voltage;
    state.soc_percent = static_cast<std::uint8_t>(std::lround(soc_percent_));
    state.soh_percent =
        static_cast<std::uint8_t>(pack_.state_of_health_percent);
    state.mode = mode;
    state.injected_fault = fault_;
    state.battery_in_use = current_a > 0.0f;
    state.charging = current_a < 0.0f;
    state.charged = soc_percent_ >= 99.9f;
    state.temperature_high =
        temperature_c_ >= (mode == OperatingMode::Charging
                               ? profile_.charging_temperature_high_c
                               : profile_.discharging_temperature_high_c);
    state.temperature_low =
        temperature_c_ <= (mode == OperatingMode::Charging
                               ? profile_.charging_temperature_low_c
                               : profile_.discharging_temperature_low_c);
    state.overload = std::fabs(current_a) > profile_.overload_current_limit_a;
    state.battery_fault = fault_causes_battery_fault(fault_);
    state.bms_error = fault_ == InjectedFault::SensorFailure ||
                      fault_ == InjectedFault::BmsFailure;
    state.temperature_sensor_fault = fault_ == InjectedFault::SensorFailure;
    state.cell_imbalance = fault_ == InjectedFault::CellImbalance;
    state.needs_service = fault_ != InjectedFault::None ||
                          state.soh_percent < 90;

    if (state.cell_imbalance)
    {
        state.cell_voltage_min_v -= profile_.cell_imbalance_delta_v;
        state.cell_voltage_max_v += profile_.cell_imbalance_delta_v;
    }

    return state;
}

} // namespace bms::domain
