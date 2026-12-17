#include <chrono>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "bms/adapters/command_line_options.hpp"
#include "bms/adapters/console_battery_publisher.hpp"
#include "bms/application/battery_simulation_service.hpp"
#include "bms/domain/battery_simulator.hpp"

int main(int argc, char **argv)
{
    std::vector<std::string> arguments;
    for (int i = 1; i < argc; ++i)
        arguments.emplace_back(argv[i]);

    bms::adapters::CommandLineOptions options;
    try
    {
        options = bms::adapters::parse_command_line(arguments);
    }
    catch (const std::invalid_argument &error)
    {
        std::cerr << error.what() << '\n'
                  << bms::adapters::command_line_usage(argv[0]) << '\n';
        return 2;
    }

    if (options.show_help)
    {
        std::cout << bms::adapters::command_line_usage(argv[0]) << '\n';
        return 0;
    }

    try
    {
        const bms::domain::BatteryPackSpec pack;
        bms::domain::BatterySimulator simulator(pack, {}, options.fault);
        bms::adapters::ConsoleBatteryPublisher publisher(std::cout, pack);
        bms::application::BatterySimulationService service(simulator, publisher);
        const bms::domain::OperatingMode cycle[] = {
            bms::domain::OperatingMode::Idle,
            bms::domain::OperatingMode::Charging,
            bms::domain::OperatingMode::Discharging
        };

        for (std::uint64_t sample = 0;
             options.sample_count == 0 || sample < options.sample_count;
             ++sample)
        {
            const auto mode = options.cycle_modes
                ? cycle[(sample / 10) % 3]
                : options.mode;
            service.publish_next(mode);

            if (options.sample_count == 0 || sample + 1 < options.sample_count)
            {
                std::this_thread::sleep_for(
                    std::chrono::milliseconds(options.interval_ms));
            }
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << "Simulation failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
