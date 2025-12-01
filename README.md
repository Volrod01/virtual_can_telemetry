# virtual_can_telemetry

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
