#include "comms/TelemetryMessages.h"

#include <bit>
#include <type_traits>

namespace oasc::comms {
namespace {

/** @brief Appends little-endian integral value to buffer. */
template <typename T>
void appendIntegral(std::vector<std::uint8_t>& buffer, T value) {
    static_assert(std::is_integral_v<T>);
    using UnsignedT = std::make_unsigned_t<T>;
    UnsignedT raw = static_cast<UnsignedT>(value);
    for (std::size_t i = 0; i < sizeof(T); ++i) {
        buffer.push_back(static_cast<std::uint8_t>((raw >> (i * 8)) & 0xFF));
    }
}

/** @brief Reads little-endian integral value from span. */
template <typename T>
T readIntegral(ByteSpan data, std::size_t offset) {
    static_assert(std::is_integral_v<T>);
    T value = 0;
    for (std::size_t i = 0; i < sizeof(T); ++i) {
        value |= static_cast<T>(static_cast<std::uint32_t>(data[offset + i]) << (i * 8));
    }
    return value;
}

/** @brief Serializes a floating-point value following IEEE754. */
template <typename T>
void appendFloat(std::vector<std::uint8_t>& buffer, T value) {
    static_assert(std::is_floating_point_v<T>);
    using UIntT = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;
    appendIntegral(buffer, std::bit_cast<UIntT>(value));
}

/** @brief Deserializes an IEEE754 float from byte span. */
template <typename T>
T readFloat(ByteSpan data, std::size_t offset) {
    static_assert(std::is_floating_point_v<T>);
    using UIntT = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;
    UIntT bits = readIntegral<UIntT>(data, offset);
    return std::bit_cast<T>(bits);
}

}  // namespace

std::vector<std::uint8_t> serializeHeartbeat(const Heartbeat& hb) {
    std::vector<std::uint8_t> buffer;
    buffer.reserve(8);
    appendIntegral(buffer, hb.uptime_ms);
    appendIntegral(buffer, hb.firmware_version);
    return buffer;
}

std::optional<Heartbeat> deserializeHeartbeat(ByteSpan data) {
    if (data.size() != 8) {
        return std::nullopt;
    }
    Heartbeat hb;
    hb.uptime_ms = readIntegral<std::uint32_t>(data, 0);
    hb.firmware_version = readIntegral<std::uint32_t>(data, 4);
    return hb;
}

std::vector<std::uint8_t> serializeJointState(const JointState& state) {
    std::vector<std::uint8_t> buffer;
    buffer.reserve(13);
    buffer.push_back(state.joint_id);
    appendFloat(buffer, state.position_rad);
    appendFloat(buffer, state.velocity_rad_s);
    appendFloat(buffer, state.torque_nm);
    return buffer;
}

std::optional<JointState> deserializeJointState(ByteSpan data) {
    if (data.size() != 13) {
        return std::nullopt;
    }
    JointState js;
    js.joint_id = data[0];
    js.position_rad = readFloat<float>(data, 1);
    js.velocity_rad_s = readFloat<float>(data, 5);
    js.torque_nm = readFloat<float>(data, 9);
    return js;
}

std::vector<std::uint8_t> serializeImuSample(const ImuSample& sample) {
    std::vector<std::uint8_t> buffer;
    buffer.reserve(24);
    appendFloat(buffer, sample.ax);
    appendFloat(buffer, sample.ay);
    appendFloat(buffer, sample.az);
    appendFloat(buffer, sample.gx);
    appendFloat(buffer, sample.gy);
    appendFloat(buffer, sample.gz);
    return buffer;
}

std::optional<ImuSample> deserializeImuSample(ByteSpan data) {
    if (data.size() != 24) {
        return std::nullopt;
    }
    ImuSample imu;
    imu.ax = readFloat<float>(data, 0);
    imu.ay = readFloat<float>(data, 4);
    imu.az = readFloat<float>(data, 8);
    imu.gx = readFloat<float>(data, 12);
    imu.gy = readFloat<float>(data, 16);
    imu.gz = readFloat<float>(data, 20);
    return imu;
}

std::vector<std::uint8_t> serializeCameraFrameHeader(const CameraFrameHeader& header) {
    std::vector<std::uint8_t> buffer;
    buffer.reserve(17);
    appendIntegral(buffer, header.frame_id);
    appendIntegral(buffer, header.timestamp_ns);
    appendIntegral(buffer, header.width);
    appendIntegral(buffer, header.height);
    buffer.push_back(static_cast<std::uint8_t>(header.format));
    return buffer;
}

std::optional<CameraFrameHeader> deserializeCameraFrameHeader(ByteSpan data) {
    if (data.size() != 17) {
        return std::nullopt;
    }
    CameraFrameHeader header;
    header.frame_id = readIntegral<std::uint32_t>(data, 0);
    header.timestamp_ns = readIntegral<std::uint64_t>(data, 4);
    header.width = readIntegral<std::uint16_t>(data, 12);
    header.height = readIntegral<std::uint16_t>(data, 14);
    header.format = static_cast<PixelFormat>(data[16]);
    return header;
}

std::vector<std::uint8_t> serializeDepthFrameHeader(const DepthFrameHeader& header) {
    std::vector<std::uint8_t> buffer;
    buffer.reserve(16);
    appendIntegral(buffer, header.frame_id);
    appendIntegral(buffer, header.timestamp_ns);
    appendIntegral(buffer, header.width);
    appendIntegral(buffer, header.height);
    return buffer;
}

std::optional<DepthFrameHeader> deserializeDepthFrameHeader(ByteSpan data) {
    if (data.size() != 16) {
        return std::nullopt;
    }
    DepthFrameHeader header;
    header.frame_id = readIntegral<std::uint32_t>(data, 0);
    header.timestamp_ns = readIntegral<std::uint64_t>(data, 4);
    header.width = readIntegral<std::uint16_t>(data, 12);
    header.height = readIntegral<std::uint16_t>(data, 14);
    return header;
}

std::vector<std::uint8_t> serializeHealthStatus(const HealthStatus& status) {
    std::vector<std::uint8_t> buffer;
    buffer.reserve(12);
    appendIntegral(buffer, status.error_flags);
    appendFloat(buffer, status.temperature_c);
    appendFloat(buffer, status.supply_voltage_v);
    return buffer;
}

std::optional<HealthStatus> deserializeHealthStatus(ByteSpan data) {
    if (data.size() != 12) {
        return std::nullopt;
    }
    HealthStatus status;
    status.error_flags = readIntegral<std::uint32_t>(data, 0);
    status.temperature_c = readFloat<float>(data, 4);
    status.supply_voltage_v = readFloat<float>(data, 8);
    return status;
}

}  // namespace oasc::comms
