#include "bms/domain/battery_spec.hpp"

namespace bms::domain
{

float BatteryPackSpec::pack_capacity_ah() const noexcept
{
    return static_cast<float>(parallel_cells) * cell_capacity_ah;
}

float BatteryPackSpec::nominal_energy_wh() const noexcept
{
    return static_cast<float>(series_cells) * nominal_cell_voltage_v *
           pack_capacity_ah();
}

float BatteryPackSpec::pack_internal_resistance_ohm() const noexcept
{
    return static_cast<float>(series_cells) * cell_internal_resistance_ohm /
           static_cast<float>(parallel_cells);
}

} // namespace bms::domain
