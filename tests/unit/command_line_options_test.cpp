#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "bms/adapters/command_line_options.hpp"

namespace bms::adapters
{
namespace
{

TEST(CommandLineOptionsTest, DefaultsToCyclingAndRunsUntilStopped)
{
    const CommandLineOptions options = parse_command_line({});

    EXPECT_FALSE(options.show_help);
    EXPECT_TRUE(options.cycle_modes);
    EXPECT_EQ(options.fault, domain::InjectedFault::None);
    EXPECT_EQ(options.sample_count, 0U);
    EXPECT_EQ(options.interval_ms, 1000U);
}

TEST(CommandLineOptionsTest, ParsesFixedModeFaultCountAndInterval)
{
    const CommandLineOptions options = parse_command_line({
        "--mode", "discharging",
        "--fault", "cell-imbalance",
        "--count", "5",
        "--interval-ms", "250"
    });

    EXPECT_FALSE(options.cycle_modes);
    EXPECT_EQ(options.mode, domain::OperatingMode::Discharging);
    EXPECT_EQ(options.fault, domain::InjectedFault::CellImbalance);
    EXPECT_EQ(options.sample_count, 5U);
    EXPECT_EQ(options.interval_ms, 250U);
}

TEST(CommandLineOptionsTest, ParsesHelp)
{
    const CommandLineOptions options = parse_command_line({"--help"});
    EXPECT_TRUE(options.show_help);
}

TEST(CommandLineOptionsTest, RejectsUnknownAndDuplicateOptions)
{
    EXPECT_THROW(parse_command_line({"--other", "x"}), std::invalid_argument);
    EXPECT_THROW(parse_command_line({"--mode", "idle", "--mode", "charging"}),
                 std::invalid_argument);
}

TEST(CommandLineOptionsTest, RejectsMissingOrInvalidValues)
{
    EXPECT_THROW(parse_command_line({"--mode"}), std::invalid_argument);
    EXPECT_THROW(parse_command_line({"--mode", "invalid"}), std::invalid_argument);
    EXPECT_THROW(parse_command_line({"--fault", "invalid"}), std::invalid_argument);
    EXPECT_THROW(parse_command_line({"--count", "0"}), std::invalid_argument);
    EXPECT_THROW(parse_command_line({"--count", "-1"}), std::invalid_argument);
    EXPECT_THROW(parse_command_line({"--interval-ms", "abc"}),
                 std::invalid_argument);
}

} // namespace
} // namespace bms::adapters
