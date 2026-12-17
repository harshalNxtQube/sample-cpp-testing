#include "bms/adapters/console_battery_publisher.hpp"

#include <iomanip>
#include <ostream>

#include "bms/domain/battery_state.hpp"

namespace bms::adapters
{
namespace
{
class StreamFormatGuard
{
public:
    explicit StreamFormatGuard(std::ostream &stream)
        : stream_(stream),
          flags_(stream.flags()),
          precision_(stream.precision())
    {
    }

    ~StreamFormatGuard()
    {
        stream_.flags(flags_);
        stream_.precision(precision_);
    }

private:
    std::ostream &stream_;
    std::ios::fmtflags flags_;
    std::streamsize precision_;
};
}

ConsoleBatteryPublisher::ConsoleBatteryPublisher(
    std::ostream &output,
    domain::BatteryPackSpec pack)
    : output_(output),
      pack_(pack)
{
}

void ConsoleBatteryPublisher::publish(const domain::BatteryState &state)
{
    const StreamFormatGuard format_guard(output_);
    output_ << std::fixed << std::setprecision(2)
            << "DroneCAN BatteryInfo (console preview)\n"
            << "  Pack:                     " << pack_.series_cells << 'S'
            << pack_.parallel_cells << "P Li-ion, " << pack_.pack_capacity_ah()
            << " Ah / " << pack_.nominal_energy_wh() << " Wh nominal\n"
            << "  Mode:                     " << domain::to_string(state.mode)
            << '\n'
            << "  Simulated fault:          "
            << domain::to_string(state.injected_fault) << '\n'
            << "  Voltage:                  " << state.voltage_v << " V\n"
            << "  Current:                  " << state.current_a << " A\n"
            << "  Temperature:              ";
    if (state.temperature_sensor_fault)
    {
        output_ << "SENSOR FAULT (simulated value "
                << state.temperature_c << " C)\n";
    }
    else
    {
        output_ << state.temperature_c + 273.15f << " K ("
                << state.temperature_c << " C)\n";
    }

    output_ << "  Cell voltage range:       " << state.cell_voltage_min_v
            << " - " << state.cell_voltage_max_v << " V\n"
            << "  Average power (10 sec):   " << state.average_power_10sec_w
            << " W\n"
            << "  Remaining capacity:       " << state.remaining_capacity_wh
            << " Wh\n"
            << "  Full charge capacity:     " << state.full_charge_capacity_wh
            << " Wh\n"
            << "  State of charge:          "
            << static_cast<unsigned>(state.soc_percent) << " %\n"
            << "  State of health:          "
            << static_cast<unsigned>(state.soh_percent) << " %\n"
            << "  Status flags:             0x" << std::hex
            << domain::status_flags(state) << std::dec << '\n'
            << "  Battery fault:            "
            << (state.battery_fault ? "yes" : "no") << '\n'
            << "  BMS / sensor error:       "
            << (state.bms_error ? "yes" : "no") << '\n'
            << "  Battery ID:               0\n\n";
}

} // namespace bms::adapters
