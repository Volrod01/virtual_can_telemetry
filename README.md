# virtual_can_telemetry

## Prerequisites

### Install `can-utils` for CAN bus simulation and monitoring:

```bash
sudo apt update
sudo apt install can-utils
```

### Set up a virtual CAN interface:

```bash
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
```

## Build with CMake

Quick steps to configure and build the project using CMake (from project root):

```bash
mkdir -p build && cd build
cmake ..
cmake --build . -- -j$(nproc)
```

This will build the `logger` library (from `utils`) and the `ecu_engine` library (from `ecu/engine`).

To change build type (e.g. Release):

```bash
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build .
```
# virtual_can_telemetry

## Overview

This project simulates a virtual CAN bus environment for telemetry data transmission. It includes components for generating, sending, and receiving CAN messages, as well as logging and processing the telemetry data.

## Components

- **CAN Bus Simulator**: Simulates a CAN bus for testing and development purposes.

## How to Use

1. **Build the Project**: Follow the build instructions above to compile the project.
2. **Run the Simulator**: Execute the CAN bus simulator to start sending and receiving telemetry data.
3. **Candump**: Use the `candump vcan0` tool to monitor the CAN bus traffic.
