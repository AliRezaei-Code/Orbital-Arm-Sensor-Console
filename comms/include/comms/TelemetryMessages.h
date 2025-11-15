#pragma once

#include "comms/ProtocolTypes.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace oasc::comms {

/** @brief Firmware heartbeat telemetry payload. */
struct Heartbeat {
    std::uint32_t uptime_ms{};
    std::uint32_t firmware_version{};
};

/** @brief Encapsulates a single joint state sample. */
struct JointState {
    std::uint8_t joint_id{};
    float position_rad{};
    float velocity_rad_s{};
    float torque_nm{};
};

/** @brief 6-axis IMU reading in m/s^2 and rad/s. */
struct ImuSample {
    float ax{};
    float ay{};
    float az{};
    float gx{};
    float gy{};
    float gz{};
};

/** @brief Metadata describing a camera image frame. */
struct CameraFrameHeader {
    std::uint32_t frame_id{};
    std::uint64_t timestamp_ns{};
    std::uint16_t width{};
    std::uint16_t height{};
    PixelFormat format{PixelFormat::Gray8};
};

/** @brief Metadata describing a depth (LiDAR-like) frame. */
struct DepthFrameHeader {
    std::uint32_t frame_id{};
    std::uint64_t timestamp_ns{};
    std::uint16_t width{};
    std::uint16_t height{};
};

/** @brief Coarse health monitoring information. */
struct HealthStatus {
    std::uint32_t error_flags{};
    float temperature_c{};
    float supply_voltage_v{};
};

/** @brief Serializes heartbeat payload into raw bytes. */
std::vector<std::uint8_t> serializeHeartbeat(const Heartbeat& hb);
/** @brief Deserializes heartbeat payload from raw bytes. */
std::optional<Heartbeat> deserializeHeartbeat(ByteSpan data);

/** @brief Serializes a joint state payload. */
std::vector<std::uint8_t> serializeJointState(const JointState& state);
/** @brief Deserializes a joint state payload. */
std::optional<JointState> deserializeJointState(ByteSpan data);

/** @brief Serializes IMU data payload. */
std::vector<std::uint8_t> serializeImuSample(const ImuSample& sample);
/** @brief Deserializes IMU data payload. */
std::optional<ImuSample> deserializeImuSample(ByteSpan data);

/** @brief Serializes a camera frame header payload. */
std::vector<std::uint8_t> serializeCameraFrameHeader(const CameraFrameHeader& header);
/** @brief Deserializes a camera frame header payload. */
std::optional<CameraFrameHeader> deserializeCameraFrameHeader(ByteSpan data);

/** @brief Serializes a depth frame header payload. */
std::vector<std::uint8_t> serializeDepthFrameHeader(const DepthFrameHeader& header);
/** @brief Deserializes a depth frame header payload. */
std::optional<DepthFrameHeader> deserializeDepthFrameHeader(ByteSpan data);

/** @brief Serializes a health status payload. */
std::vector<std::uint8_t> serializeHealthStatus(const HealthStatus& status);
/** @brief Deserializes a health status payload. */
std::optional<HealthStatus> deserializeHealthStatus(ByteSpan data);

}  // namespace oasc::comms
