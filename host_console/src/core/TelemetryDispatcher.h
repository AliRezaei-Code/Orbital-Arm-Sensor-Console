#pragma once

#include "comms/Protocol.h"
#include "comms/TelemetryMessages.h"

#include <functional>

namespace oasc::host {

/** @brief Bundles callbacks for each supported telemetry type. */
struct TelemetryCallbacks {
    std::function<void(const comms::Heartbeat&)> heartbeat;
    std::function<void(const comms::HealthStatus&)> health;
    std::function<void(const comms::JointState&)> joint;
    std::function<void(const comms::ImuSample&)> imu;
    std::function<void(const comms::CameraFrameHeader&)> camera;
    std::function<void(const comms::DepthFrameHeader&)> depth;
};

/**
 * @brief Converts decoded frames into strongly typed telemetry signals.
 */
class TelemetryDispatcher {
public:
    /** @brief Stores callbacks for later invocation. */
    explicit TelemetryDispatcher(TelemetryCallbacks callbacks);

    /** @brief Attempts to deserialize a frame and invoke a callback. */
    void dispatch(const comms::Frame& frame) const;

private:
    TelemetryCallbacks callbacks_;
};

}  // namespace oasc::host
