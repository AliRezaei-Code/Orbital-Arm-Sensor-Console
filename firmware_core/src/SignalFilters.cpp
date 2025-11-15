#include "firmware_core/SignalFilters.h"

#include <algorithm>
#include <cmath>

namespace oasc::firmware {

FirstOrderLowPass::FirstOrderLowPass(float alpha)
    : alpha_(std::clamp(alpha, 0.0f, 1.0f)), state_(0.0f), initialized_(false) {}

void FirstOrderLowPass::reset(float value) {
    state_ = value;
    initialized_ = true;
}

float FirstOrderLowPass::filter(float sample) {
    if (!initialized_) {
        reset(sample);
        return state_;
    }
    state_ = alpha_ * sample + (1.0f - alpha_) * state_;
    return state_;
}

SlidingWindow::SlidingWindow(std::size_t capacity)
    : capacity_(capacity), samples_() {
    samples_.reserve(capacity_);
}

void SlidingWindow::push(float value) {
    if (samples_.size() == capacity_) {
        samples_.erase(samples_.begin());
    }
    samples_.push_back(value);
}

void SlidingWindow::clear() { samples_.clear(); }

float SlidingWindow::rms() const {
    if (samples_.empty()) {
        return 0.0f;
    }
    float sum_sq = 0.0f;
    for (auto value : samples_) {
        sum_sq += value * value;
    }
    return std::sqrt(sum_sq / static_cast<float>(samples_.size()));
}

}  // namespace oasc::firmware
