#pragma once

#include "comms/ProtocolTypes.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace oasc::comms {

/** @brief Represents a fully decoded telemetry frame. */
struct Frame {
    MessageType type{};
    std::vector<std::uint8_t> payload;
};

/** @brief Computes CRC16-CCITT over arbitrary byte span. */
std::uint16_t computeCrc16(ByteSpan data);

/** @brief Encodes message type + payload into a framed byte sequence. */
std::vector<std::uint8_t> encodeFrame(MessageType type, ByteSpan payload);

/** @brief Attempts to decode a complete frame from the provided bytes. */
std::optional<Frame> decodeSingleFrame(ByteSpan data);

/** @brief Stateful parser resilient to partial frames and noise. */
class FrameStreamParser {
public:
    /** @brief Feed raw bytes and receive any completed frames. */
    std::vector<Frame> ingest(ByteSpan chunk);
    /** @brief Clears parser state including buffered bytes. */
   void reset();

private:
    std::vector<std::uint8_t> buffer_;
};

}  // namespace oasc::comms
