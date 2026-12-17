#pragma once

#include <iosfwd>

#include "bms/application/battery_publisher.hpp"
#include "bms/domain/battery_spec.hpp"

namespace bms::adapters
{

class ConsoleBatteryPublisher final : public application::BatteryPublisher
{
public:
    explicit ConsoleBatteryPublisher(std::ostream &output,
                                     domain::BatteryPackSpec pack);

    void publish(const domain::BatteryState &state) override;

private:
    std::ostream &output_;
    domain::BatteryPackSpec pack_;
};

} // namespace bms::adapters
