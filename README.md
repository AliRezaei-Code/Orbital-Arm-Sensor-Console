# Orbital Arm Sensor Console

Orbital Arm Sensor Console is a portfolio-grade reference application that simulates the sensor head of a Canadarm-style space manipulator and provides a desktop operator console for decoding, visualizing, and analyzing telemetry. The project demonstrates modern C++20, Qt 6, OpenCV-ready pipelines, OpenGL HUD hooks, and embedded friendly design patterns.

## Highlights

- **Layered architecture** separating firmware simulator, communications library, host console, and tooling.
- **Binary telemetry protocol** with CRC16 framing, message serialization helpers, and streaming parser.
- **Sensor head simulator** that produces synthetic joint, IMU, health, and camera metadata with low-pass filters and vibration metrics.
- **Qt host console skeleton** with UDP telemetry client, dispatcher, and widgets ready for OpenGL/OpenCV overlays.
- **Tools** for recording and replaying telemetry plus GoogleTest coverage for the protocol and filters.
- **CI-ready** via GitHub Actions (Ninja + CTest).

## Repository Layout

```
├── comms/              # Binary protocol encode/decode library
├── firmware_core/      # Embedded-style simulator, filters, UDP publisher
├── host_console/       # Qt Widgets desktop operator UI
├── tools/              # CLI recorder/player utilities
├── tests/              # GoogleTest suites (protocol + filters)
├── assets/             # Sample media/calibration placeholders
├── cmake/              # Future toolchain helpers
└── docs/               # Architecture & class diagrams
```

## Building

```bash
cmake -S . -B build \
      -DOASC_BUILD_HOST_CONSOLE=ON \   # Enable Qt UI
      -DOASC_BUILD_TOOLS=ON \          # Enable CLI tools
      -DOASC_ENABLE_TESTS=ON           # Enable GoogleTest suite
cmake --build build
```

> **Qt/OpenCV note:** the host console currently builds with Qt Widgets/Network; the rendering widgets are structured so OpenCV image loaders and QOpenGLWidget overlays can be added incrementally without breaking the interface contracts.

## Running the System

1. **Start the firmware simulator** (UDP publisher):
   ```bash
   ./build/firmware_core/sensor_head_sim --port 5566 --rate 50
   ```
2. **Launch the Qt host console**:
   ```bash
   ./build/host_console/oasc_host_console
   ```
3. **Record telemetry** for later playback:
   ```bash
   ./build/tools/oasc_recorder --port 5566 --output run1.log
   ```
4. **Replay telemetry** (feeds the same UDP port for the console):
   ```bash
   ./build/tools/oasc_player --input run1.log --host 127.0.0.1 --port 5566 --speed 2.0
   ```

## Telemetry Protocol

- Sync word `0xAA55`, message type, payload length, payload, CRC16-CCITT.
- Message catalog: `HEARTBEAT`, `JOINT_STATE`, `IMU_SAMPLE`, `CAMERA_FRAME_HEADER`, `DEPTH_FRAME_HEADER`, `HEALTH_STATUS`.
- `comms::TelemetryMessages` contains serialization helpers per payload; `comms::FrameStreamParser` handles byte streams tolerant to loss or noise.

## Testing

```bash
cmake -S . -B build -DOASC_ENABLE_TESTS=ON
cmake --build build
cd build && ctest
```

Protocol round-trip tests ensure frame integrity, while filter tests exercise the low-pass and RMS utilities used by the sensor simulator.

## Diagrams

Architecture and class diagrams are maintained in [`docs/Diagrams.md`](docs/Diagrams.md). They illustrate the data flow from the sensor head simulator through the protocol layer into the host console, plus class relationships for the major subsystems.

## Extending

- Plug real camera/LiDAR data sources into `firmware_core` or replace UDP publisher with CAN/UART via the transport abstraction.
- Extend `host_console` tabs with OpenCV-based undistortion, marker tracking, and QOpenGLWidget overlays by reusing the TelemetryClient outputs.
- Add more tooling (e.g., packet fuzzers, automated health-check scripts) leveraging the shared `comms` library.
