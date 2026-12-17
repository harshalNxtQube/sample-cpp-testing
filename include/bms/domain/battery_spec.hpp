#pragma once

namespace bms::domain
{

struct BatteryPackSpec
{
    unsigned series_cells{6};
    unsigned parallel_cells{3};
    float cell_capacity_ah{5.0f};
    float nominal_cell_voltage_v{3.6f};
    float minimum_cell_voltage_v{2.5f};
    float cell_voltage_at_5pct_v{2.95f};
    float cell_voltage_at_20pct_v{3.325f};
    float cell_voltage_at_80pct_v{3.655f};
    float cell_voltage_at_95pct_v{4.03f};
    float maximum_cell_voltage_v{4.2f};
    float cell_internal_resistance_ohm{0.015f};
    unsigned state_of_health_percent{100};

    float pack_capacity_ah() const noexcept;
    float nominal_energy_wh() const noexcept;
    float pack_internal_resistance_ohm() const noexcept;
};

struct SimulationProfile
{
    float initial_soc_percent{60.0f};
    float charging_current_a{7.5f};
    float discharging_current_a{15.0f};
    float overload_current_limit_a{30.0f};
    float overcurrent_fault_current_a{45.0f};
    float ambient_temperature_c{23.0f};
    float thermal_resistance_c_per_w{1.5f};
    float thermal_time_constant_seconds{180.0f};
    float step_seconds{1.0f};
    float charging_temperature_low_c{0.0f};
    float charging_temperature_high_c{45.0f};
    float discharging_temperature_low_c{-20.0f};
    float discharging_temperature_high_c{60.0f};
    float overtemperature_fault_c{65.0f};
    float undertemperature_fault_c{-25.0f};
    float low_voltage_fault_soc_percent{1.0f};
    float cell_imbalance_delta_v{0.15f};
};

} // namespace bms::domain
