#pragma once

#include <array>
#include <cstddef>

#include "bms/domain/battery_spec.hpp"
#include "bms/domain/battery_state.hpp"

namespace bms::domain
{

class BatterySimulator
{
public:
    explicit BatterySimulator(
        BatteryPackSpec pack = {},
        SimulationProfile profile = {},
        InjectedFault fault = InjectedFault::None);

    BatteryState advance(OperatingMode mode);

private:
    void validate_configuration() const;

    BatteryPackSpec pack_;
    SimulationProfile profile_;
    InjectedFault fault_;
    float soc_percent_;
    float temperature_c_;
    std::array<float, 10> power_samples_{};
    std::size_t power_sample_index_{};
    std::size_t power_sample_count_{};
    float power_sample_sum_w_{};
};

} // namespace bms::domain
