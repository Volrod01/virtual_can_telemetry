# 🚗 Virtual CAN Telemetry

Virtual telemetry platform built around a simulated CAN bus. Each software ECU produces its own measurements, publishes them to `vcan0`, and a supervision tool ensures frame consistency. The project acts as a playground for ECU stacks and paves the way for a custom telemetry visualizer.

## ✨ Highlights

- Simulate a complete CAN network to test ECUs without hardware.
- Publish and trace frames in real time via the virtual interface (`vcan0`).
- Share reusable CAN socket and logging utilities across modules.
- Rely on a modern CMake toolchain ready for Linux CI/CD.

## 🧱 Architecture

```
virtual_can_telemetry/
├── ecu/
│   └── **/**              # ECU modules (engine, gearbox, ...)
├── utils/                 # Shared library (CAN socket, logger)
└── tests/                 # Unit suites (logger, CAN socket)
```

## 🧰 Prerequisites

### System tools

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build
sudo apt install can-utils
```

### Virtual CAN interface

```bash
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
```

## 🛠️ Build

```bash
mkdir -p build
cd build
cmake -G Ninja ..
cmake --build . -- -j"$(nproc)"
```

Switch configuration:

```bash
cmake -D CMAKE_BUILD_TYPE=Release ..
cmake --build .
```

The build produces the main targets `ecu_engine`, `ecu_gearbox`, `logger`, and `can_socket`.

## ▶️ Quick Start

1. Bring up the `vcan0` interface (see prerequisites).
2. Run a frame producer (for example `ecu_engine`).
3. Inspect the bus:

```bash
candump vcan0
```

Each ECU can run independently to enrich the CAN flow.

## ✅ Tests

From `build/`:

```bash
ctest --output-on-failure
```

Unit tests focus on the logger and CAN socket layers to guarantee message formats and communication robustness.

## 🗺️ Roadmap

- Design a dedicated telemetry visualizer.
- Add multi-ECU scenarios (engine, gearbox, tires) with varying workloads.
- Integrate statistical analysis and frame export for data science.

## 🤝 Contributing

1. Fork and create a topic branch (`feature/xxx`).
2. Apply `clang-format` and follow the project’s CMake patterns.
3. Cover new features with tests or usage examples.

## 📄 License

This project is released under the MIT license (see `LICENSE`). Suggestions and feedback are always welcome!
