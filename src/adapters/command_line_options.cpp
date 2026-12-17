#include "bms/adapters/command_line_options.hpp"

#include <charconv>
#include <limits>
#include <set>
#include <stdexcept>
#include <string_view>

namespace bms::adapters
{
namespace
{
domain::OperatingMode parse_mode(std::string_view value)
{
    for (const domain::OperatingMode mode : {
             domain::OperatingMode::Idle,
             domain::OperatingMode::Charging,
             domain::OperatingMode::Discharging})
    {
        if (domain::to_string(mode) == value)
            return mode;
    }
    throw std::invalid_argument("Unknown mode: " + std::string(value));
}

domain::InjectedFault parse_fault(std::string_view value)
{
    for (const domain::InjectedFault fault : {
             domain::InjectedFault::None,
             domain::InjectedFault::OverTemperature,
             domain::InjectedFault::UnderTemperature,
             domain::InjectedFault::Overcurrent,
             domain::InjectedFault::LowVoltage,
             domain::InjectedFault::CellImbalance,
             domain::InjectedFault::SensorFailure,
             domain::InjectedFault::BmsFailure})
    {
        if (domain::to_string(fault) == value)
            return fault;
    }
    throw std::invalid_argument("Unknown fault: " + std::string(value));
}

std::uint64_t parse_positive_integer(std::string_view option,
                                     std::string_view value)
{
    std::uint64_t result = 0;
    const char *begin = value.data();
    const char *end = begin + value.size();
    const auto parsed = std::from_chars(begin, end, result);
    if (value.empty() || parsed.ec != std::errc{} || parsed.ptr != end ||
        result == 0 ||
        result > static_cast<std::uint64_t>(
                     std::numeric_limits<std::int64_t>::max()))
    {
        throw std::invalid_argument(std::string(option) +
                                    " must be a positive integer");
    }
    return result;
}
}

CommandLineOptions parse_command_line(
    const std::vector<std::string> &arguments)
{
    CommandLineOptions options;
    std::set<std::string> seen_options;

    for (std::size_t i = 0; i < arguments.size(); ++i)
    {
        const std::string &argument = arguments[i];
        if (argument == "--help")
        {
            options.show_help = true;
            return options;
        }
        if (argument != "--mode" && argument != "--fault" &&
            argument != "--count" && argument != "--interval-ms")
        {
            throw std::invalid_argument("Unknown option: " + argument);
        }
        if (!seen_options.insert(argument).second)
            throw std::invalid_argument("Duplicate option: " + argument);
        if (i + 1 >= arguments.size())
            throw std::invalid_argument("Missing value for " + argument);

        const std::string &value = arguments[++i];
        if (argument == "--mode")
        {
            options.cycle_modes = value == "cycle";
            if (!options.cycle_modes)
                options.mode = parse_mode(value);
        }
        else if (argument == "--fault")
        {
            options.fault = parse_fault(value);
        }
        else if (argument == "--count")
        {
            options.sample_count = parse_positive_integer(argument, value);
        }
        else
        {
            options.interval_ms = parse_positive_integer(argument, value);
        }
    }
    return options;
}

std::string command_line_usage(const char *program_name)
{
    return std::string("Usage: ") + program_name +
           " [--mode idle|charging|discharging|cycle]"
           " [--fault none|over-temperature|under-temperature|overcurrent|"
           "low-voltage|cell-imbalance|sensor-failure|bms-failure]"
           " [--count N] [--interval-ms N]";
}

} // namespace bms::adapters
