#include "firmware_core/UdpPublisher.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <iostream>

namespace oasc::firmware {

UdpPublisher::UdpPublisher(const std::string& host, std::uint16_t port)
    : socket_fd_(::socket(AF_INET, SOCK_DGRAM, 0)), port_(port), host_(host) {
    if (socket_fd_ < 0) {
        std::perror("socket");
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    ::inet_pton(AF_INET, host_.c_str(), &addr.sin_addr);

    if (::connect(socket_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::perror("connect");
    }
}

UdpPublisher::~UdpPublisher() {
    if (socket_fd_ >= 0) {
        ::close(socket_fd_);
    }
}

bool UdpPublisher::send(const std::vector<std::uint8_t>& payload) const {
    if (socket_fd_ < 0) {
        return false;
    }
    const auto bytes_sent = ::send(socket_fd_, payload.data(), payload.size(), 0);
    return bytes_sent == static_cast<ssize_t>(payload.size());
}

}  // namespace oasc::firmware
