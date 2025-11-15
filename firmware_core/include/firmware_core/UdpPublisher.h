#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace oasc::firmware {

/**
 * @brief Thin wrapper around a UDP socket that targets localhost by default.
 */
class UdpPublisher {
public:
    /** @brief Initializes the socket and destination endpoint. */
    UdpPublisher(const std::string& host = "127.0.0.1", std::uint16_t port = 5566);

    /** @brief Releases socket resources. */
    ~UdpPublisher();

    UdpPublisher(const UdpPublisher&) = delete;
    UdpPublisher& operator=(const UdpPublisher&) = delete;

    /**
     * @brief Sends a contiguous byte span to the configured endpoint.
     * @return true on success, false if the send fails.
     */
    bool send(const std::vector<std::uint8_t>& payload) const;

private:
    int socket_fd_;
    std::uint16_t port_;
    std::string host_;
};

}  // namespace oasc::firmware
