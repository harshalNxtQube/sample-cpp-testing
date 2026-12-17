#pragma once

#include "bms/domain/battery_state.hpp"

namespace bms::application
{

class BatteryPublisher
{
public:
    virtual ~BatteryPublisher() = default;
    virtual void publish(const domain::BatteryState &state) = 0;
};

} // namespace bms::application
