# Architecture & Class Diagrams

## System Architecture

```mermaid
graph LR
    subgraph Firmware Core
        sim[SensorSimulator]
        filters[SignalFilters]
        publisher[UdpPublisher]
    end

    subgraph Comms Library
        protocol[FrameStreamParser]
        serialize[TelemetryMessages]
    end

    subgraph Host Console
        client[TelemetryClient]
        dispatcher[TelemetryDispatcher]
        ui[MainWindow]
    end

    subgraph Tools
        recorder[Recorder]
        player[Player]
    end

    sim --> filters
    filters --> publisher
    publisher -->|UDP Frames| protocol
    protocol --> client
    client --> dispatcher
    dispatcher --> ui
    protocol --> recorder
    recorder -->|Log Files| player
    player --> protocol
```

## Core Class Relationships

```mermaid
classDiagram
    class SensorSimulator {
        +setConfig()
        +update()
        +joints()
        +imu()
        +heartbeat()
    }
    class FirstOrderLowPass {
        +filter()
        +reset()
    }
    class SlidingWindow {
        +push()
        +rms()
    }
    class FrameStreamParser {
        +ingest()
        +reset()
    }
    class TelemetryClient {
        +start()
        +stop()
        +heartbeatReceived
        +imuReceived
    }
    class TelemetryDispatcher {
        +dispatch()
    }
    class MainWindow {
        +handleConnect()
        +handleDisconnect()
    }
    class Recorder {
        +handleSignal()
        +writeRecord()
    }
    class Player {
        +readRecord()
        +connectSocket()
    }

    SensorSimulator --> FirstOrderLowPass
    SensorSimulator --> SlidingWindow
    SensorSimulator --> FrameStreamParser : format via comms
    TelemetryClient --> FrameStreamParser
    TelemetryClient --> TelemetryDispatcher
    TelemetryDispatcher --> MainWindow
    Recorder --> FrameStreamParser
    Player --> FrameStreamParser
```
