#include "core/TelemetryDispatcher.h"

namespace oasc::host {

TelemetryDispatcher::TelemetryDispatcher(TelemetryCallbacks callbacks)
    : callbacks_(std::move(callbacks)) {}

void TelemetryDispatcher::dispatch(const comms::Frame& frame) const {
    switch (frame.type) {
        case comms::MessageType::Heartbeat:
            if (callbacks_.heartbeat) {
                if (auto payload = comms::deserializeHeartbeat(frame.payload)) {
                    callbacks_.heartbeat(*payload);
                }
            }
            break;
        case comms::MessageType::HealthStatus:
            if (callbacks_.health) {
                if (auto payload = comms::deserializeHealthStatus(frame.payload)) {
                    callbacks_.health(*payload);
                }
            }
            break;
        case comms::MessageType::JointState:
            if (callbacks_.joint) {
                if (auto payload = comms::deserializeJointState(frame.payload)) {
                    callbacks_.joint(*payload);
                }
            }
            break;
        case comms::MessageType::ImuSample:
            if (callbacks_.imu) {
                if (auto payload = comms::deserializeImuSample(frame.payload)) {
                    callbacks_.imu(*payload);
                }
            }
            break;
        case comms::MessageType::CameraFrameHeader:
            if (callbacks_.camera) {
                if (auto payload = comms::deserializeCameraFrameHeader(frame.payload)) {
                    callbacks_.camera(*payload);
                }
            }
            break;
        case comms::MessageType::DepthFrameHeader:
            if (callbacks_.depth) {
                if (auto payload = comms::deserializeDepthFrameHeader(frame.payload)) {
                    callbacks_.depth(*payload);
                }
            }
            break;
    }
}

}  // namespace oasc::host
