#include "comms/Protocol.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <csignal>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

std::atomic_bool g_running{true};

/** @brief Handles SIGINT/SIGTERM for a clean exit. */
void handleSignal(int) { g_running = false; }

/** @brief Writes a single telemetry record to disk. */
void writeRecord(std::ofstream& out, std::uint64_t timestamp_ns,
                 oasc::comms::MessageType type, const std::vector<std::uint8_t>& payload) {
    out.write(reinterpret_cast<const char*>(&timestamp_ns), sizeof(timestamp_ns));
    const std::uint8_t raw_type = static_cast<std::uint8_t>(type);
    out.write(reinterpret_cast<const char*>(&raw_type), sizeof(raw_type));
    const std::uint32_t payload_len = static_cast<std::uint32_t>(payload.size());
    out.write(reinterpret_cast<const char*>(&payload_len), sizeof(payload_len));
    out.write(reinterpret_cast<const char*>(payload.data()), payload.size());
}

/** @brief Initializes a UDP socket bound to the desired port. */
int openSocket(std::uint16_t port) {
    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        std::perror("socket");
        return -1;
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    if (bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::perror("bind");
        ::close(fd);
        return -1;
    }
    return fd;
}

}  // namespace

/** @brief Records telemetry frames into a binary log file. */
int main(int argc, char** argv) {
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    std::uint16_t port = 5566;
    std::string output_path = "telemetry.log";

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--output" && i + 1 < argc) {
            output_path = argv[++i];
        }
    }

    const int fd = openSocket(port);
    if (fd < 0) {
        return 1;
    }

    std::ofstream out(output_path, std::ios::binary);
    if (!out) {
        std::cerr << "Failed to open output file\n";
        return 1;
    }

    oasc::comms::FrameStreamParser parser;
    std::vector<std::uint8_t> buffer(2048);

    while (g_running.load()) {
        const ssize_t received = ::recv(fd, buffer.data(), buffer.size(), 0);
        if (received <= 0) {
            continue;
        }
        const auto now = std::chrono::steady_clock::now().time_since_epoch();
        const std::uint64_t timestamp_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(now).count();
        const auto frames = parser.ingest(oasc::comms::ByteSpan(buffer.data(), static_cast<std::size_t>(received)));
        for (const auto& frame : frames) {
            writeRecord(out, timestamp_ns, frame.type, frame.payload);
        }
    }

    ::close(fd);
    return 0;
}
