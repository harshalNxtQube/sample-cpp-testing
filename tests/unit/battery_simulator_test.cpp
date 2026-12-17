#include <cmath>
#include <limits>
#include <stdexcept>

#include <gtest/gtest.h>

#include "bms/domain/battery_simulator.hpp"

namespace bms::domain
{
namespace
{

TEST(BatteryPackSpecTest, CalculatesSixSeriesThreeParallelPackRatings)
{
    const BatteryPackSpec pack;

    EXPECT_FLOAT_EQ(pack.pack_capacity_ah(), 15.0f);
    EXPECT_FLOAT_EQ(pack.nominal_energy_wh(), 324.0f);
    EXPECT_FLOAT_EQ(pack.pack_internal_resistance_ohm(), 0.03f);
}

TEST(BatterySimulatorTest, UsesSignedCurrentForEachOperatingMode)
{
    BatterySimulator simulator;

    const BatteryState idle = simulator.advance(OperatingMode::Idle);
    const BatteryState charging = simulator.advance(OperatingMode::Charging);
    const BatteryState discharging =
        simulator.advance(OperatingMode::Discharging);

    EXPECT_FLOAT_EQ(idle.current_a, 0.0f);
    EXPECT_FALSE(idle.battery_in_use);
    EXPECT_FALSE(idle.charging);

    EXPECT_LT(charging.current_a, 0.0f);
    EXPECT_TRUE(charging.charging);
    EXPECT_FALSE(charging.battery_in_use);
    EXPECT_GT(charging.voltage_v, idle.voltage_v);
    EXPECT_GT(charging.remaining_capacity_wh, idle.remaining_capacity_wh);

    EXPECT_GT(discharging.current_a, 0.0f);
    EXPECT_FALSE(discharging.charging);
    EXPECT_TRUE(discharging.battery_in_use);
    EXPECT_LT(discharging.voltage_v, idle.voltage_v);
    EXPECT_LT(discharging.remaining_capacity_wh, charging.remaining_capacity_wh);
}

TEST(BatterySimulatorTest, StopsChargingAndDischargingAtSocLimits)
{
    BatterySimulator charging_simulator;
    BatteryState charged;
    for (int step = 0; step < 5000; ++step)
        charged = charging_simulator.advance(OperatingMode::Charging);

    EXPECT_EQ(charged.soc_percent, 100);
    EXPECT_TRUE(charged.charged);
    EXPECT_FLOAT_EQ(charged.current_a, 0.0f);
    EXPECT_NEAR(charged.voltage_v, 25.2f, 0.01f);
    EXPECT_NEAR(charged.remaining_capacity_wh, 324.0f, 0.01f);

    BatterySimulator discharging_simulator;
    BatteryState depleted;
    for (int step = 0; step < 2500; ++step)
        depleted = discharging_simulator.advance(OperatingMode::Discharging);

    EXPECT_EQ(depleted.soc_percent, 0);
    EXPECT_FALSE(depleted.charged);
    EXPECT_FLOAT_EQ(depleted.current_a, 0.0f);
    EXPECT_FLOAT_EQ(depleted.remaining_capacity_wh, 0.0f);
    EXPECT_GE(depleted.voltage_v, 15.0f);
    EXPECT_LE(depleted.voltage_v, 25.2f);
}

TEST(BatterySimulatorTest, AppliesStateOfHealthToUsableCapacity)
{
    BatteryPackSpec pack;
    pack.state_of_health_percent = 80;
    BatterySimulator simulator(pack);

    const BatteryState state = simulator.advance(OperatingMode::Idle);

    EXPECT_EQ(state.soh_percent, 80);
    EXPECT_NEAR(state.full_charge_capacity_wh, 259.2f, 0.01f);
    EXPECT_NEAR(state.remaining_capacity_wh, 155.52f, 0.01f);
}

TEST(BatterySimulatorTest, ModelsLoadHeatingAndChargingTemperatureLimits)
{
    BatterySimulator idle_simulator;
    BatterySimulator charging_simulator;
    BatterySimulator discharging_simulator;
    BatteryState idle;
    BatteryState charging;
    BatteryState discharging;

    for (int step = 0; step < 600; ++step)
    {
        idle = idle_simulator.advance(OperatingMode::Idle);
        charging = charging_simulator.advance(OperatingMode::Charging);
        discharging = discharging_simulator.advance(OperatingMode::Discharging);
    }

    EXPECT_NEAR(idle.temperature_c, 23.0f, 0.1f);
    EXPECT_GT(charging.temperature_c, idle.temperature_c);
    EXPECT_GT(discharging.temperature_c, charging.temperature_c);
    EXPECT_FALSE(charging.temperature_high);
    EXPECT_FALSE(discharging.temperature_high);
}

TEST(BatterySimulatorTest, InjectsOverTemperatureFaultAndStatus)
{
    BatterySimulator simulator({}, {}, InjectedFault::OverTemperature);

    const BatteryState state = simulator.advance(OperatingMode::Idle);

    EXPECT_FLOAT_EQ(state.temperature_c, 65.0f);
    EXPECT_TRUE(state.temperature_high);
    EXPECT_TRUE(state.battery_fault);
    EXPECT_TRUE(state.needs_service);
}

TEST(BatterySimulatorTest, InjectsUnderTemperatureFaultAndStatus)
{
    BatterySimulator simulator({}, {}, InjectedFault::UnderTemperature);

    const BatteryState state = simulator.advance(OperatingMode::Charging);

    EXPECT_FLOAT_EQ(state.temperature_c, -25.0f);
    EXPECT_TRUE(state.temperature_low);
    EXPECT_TRUE(state.battery_fault);
}

TEST(BatterySimulatorTest, InjectsOvercurrentFault)
{
    BatterySimulator simulator({}, {}, InjectedFault::Overcurrent);

    const BatteryState state = simulator.advance(OperatingMode::Discharging);

    EXPECT_FLOAT_EQ(state.current_a, 45.0f);
    EXPECT_TRUE(state.overload);
    EXPECT_TRUE(state.battery_fault);
}

TEST(BatterySimulatorTest, InjectsLowVoltageFault)
{
    BatterySimulator simulator({}, {}, InjectedFault::LowVoltage);

    const BatteryState state = simulator.advance(OperatingMode::Idle);

    EXPECT_EQ(state.soc_percent, 1);
    EXPECT_LT(state.voltage_v, 18.0f);
    EXPECT_TRUE(state.battery_fault);
}

TEST(BatterySimulatorTest, InjectsCellImbalanceFault)
{
    BatterySimulator simulator({}, {}, InjectedFault::CellImbalance);

    const BatteryState state = simulator.advance(OperatingMode::Idle);

    EXPECT_TRUE(state.cell_imbalance);
    EXPECT_NEAR(state.cell_voltage_max_v - state.cell_voltage_min_v,
                0.30f, 0.001f);
    EXPECT_TRUE(state.battery_fault);
}

TEST(BatterySimulatorTest, DistinguishesSensorAndControllerFailures)
{
    BatterySimulator sensor_simulator({}, {}, InjectedFault::SensorFailure);
    const BatteryState sensor = sensor_simulator.advance(OperatingMode::Idle);
    EXPECT_TRUE(sensor.temperature_sensor_fault);
    EXPECT_TRUE(sensor.bms_error);
    EXPECT_FALSE(sensor.battery_fault);

    BatterySimulator bms_simulator({}, {}, InjectedFault::BmsFailure);
    const BatteryState bms = bms_simulator.advance(OperatingMode::Idle);
    EXPECT_TRUE(bms.bms_error);
    EXPECT_TRUE(bms.needs_service);
}

TEST(BatterySimulatorTest, MaintainsTenSecondSignedPowerAverage)
{
    BatterySimulator simulator;
    BatteryState state;
    for (int step = 0; step < 10; ++step)
        state = simulator.advance(OperatingMode::Idle);
    EXPECT_FLOAT_EQ(state.average_power_10sec_w, 0.0f);

    const BatteryState charging = simulator.advance(OperatingMode::Charging);
    const float charging_power = charging.voltage_v * charging.current_a;
    EXPECT_NEAR(charging.average_power_10sec_w, charging_power / 10.0f, 0.001f);

    const BatteryState discharging = simulator.advance(OperatingMode::Discharging);
    const float discharging_power = discharging.voltage_v * discharging.current_a;
    EXPECT_NEAR(discharging.average_power_10sec_w,
                (charging_power + discharging_power) / 10.0f, 0.001f);

    for (int step = 0; step < 10; ++step)
        state = simulator.advance(OperatingMode::Idle);
    EXPECT_FLOAT_EQ(state.average_power_10sec_w, 0.0f);
}

TEST(BatterySimulatorTest, RejectsInvalidPackAndSimulationConfiguration)
{
    BatteryPackSpec invalid_pack;
    invalid_pack.series_cells = 0;
    EXPECT_THROW(BatterySimulator simulator(invalid_pack),
                 std::invalid_argument);

    SimulationProfile invalid_profile;
    invalid_profile.step_seconds = 0.0f;
    EXPECT_THROW(BatterySimulator simulator({}, invalid_profile),
                 std::invalid_argument);

    BatteryPackSpec unordered_curve;
    unordered_curve.cell_voltage_at_20pct_v = 2.8f;
    EXPECT_THROW(BatterySimulator simulator(unordered_curve),
                 std::invalid_argument);

    BatteryPackSpec invalid_nominal_voltage;
    invalid_nominal_voltage.nominal_cell_voltage_v = 3.8f;
    EXPECT_THROW(BatterySimulator simulator(invalid_nominal_voltage),
                 std::invalid_argument);

    SimulationProfile non_finite_profile;
    non_finite_profile.ambient_temperature_c =
        std::numeric_limits<float>::quiet_NaN();
    EXPECT_THROW(BatterySimulator simulator({}, non_finite_profile),
                 std::invalid_argument);

    EXPECT_THROW(BatterySimulator simulator(
                     {}, {}, static_cast<InjectedFault>(99)),
                 std::invalid_argument);
    BatterySimulator simulator;
    EXPECT_THROW(simulator.advance(static_cast<OperatingMode>(99)),
                 std::invalid_argument);
}

TEST(BatteryStateTest, EncodesDroneCanStatusFlagBits)
{
    BatteryState state;
    state.battery_in_use = true;
    state.charging = true;
    state.needs_service = true;
    state.temperature_high = true;
    state.bms_error = true;

    const std::uint16_t expected =
        static_cast<std::uint16_t>(BatteryStatusFlag::InUse) |
        static_cast<std::uint16_t>(BatteryStatusFlag::Charging) |
        static_cast<std::uint16_t>(BatteryStatusFlag::NeedService) |
        static_cast<std::uint16_t>(BatteryStatusFlag::Overheat) |
        static_cast<std::uint16_t>(BatteryStatusFlag::BmsError);
    EXPECT_EQ(status_flags(state), expected);
}

TEST(BatteryStateTest, ProvidesStableNamesForModesAndFaults)
{
    EXPECT_EQ(to_string(OperatingMode::Idle), "idle");
    EXPECT_EQ(to_string(OperatingMode::Charging), "charging");
    EXPECT_EQ(to_string(OperatingMode::Discharging), "discharging");
    EXPECT_EQ(to_string(InjectedFault::None), "none");
    EXPECT_EQ(to_string(InjectedFault::CellImbalance), "cell-imbalance");
    EXPECT_EQ(to_string(static_cast<OperatingMode>(99)), "unknown");
    EXPECT_EQ(to_string(static_cast<InjectedFault>(99)), "unknown");
}

} // namespace
} // namespace bms::domain
