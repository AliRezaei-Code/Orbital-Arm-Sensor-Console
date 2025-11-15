#include "firmware_core/SensorSimulator.h"

#include <cmath>
#include <numbers>

namespace oasc::firmware {
namespace {

/** @brief Hard-coded semantic version for telemetry. */
constexpr std::uint32_t kFirmwareVersion = 0x00010000;

/** @brief Deterministic pseudo-noise used to avoid random dependencies. */
float pseudoNoise(double t, double phase) {
    return static_cast<float>(std::sin(t * 3.7 + phase) * 0.005);
}

}  // namespace

SensorSimulator::SensorSimulator(SimulatorConfig config)
    : config_(config),
      joints_(config.joint_count),
      frame_counter_(0),
      temp_filter_(0.05f),
      vibration_window_(128) {
    heartbeat_.firmware_version = kFirmwareVersion;
}

void SensorSimulator::setConfig(const SimulatorConfig& config) {
    config_ = config;
    joints_.assign(config_.joint_count, {});
    frame_counter_ = 0;
    temp_filter_.reset(20.0f);
    vibration_window_.clear();
}

void SensorSimulator::update(double sim_time_s) {
    const double omega = 2.0 * std::numbers::pi * config_.joint_frequency_hz;

    for (std::size_t i = 0; i < joints_.size(); ++i) {
        const double phase = static_cast<double>(i) * 0.5;
        auto& joint = joints_[i];
        joint.joint_id = static_cast<std::uint8_t>(i);
        joint.position_rad = static_cast<float>(std::sin(omega * sim_time_s + phase));
        joint.velocity_rad_s = static_cast<float>(omega * std::cos(omega * sim_time_s + phase));
        joint.torque_nm = 0.5f * joint.position_rad + 0.05f * joint.velocity_rad_s;
    }

    const auto jointVel = [&](std::size_t idx) -> float {
        if (joints_.empty()) {
            return 0.0f;
        }
        return joints_[idx % joints_.size()].velocity_rad_s;
    };

    imu_.gx = 0.1f * jointVel(0) + pseudoNoise(sim_time_s, 0.0);
    imu_.gy = 0.1f * jointVel(1) + pseudoNoise(sim_time_s, 1.0);
    imu_.gz = 0.05f * jointVel(2) + pseudoNoise(sim_time_s, 2.0);
    imu_.ax = 0.01f * std::sin(sim_time_s) + pseudoNoise(sim_time_s, 0.5);
    imu_.ay = 0.01f * std::cos(sim_time_s * 0.5) + pseudoNoise(sim_time_s, 1.5);
    imu_.az = 9.81f + 0.01f * std::sin(sim_time_s * 0.25);

    vibration_window_.push(imu_.gx);
    vibration_window_.push(imu_.gy);
    vibration_window_.push(imu_.gz);

    heartbeat_.uptime_ms = static_cast<std::uint32_t>(sim_time_s * 1000.0);

    const float temp_target = 20.0f + 5.0f * std::sin(sim_time_s * 0.01);
    health_.temperature_c = temp_filter_.filter(temp_target);
    health_.supply_voltage_v = 27.8f + 0.2f * std::sin(sim_time_s * 0.05f);
    health_.error_flags = (vibration_window_.rms() > 0.2f) ? 0x1 : 0x0;

    camera_header_.frame_id = frame_counter_;
    camera_header_.timestamp_ns = static_cast<std::uint64_t>(sim_time_s * 1'000'000'000.0);
    camera_header_.width = config_.image_width;
    camera_header_.height = config_.image_height;
    camera_header_.format = comms::PixelFormat::Rgb8;

    depth_header_ = {
        .frame_id = frame_counter_,
        .timestamp_ns = camera_header_.timestamp_ns,
        .width = static_cast<std::uint16_t>(config_.image_width / 2),
        .height = static_cast<std::uint16_t>(config_.image_height / 2),
    };

    ++frame_counter_;
}

}  // namespace oasc::firmware
