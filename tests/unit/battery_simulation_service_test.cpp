#include <stdexcept>

#include <gtest/gtest.h>

#include "bms/application/battery_simulation_service.hpp"

namespace bms::application
{
namespace
{

class RecordingPublisher final : public BatteryPublisher
{
public:
    void publish(const domain::BatteryState &state) override
    {
        published_state = state;
        publish_count++;
    }

    domain::BatteryState published_state{};
    int publish_count{};
};

class FailingPublisher final : public BatteryPublisher
{
public:
    void publish(const domain::BatteryState &) override
    {
        throw std::runtime_error("publisher unavailable");
    }
};

TEST(BatterySimulationServiceTest, PublishesAndReturnsEachNewState)
{
    domain::BatterySimulator simulator;
    RecordingPublisher publisher;
    BatterySimulationService service(simulator, publisher);

    const domain::BatteryState returned =
        service.publish_next(domain::OperatingMode::Charging);

    EXPECT_EQ(publisher.publish_count, 1);
    EXPECT_EQ(publisher.published_state.mode, domain::OperatingMode::Charging);
    EXPECT_FLOAT_EQ(returned.current_a, publisher.published_state.current_a);
}

TEST(BatterySimulationServiceTest, PropagatesPublisherFailures)
{
    domain::BatterySimulator simulator;
    FailingPublisher publisher;
    BatterySimulationService service(simulator, publisher);

    EXPECT_THROW(service.publish_next(domain::OperatingMode::Idle),
                 std::runtime_error);
}

} // namespace
} // namespace bms::application
