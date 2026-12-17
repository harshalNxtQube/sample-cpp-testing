#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "bms/domain/battery_state.hpp"

namespace bms::adapters
{

struct CommandLineOptions
{
    bool show_help{};
    bool cycle_modes{true};
    domain::OperatingMode mode{domain::OperatingMode::Idle};
    domain::InjectedFault fault{domain::InjectedFault::None};
    std::uint64_t sample_count{};
    std::uint64_t interval_ms{1000};
};

CommandLineOptions parse_command_line(const std::vector<std::string> &arguments);
std::string command_line_usage(const char *program_name);

} // namespace bms::adapters
