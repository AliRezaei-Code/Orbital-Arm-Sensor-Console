#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace oasc::comms {

/** @brief Synchronization word preceding every telemetry frame. */
constexpr std::uint16_t kSyncWord = 0xAA55;

/** @brief Maximum supported payload length in bytes. */
constexpr std::size_t kMaxPayloadLength = 4096;

/** @brief Enumerates the core telemetry message categories. */
enum class MessageType : std::uint8_t {
    Heartbeat = 0x01,
    JointState = 0x02,
    ImuSample = 0x03,
    CameraFrameHeader = 0x10,
    DepthFrameHeader = 0x11,
    HealthStatus = 0x20,
};

/** @brief Encodes supported pixel formats for image payload metadata. */
enum class PixelFormat : std::uint8_t {
    Gray8 = 0,
    Rgb8 = 1,
};

/** @brief Convenience alias for a read-only span of raw bytes. */
using ByteSpan = std::span<const std::uint8_t>;

}  // namespace oasc::comms
