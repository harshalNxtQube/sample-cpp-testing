# BMS DroneCAN console simulator

This C++ program simulates battery-management readings and prints a
`BatteryInfo`-style preview to the console. It **does not** connect to a CAN
interface or transmit DroneCAN frames.

The default pack is 6S3P, 15 Ah, 21.6 V nominal, and 324 Wh nominal. The exact
Molicel cell model was not supplied, so the cell-voltage curve and thermal
parameters are configurable, illustrative assumptions. They are not
manufacturer specifications, validated cell behavior, or safety limits. Do
not use this simulator to control or protect real battery hardware.

## What the folders contain

This project is split into layers so the battery model can be tested without
starting the console application or connecting hardware:

```text
include/bms/
  domain/       Battery state, pack settings, and simulator declarations
  application/  Publishing interface and simulation use case
  adapters/    Console output and command-line option declarations
src/
  domain/       Battery model implementation
  application/  Simulation-to-publisher coordination
  adapters/     Console output and command-line parsing
  main.cpp      Creates and connects the application components
tests/unit/     GoogleTest unit tests
```

In C++, a **header** (`.hpp`) declares types and functions that other files can
use. A **source file** (`.cpp`) contains their implementations. CMake compiles
the source files into libraries and the runnable program.

The main design terms used here:

- **Domain**: battery state and simulation rules; it has no console or
  transport code.
- **Application service**: coordinates one simulation step and asks a
  publisher to output the resulting state.
- **Adapter**: connects the application to an outside mechanism. The current
  adapter prints to a console; a DroneCAN adapter could be added later.
- **Composition root**: `src/main.cpp` creates the simulator and publisher and
  passes them to the application service.
- **Dependency inversion**: the application uses the `BatteryPublisher`
  interface instead of depending directly on the console implementation. This
  makes it possible to substitute another publisher and to test the application
  with a fake publisher.

## Prerequisites

You need:

- CMake 3.16 or newer.
- A C++17 compiler (for example GCC or Clang).
- Network access on the first test-enabled configure if GoogleTest is not
  already installed. CMake downloads a pinned, checksum-verified GoogleTest
  archive.

On Debian or Ubuntu, install the compiler and CMake with:

```sh
sudo apt update
sudo apt install build-essential cmake
```

If you are offline, install the system GoogleTest development package as well
(for example `libgtest-dev` on Debian/Ubuntu), or build with tests disabled as
described below.

## Configure and build

Run these commands from the project root (the directory containing
`CMakeLists.txt`):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The first command configures the project and creates generated build files in
`build/`. `-S .` means “use this directory as the source”; `-B build` means
“put generated files in `build/`.” The second command compiles the program.

The executable is:

```text
build/bms_uvcan_simulator
```

### Fix VS Code include errors

The project exports CMake's compiler and include settings to
`build/compile_commands.json`. The workspace setting in `.vscode/settings.json`
points the Microsoft C/C++ extension at that database. To create it:

1. Open the **project root folder** in VS Code (the folder containing
   `CMakeLists.txt`), not just `src/`.
2. Install Microsoft's **C/C++** extension if it is not already installed.
3. Configure the project from a terminal in the project root:

   ```sh
   cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
   ```

4. In VS Code, run **Developer: Reload Window** from the Command Palette.
   If diagnostics remain stale, run **C/C++: Reset IntelliSense Database**.

The compile database includes this project's `include/` directory and the
correct C++17/compiler options, so headers such as
`bms/adapters/command_line_options.hpp` resolve without manually maintaining
include paths. Reconfigure CMake if you use a different build directory.

## Run the simulator

Start the default scenario with:

```sh
./build/bms_uvcan_simulator
```

By default, it cycles through idle, charging, and discharging, spending ten
output samples in each mode. Each sample advances the model by one simulated
second. Press `Ctrl+C` to stop the continuous run.

Choose one mode and optionally limit the number of printed samples:

```sh
./build/bms_uvcan_simulator --mode idle --count 3
./build/bms_uvcan_simulator --mode charging --count 5
./build/bms_uvcan_simulator --mode discharging --count 5 --interval-ms 500
```

Available modes are `idle`, `charging`, `discharging`, and `cycle`. The
`--interval-ms` option changes the delay between console outputs; the
simulator still advances one simulated second per output.

Inject one deterministic fault for a scenario:

```sh
./build/bms_uvcan_simulator --mode charging --fault over-temperature --count 1
./build/bms_uvcan_simulator --mode discharging --fault cell-imbalance --count 1
./build/bms_uvcan_simulator --mode idle --fault sensor-failure --count 5
```

Supported faults are `none`, `over-temperature`, `under-temperature`,
`overcurrent`, `low-voltage`, `cell-imbalance`, `sensor-failure`, and
`bms-failure`. Use `--help` to print the complete command-line usage. An
omitted `--count` runs until stopped.

## Run the unit tests

After configuring and building, run:

```sh
ctest --test-dir build --output-on-failure --verbose
```

GoogleTest checks individual behaviors, including mode/current conventions,
capacity limits, thermal response, fault flags, command-line validation,
application publishing, and console formatting. CTest discovers each
GoogleTest case and reports failures separately. CTest is concise by default;
`--verbose` prints each test's GoogleTest output, including its `RUN` and
`OK`/`FAILED` result. `--output-on-failure` includes diagnostics when a test
fails.

You can also run the GoogleTest executable directly for its full test summary:

```sh
./build/bms_unit_tests
```

To run tests with address and undefined-behavior sanitizers:

```sh
cmake -S . -B build-sanitize \
  -DCMAKE_BUILD_TYPE=Debug \
  -DBMS_ENABLE_SANITIZERS=ON
cmake --build build-sanitize --parallel
ctest --test-dir build-sanitize --output-on-failure
```

## Build without test dependencies

For a production-style build that does not configure or download GoogleTest:

```sh
cmake -S . -B build-production \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF
cmake --build build-production --parallel
```

Optionally install the executable under a chosen prefix:

```sh
cmake --install build-production --prefix install
./install/bin/bms_uvcan_simulator --mode idle --count 1
```
