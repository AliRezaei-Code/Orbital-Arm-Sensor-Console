#include "comms/Protocol.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace oasc::comms {
namespace {

constexpr std::size_t kFrameHeaderSize = 5;  // sync (2) + type (1) + length (2)
constexpr std::size_t kFrameCrcSize = 2;
constexpr std::uint8_t kSyncLow = static_cast<std::uint8_t>(kSyncWord & 0xFF);
constexpr std::uint8_t kSyncHigh = static_cast<std::uint8_t>((kSyncWord >> 8) & 0xFF);
constexpr std::array<std::uint8_t, 2> kSyncSequence{kSyncLow, kSyncHigh};

/** @brief Reads 16-bit little-endian value from std::vector storage. */
std::uint16_t readUint16(const std::vector<std::uint8_t>& data, std::size_t offset) {
    return static_cast<std::uint16_t>(data[offset]) |
           static_cast<std::uint16_t>(data[offset + 1]) << 8;
}

/** @brief Reads 16-bit little-endian value from byte span. */
std::uint16_t readUint16(ByteSpan data, std::size_t offset) {
    return static_cast<std::uint16_t>(data[offset]) |
           static_cast<std::uint16_t>(data[offset + 1]) << 8;
}

/** @brief Validates that a raw type byte maps to a known MessageType. */
bool isValidMessageType(std::uint8_t raw) {
    switch (static_cast<MessageType>(raw)) {
        case MessageType::Heartbeat:
        case MessageType::JointState:
        case MessageType::ImuSample:
        case MessageType::CameraFrameHeader:
        case MessageType::DepthFrameHeader:
        case MessageType::HealthStatus:
            return true;
    }
    return false;
}

/** @brief Constructs the byte region covered by CRC calculation. */
std::vector<std::uint8_t> makeCrcBuffer(MessageType type, ByteSpan payload) {
    std::vector<std::uint8_t> buffer;
    buffer.reserve(1 + 2 + payload.size());
    buffer.push_back(static_cast<std::uint8_t>(type));
    const auto payload_length = static_cast<std::uint16_t>(payload.size());
    buffer.push_back(static_cast<std::uint8_t>(payload_length & 0xFF));
    buffer.push_back(static_cast<std::uint8_t>((payload_length >> 8) & 0xFF));
    buffer.insert(buffer.end(), payload.begin(), payload.end());
    return buffer;
}

}  // namespace

std::uint16_t computeCrc16(ByteSpan data) {
    std::uint16_t crc = 0xFFFF;
    for (auto byte : data) {
        crc ^= static_cast<std::uint16_t>(byte) << 8;
        for (int i = 0; i < 8; ++i) {
            if (crc & 0x8000) {
                crc = static_cast<std::uint16_t>((crc << 1) ^ 0x1021);
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

std::vector<std::uint8_t> encodeFrame(MessageType type, ByteSpan payload) {
    if (payload.size() > std::numeric_limits<std::uint16_t>::max()) {
        throw std::runtime_error("Payload too large for telemetry frame");
    }

    std::vector<std::uint8_t> frame;
    frame.reserve(kFrameHeaderSize + payload.size() + kFrameCrcSize);

    frame.push_back(kSyncLow);
    frame.push_back(kSyncHigh);

    const auto crc_buffer = makeCrcBuffer(type, payload);
    frame.insert(frame.end(), crc_buffer.begin(), crc_buffer.begin() + 1 + 2);  // type + length
    frame.insert(frame.end(), payload.begin(), payload.end());

    const std::uint16_t crc = computeCrc16(crc_buffer);
    frame.push_back(static_cast<std::uint8_t>(crc & 0xFF));
    frame.push_back(static_cast<std::uint8_t>((crc >> 8) & 0xFF));

    return frame;
}

std::optional<Frame> decodeSingleFrame(ByteSpan data) {
    if (data.size() < kFrameHeaderSize + kFrameCrcSize) {
        return std::nullopt;
    }

    if (data[0] != kSyncLow || data[1] != kSyncHigh) {
        return std::nullopt;
    }

    const std::uint8_t raw_type = data[2];
    if (!isValidMessageType(raw_type)) {
        return std::nullopt;
    }

    const std::uint16_t payload_length = readUint16(data, 3);
    const std::size_t total_size = kFrameHeaderSize + payload_length + kFrameCrcSize;
    if (data.size() < total_size) {
        return std::nullopt;
    }

    const std::uint16_t expected_crc = readUint16(data, kFrameHeaderSize + payload_length);
    const ByteSpan crc_span{data.subspan(2, 3 + payload_length)};
    const std::uint16_t computed_crc = computeCrc16(crc_span);
    if (expected_crc != computed_crc) {
        return std::nullopt;
    }

    Frame frame;
    frame.type = static_cast<MessageType>(raw_type);
    frame.payload.assign(data.begin() + kFrameHeaderSize,
                         data.begin() + kFrameHeaderSize + payload_length);
    return frame;
}

std::vector<Frame> FrameStreamParser::ingest(ByteSpan chunk) {
    buffer_.insert(buffer_.end(), chunk.begin(), chunk.end());

    std::vector<Frame> frames;
    while (buffer_.size() >= kFrameHeaderSize + kFrameCrcSize) {
        auto sync_it = std::search(buffer_.begin(), buffer_.end(), kSyncSequence.begin(),
                                   kSyncSequence.end());
        if (sync_it == buffer_.end()) {
            std::uint8_t trailing = buffer_.empty() ? 0 : buffer_.back();
            buffer_.clear();
            if (trailing == kSyncLow) {
                buffer_.push_back(trailing);
            }
            break;
        }

        if (sync_it != buffer_.begin()) {
            buffer_.erase(buffer_.begin(), sync_it);
        }

        if (buffer_.size() < kFrameHeaderSize + kFrameCrcSize) {
            break;
        }

        const std::uint16_t payload_length = readUint16(buffer_, 3);
        if (payload_length > kMaxPayloadLength) {
            buffer_.erase(buffer_.begin());
            continue;
        }

        const std::size_t total_size = kFrameHeaderSize + payload_length + kFrameCrcSize;
        if (buffer_.size() < total_size) {
            break;
        }

        const ByteSpan candidate(buffer_.data(), total_size);
        if (auto frame = decodeSingleFrame(candidate)) {
            frames.push_back(*frame);
            buffer_.erase(buffer_.begin(), buffer_.begin() + total_size);
        } else {
            buffer_.erase(buffer_.begin());
        }
    }

    return frames;
}

void FrameStreamParser::reset() { buffer_.clear(); }

}  // namespace oasc::comms
