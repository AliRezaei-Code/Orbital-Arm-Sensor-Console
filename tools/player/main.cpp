#include "comms/Protocol.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

/** @brief Represents a single recorded telemetry entry on disk. */
struct Record {
    std::uint64_t timestamp_ns;
    oasc::comms::MessageType type;
    std::vector<std::uint8_t> payload;
};

/** @brief Reads a single record entry from disk. */
bool readRecord(std::ifstream& in, Record& record) {
    std::uint64_t timestamp;
    if (!in.read(reinterpret_cast<char*>(&timestamp), sizeof(timestamp))) {
        return false;
    }
    std::uint8_t raw_type;
    in.read(reinterpret_cast<char*>(&raw_type), sizeof(raw_type));
    std::uint32_t payload_len;
    in.read(reinterpret_cast<char*>(&payload_len), sizeof(payload_len));
    record.timestamp_ns = timestamp;
    record.type = static_cast<oasc::comms::MessageType>(raw_type);
    record.payload.resize(payload_len);
    in.read(reinterpret_cast<char*>(record.payload.data()), payload_len);
    return true;
}

/** @brief Creates a UDP socket connected to the desired endpoint. */
int connectSocket(const std::string& host, std::uint16_t port) {
    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        std::perror("socket");
        return -1;
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    ::inet_pton(AF_INET, host.c_str(), &addr.sin_addr);
    if (::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::perror("connect");
        ::close(fd);
        return -1;
    }
    return fd;
}

}  // namespace

/** @brief Replays recorded telemetry frames over UDP. */
int main(int argc, char** argv) {
    std::string input_path = "telemetry.log";
    std::string host = "127.0.0.1";
    std::uint16_t port = 5566;
    double speed = 1.0;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--input" && i + 1 < argc) {
            input_path = argv[++i];
        } else if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--speed" && i + 1 < argc) {
            speed = std::stod(argv[++i]);
        }
    }

    std::ifstream in(input_path, std::ios::binary);
    if (!in) {
        std::cerr << "Failed to open log file" << std::endl;
        return 1;
    }

    const int fd = connectSocket(host, port);
    if (fd < 0) {
        return 1;
    }

    Record record;
    std::uint64_t previous_timestamp = 0;
    while (readRecord(in, record)) {
        if (previous_timestamp != 0 && speed > 0.0) {
            const auto delta_ns = record.timestamp_ns - previous_timestamp;
            const auto sleep_duration = std::chrono::nanoseconds(
                static_cast<std::uint64_t>(delta_ns / speed));
            std::this_thread::sleep_for(sleep_duration);
        }
        previous_timestamp = record.timestamp_ns;

        const auto frame = oasc::comms::encodeFrame(record.type, record.payload);
        ::send(fd, frame.data(), frame.size(), 0);
    }

    ::close(fd);
    return 0;
}
