#include "comms/Protocol.h"
#include "comms/TelemetryMessages.h"
#include "firmware_core/SensorSimulator.h"
#include "firmware_core/UdpPublisher.h"

#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace comms = oasc::comms;
namespace oasc::firmware {
namespace {

std::atomic_bool g_running{true};

/** @brief Basic POSIX signal handler to allow graceful shutdown. */
void handleSignal(int) { g_running = false; }

/** @brief Helper to transmit a payload through the UDP publisher. */
void sendFrame(UdpPublisher& publisher, comms::MessageType type,
               const std::vector<std::uint8_t>& payload) {
    const auto frame = comms::encodeFrame(type, payload);
    if (!publisher.send(frame)) {
        std::cerr << "[firmware] Failed to send frame of type "
                  << static_cast<int>(type) << "\n";
    }
}

}  // namespace
}  // namespace oasc::firmware

/** @brief Application entry point for the standalone sensor simulator. */
int main(int argc, char** argv) {
    using namespace std::chrono;
    using namespace oasc::firmware;
    using namespace oasc::comms;

    std::signal(SIGINT, oasc::firmware::handleSignal);
    std::signal(SIGTERM, oasc::firmware::handleSignal);

    std::string host = "127.0.0.1";
    std::uint16_t port = 5566;
    double loop_rate_hz = 50.0;
    double duration_s = -1.0;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--rate" && i + 1 < argc) {
            loop_rate_hz = std::stod(argv[++i]);
        } else if (arg == "--duration" && i + 1 < argc) {
            duration_s = std::stod(argv[++i]);
        }
    }

    SensorSimulator simulator;
    UdpPublisher publisher(host, port);

    const auto start = steady_clock::now();
    auto next_tick = start;
    const auto period = duration<double>(1.0 / loop_rate_hz);

    while (g_running.load()) {
        const auto now = steady_clock::now();
        const double elapsed_s = duration<double>(now - start).count();
        if (duration_s > 0.0 && elapsed_s >= duration_s) {
            break;
        }

        simulator.update(elapsed_s);

        sendFrame(publisher, comms::MessageType::Heartbeat,
                  comms::serializeHeartbeat(simulator.heartbeat()));
        sendFrame(publisher, comms::MessageType::HealthStatus,
                  comms::serializeHealthStatus(simulator.health()));
        sendFrame(publisher, comms::MessageType::CameraFrameHeader,
                  comms::serializeCameraFrameHeader(simulator.cameraHeader()));
        sendFrame(publisher, comms::MessageType::DepthFrameHeader,
                  comms::serializeDepthFrameHeader(simulator.depthHeader()));

        for (const auto& joint : simulator.joints()) {
            sendFrame(publisher, comms::MessageType::JointState,
                      comms::serializeJointState(joint));
        }

        sendFrame(publisher, comms::MessageType::ImuSample,
                  comms::serializeImuSample(simulator.imu()));

        next_tick += duration_cast<steady_clock::duration>(period);
        std::this_thread::sleep_until(next_tick);
    }

    std::cout << "Sensor simulator exiting" << std::endl;
    return 0;
}
