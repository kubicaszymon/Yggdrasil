//
// Created by Szymon on 12/12/2026.
//

#include "../include/ImpedanceCalculator.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

#include "definitions.h"

void ImpedanceCalculator::start(const double sampling_rate_hz, const double microvolts_per_count)
{
    sampling_rate_hz_ = sampling_rate_hz;
    microvolts_per_count_ = microvolts_per_count;
    average_size_ = sampling_rate_hz > ImpedanceMeasurement::LONG_AVERAGE_FROM_HZ ? ImpedanceMeasurement::LONG_AVERAGE : ImpedanceMeasurement::SHORT_AVERAGE;

    // peak filter (band-pass) around fs/4 = pi/2 radians per sample
    constexpr double PI = 3.14159265358979323846;
    constexpr double w0 = PI/2.0;
    constexpr double bandwidth = w0/ImpedanceMeasurement::FILTER_Q;
    const double beta = std::tan(bandwidth/2.0);
    const double gain = 1.0/(1.0 + beta);
    b0_ = 1.0 - gain;
    b2_ = -(1.0 - gain);
    a1_ = -2.0 * gain * std::cos(w0);
    a2_ = 2.0 * gain - 1.0;

    for (auto& channel : channels_)
    {
        channel = Channel{};
        channel.squares.assign(average_size_, 0.0);
    }
}

void ImpedanceCalculator::push(const std::array<std::int32_t, CHANNELS> &counts)
{
    for (std::size_t i = 0; i < CHANNELS; i++)
    {
        Channel &channel = channels_[i];
        const double x = counts[i] * microvolts_per_count_;

        if (0 == channel.pushed)
        {
            // start the filter as if the input was always equal to the first sample
            // without it a big DC offset would look like a huge signal at the beginning
            channel.z1 = -b0_ * x;
            channel.z2 = b2_ * x;
        }
        ++channel.pushed;

        const double y = b0_ * x + channel.z1;
        channel.z1 = -a1_ * y + channel.z2;
        channel.z2 = b2_ * x - a2_ * y;

        channel.squares[channel.next] = y * y;
        channel.next = (channel.next + 1) % average_size_;

        if (std::abs(counts[i]) >= ImpedanceMeasurement::SATURATION_COUNTS)
        {
            channel.last_saturated = channel.pushed;
        }
        if (std::abs(counts[i]) > ImpedanceMeasurement::BIG_DC_COUNTS)
        {
            channel.last_big_dc = channel.pushed;
        }
    }
}

Perun32::Impedance ImpedanceCalculator::kiloOhms() const
{
    // double has a real infinity (an integer type would give 0 here)
    constexpr double INFINITY_VALUE = std::numeric_limits<double>::infinity();

    Perun32::Impedance result{};

    for (std::size_t i = 0; i < CHANNELS; i++)
    {
        const Channel &channel = channels_[i];

        // THe average needs to be full, and we also wait for the filter to settle
        if (channel.pushed < 2 * average_size_)
        {
            result.kilo_ohms[i] = INFINITY_VALUE;
            continue;
        }

        double sum = 0.0;
        for (const double square : channel.squares)
        {
            sum += square;
        }
        const double rms = std::sqrt(sum / static_cast<double>(average_size_));
        const double amplitude = std::sqrt(2.0) * rms;
        double kohm = amplitude / ImpedanceMeasurement::TEST_CURRENT_NA;
        kohm = (kohm - ImpedanceMeasurement::CALIBRATION_OFFSET) / ImpedanceMeasurement::CALIBRATION_GAIN;

        if (recently(channel.pushed, channel.last_saturated))
        {
            kohm = INFINITY_VALUE;
        }
        else if (sampling_rate_hz_ > ImpedanceMeasurement::DC_HEURISTIC_FROM_HZ && recently(channel.pushed, channel.last_big_dc)
            && kohm < ImpedanceMeasurement::BIG_DC_MAX_KOHM)
        {
            kohm = INFINITY_VALUE;
        }
        // calibration can give a small negative value for a very low impedance
        result.kilo_ohms[i] = std::max(0.0, kohm);
    }
    return result;
}

bool ImpedanceCalculator::recently(const std::uint64_t pushed, const std::uint64_t event) const
{
    return 0 != event && pushed - event < average_size_;
}
