#pragma once

#include "comms/TelemetryMessages.h"
#include "firmware_core/SignalFilters.h"

#include <cstdint>
#include <vector>

namespace oasc::firmware {

/** @brief Configuration knobs used by the sensor simulator. */
struct SimulatorConfig {
    std::uint8_t joint_count{4};
    float joint_frequency_hz{0.15f};
    float imu_noise_std{0.01f};
    std::uint16_t image_width{640};
    std::uint16_t image_height{480};
};

/**
 * @brief Generates deterministic yet dynamic telemetry data for development.
 */
class SensorSimulator {
public:
    /** @brief Builds a simulator with default configuration. */
    explicit SensorSimulator(SimulatorConfig config = {});

    /** @brief Sets a new configuration and resets internal state. */
    void setConfig(const SimulatorConfig& config);

    /**
     * @brief Advances the simulator time base and regenerates signals.
     * @param sim_time_s Absolute simulation time in seconds.
     */
    void update(double sim_time_s);

    /** @brief Returns simulated joint states. */
    const std::vector<comms::JointState>& joints() const { return joints_; }

    /** @brief Returns the latest IMU sample. */
    const comms::ImuSample& imu() const { return imu_; }

    /** @brief Returns the latest heartbeat info. */
    const comms::Heartbeat& heartbeat() const { return heartbeat_; }

    /** @brief Returns synthesized health readings. */
    const comms::HealthStatus& health() const { return health_; }

    /** @brief Returns the current camera frame header. */
    const comms::CameraFrameHeader& cameraHeader() const { return camera_header_; }

    /** @brief Returns the current depth frame header. */
    const comms::DepthFrameHeader& depthHeader() const { return depth_header_; }

private:
    SimulatorConfig config_;
    std::vector<comms::JointState> joints_;
    comms::ImuSample imu_{};
    comms::Heartbeat heartbeat_{};
    comms::HealthStatus health_{};
    comms::CameraFrameHeader camera_header_{};
    comms::DepthFrameHeader depth_header_{};
    std::uint32_t frame_counter_;
    FirstOrderLowPass temp_filter_;
    SlidingWindow vibration_window_;
};

}  // namespace oasc::firmware
