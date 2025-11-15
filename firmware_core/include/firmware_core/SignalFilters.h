#pragma once

#include <cstddef>
#include <vector>

namespace oasc::firmware {

/**
 * @brief Simple exponential low-pass filter mimicking embedded-friendly math.
 */
class FirstOrderLowPass {
public:
    /**
     * @brief Constructs the filter with a smoothing factor in [0,1].
     * @param alpha Weight applied to the new sample (higher -> more responsive).
     */
    explicit FirstOrderLowPass(float alpha = 0.2f);

    /**
     * @brief Resets the internal state to a provided value.
     * @param value New steady-state value.
     */
    void reset(float value);

    /**
     * @brief Filters a new sample and returns the smoothed output.
     * @param sample Raw measurement to filter.
     */
    float filter(float sample);

private:
    float alpha_;
    float state_;
    bool initialized_;
};

/**
 * @brief Maintains a window of samples to compute RMS and simple FFT proxies.
 */
class SlidingWindow {
public:
    /** @brief Creates a window with a fixed capacity. */
    explicit SlidingWindow(std::size_t capacity = 64);

    /** @brief Adds a sample and evicts the oldest if necessary. */
    void push(float value);

    /** @brief Returns the most recent samples in chronological order. */
    const std::vector<float>& samples() const { return samples_; }

    /** @brief Clears stored samples and resets accumulators. */
    void clear();

    /** @brief Computes root-mean-square of the stored samples. */
    float rms() const;

private:
    std::size_t capacity_;
    std::vector<float> samples_;
};

}  // namespace oasc::firmware
