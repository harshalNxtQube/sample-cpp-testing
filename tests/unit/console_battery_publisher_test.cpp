#include <iomanip>
#include <sstream>

#include <gtest/gtest.h>

#include "bms/adapters/console_battery_publisher.hpp"
#include "bms/domain/battery_simulator.hpp"

namespace bms::adapters
{
namespace
{

TEST(ConsoleBatteryPublisherTest, PrintsPackTelemetryAndFlagsToInjectedStream)
{
    const domain::BatteryPackSpec pack;
    domain::BatterySimulator simulator;
    const domain::BatteryState state =
        simulator.advance(domain::OperatingMode::Charging);
    std::ostringstream output;
    ConsoleBatteryPublisher publisher(output, pack);

    publisher.publish(state);

    const std::string text = output.str();
    EXPECT_NE(text.find("6S3P Li-ion, 15.00 Ah / 324.00 Wh"), std::string::npos);
    EXPECT_NE(text.find("Mode:                     charging"), std::string::npos);
    EXPECT_NE(text.find("Current:                  -7.50 A"), std::string::npos);
    EXPECT_NE(text.find("Status flags:"), std::string::npos);
}

TEST(ConsoleBatteryPublisherTest, RestoresCallerStreamFormatting)
{
    const domain::BatteryPackSpec pack;
    domain::BatterySimulator simulator;
    const domain::BatteryState state =
        simulator.advance(domain::OperatingMode::Idle);
    std::ostringstream output;
    output << std::scientific << std::setprecision(4);
    const std::ios::fmtflags original_flags = output.flags();
    const std::streamsize original_precision = output.precision();
    ConsoleBatteryPublisher publisher(output, pack);

    publisher.publish(state);

    EXPECT_EQ(output.flags(), original_flags);
    EXPECT_EQ(output.precision(), original_precision);
}

TEST(ConsoleBatteryPublisherTest, MarksTemperatureAsUnavailableOnSensorFault)
{
    domain::BatterySimulator simulator(
        {}, {}, domain::InjectedFault::SensorFailure);
    const domain::BatteryState state =
        simulator.advance(domain::OperatingMode::Idle);
    std::ostringstream output;
    ConsoleBatteryPublisher publisher(output, {});

    publisher.publish(state);

    EXPECT_NE(output.str().find("SENSOR FAULT"), std::string::npos);
}

} // namespace
} // namespace bms::adapters
