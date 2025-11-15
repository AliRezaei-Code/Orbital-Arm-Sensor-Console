#include "comms/Protocol.h"
#include "comms/TelemetryMessages.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace oasc::tests {
using namespace oasc::comms;

/** @test Ensures frames survive encode/decode without mutation. */
TEST(ProtocolTest, EncodeDecodeRoundTrip) {
    Heartbeat hb{.uptime_ms = 42, .firmware_version = 0x01020304};
    const auto payload = serializeHeartbeat(hb);
    const auto frame_bytes = encodeFrame(MessageType::Heartbeat, ByteSpan(payload.data(), payload.size()));

    const auto decoded = decodeSingleFrame(ByteSpan(frame_bytes.data(), frame_bytes.size()));
    ASSERT_TRUE(decoded);
    EXPECT_EQ(decoded->payload, payload);
    EXPECT_EQ(decoded->type, MessageType::Heartbeat);

    const auto parsed_hb = deserializeHeartbeat(ByteSpan(decoded->payload.data(), decoded->payload.size()));
    ASSERT_TRUE(parsed_hb);
    EXPECT_EQ(parsed_hb->uptime_ms, hb.uptime_ms);
    EXPECT_EQ(parsed_hb->firmware_version, hb.firmware_version);
}

/** @test Verifies parser can accumulate split frames. */
TEST(ProtocolTest, ParserHandlesPartialFrames) {
    JointState state{.joint_id = 1, .position_rad = 0.5f, .velocity_rad_s = -0.25f, .torque_nm = 1.0f};
    const auto payload = serializeJointState(state);
    const auto frame_bytes = encodeFrame(MessageType::JointState, ByteSpan(payload.data(), payload.size()));

    FrameStreamParser parser;
    std::vector<Frame> frames;

    const std::size_t split = 4;
    const auto first_chunk = ByteSpan(frame_bytes.data(), split);
    const auto second_chunk = ByteSpan(frame_bytes.data() + split, frame_bytes.size() - split);

    auto partial_frames = parser.ingest(first_chunk);
    EXPECT_TRUE(partial_frames.empty());

    auto completed_frames = parser.ingest(second_chunk);
    ASSERT_EQ(completed_frames.size(), 1);
    const auto parsed_state = deserializeJointState(ByteSpan(completed_frames[0].payload.data(),
                                                             completed_frames[0].payload.size()));
    ASSERT_TRUE(parsed_state);
    EXPECT_FLOAT_EQ(parsed_state->position_rad, state.position_rad);
    EXPECT_FLOAT_EQ(parsed_state->velocity_rad_s, state.velocity_rad_s);
    EXPECT_FLOAT_EQ(parsed_state->torque_nm, state.torque_nm);
}

/** @test Ensures corrupted CRC causes dropped frames. */
TEST(ProtocolTest, ParserRejectsFramesWithBadCrc) {
    Heartbeat hb{.uptime_ms = 99, .firmware_version = 123};
    const auto payload = serializeHeartbeat(hb);
    auto frame_bytes = encodeFrame(MessageType::Heartbeat, ByteSpan(payload.data(), payload.size()));
    frame_bytes.back() ^= 0xFF;  // corrupt CRC

    FrameStreamParser parser;
    auto frames = parser.ingest(ByteSpan(frame_bytes.data(), frame_bytes.size()));
    EXPECT_TRUE(frames.empty());
}

/** @test Validates health status serialization is reversible. */
TEST(TelemetrySerialization, HealthStatusRoundTrip) {
    HealthStatus status{.error_flags = 0x5A5A5A5A, .temperature_c = 42.5f, .supply_voltage_v = 27.3f};
    const auto bytes = serializeHealthStatus(status);
    const auto decoded = deserializeHealthStatus(ByteSpan(bytes.data(), bytes.size()));
    ASSERT_TRUE(decoded);
    EXPECT_EQ(decoded->error_flags, status.error_flags);
    EXPECT_FLOAT_EQ(decoded->temperature_c, status.temperature_c);
    EXPECT_FLOAT_EQ(decoded->supply_voltage_v, status.supply_voltage_v);
}

/** @test Validates camera header serialization is reversible. */
TEST(TelemetrySerialization, CameraHeaderRoundTrip) {
    CameraFrameHeader header{.frame_id = 10,
                             .timestamp_ns = 123456789ULL,
                             .width = 640,
                             .height = 480,
                             .format = PixelFormat::Rgb8};
    const auto bytes = serializeCameraFrameHeader(header);
    const auto decoded = deserializeCameraFrameHeader(ByteSpan(bytes.data(), bytes.size()));
    ASSERT_TRUE(decoded);
    EXPECT_EQ(decoded->frame_id, header.frame_id);
    EXPECT_EQ(decoded->timestamp_ns, header.timestamp_ns);
    EXPECT_EQ(decoded->width, header.width);
    EXPECT_EQ(decoded->height, header.height);
    EXPECT_EQ(decoded->format, header.format);
}

}  // namespace oasc::tests
