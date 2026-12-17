//
// Created by Szymon on 12/12/2026.
//

#ifndef libperun32_IMPEDANCE_CALCULATOR_H
#define libperun32_IMPEDANCE_CALCULATOR_H

#include <array>
#include <cstdint>
#include <vector>

#include "libperun32.h"

// Turns raw samples of an amp working in impedance mode into impedance of every channel.
// In this mode the amp injects a small AC current (6 nA) with frequency fs/4 into every electrode.
// Voltage of that tone is proportional to the impedance so we measure how big the tone is
class ImpedanceCalculator
{
public:
    static constexpr std::size_t CHANNELS = 32;

    // Call before every impedance measurement
    void start(double sampling_rate_hz, double microvolts_per_count);

    // One sample = raw ADC counts of all channels
    void push(const std::array<std::int32_t, CHANNELS> &counts);

    // Impedance in kOhm for every channel, infinity when it cannot be measured
    [[nodiscard]] Perun32::Impedance kiloOhms() const;

private:
    struct Channel
    {
        double z1{0.0}, z2{0.0}; // state of the filter
        std::vector<double> squares{}; // last average_size_ squared outputs of the filter (ring buffer)
        std::size_t next{0}; // where the next value goes
        std::uint64_t pushed{0}; // number of samples that this channel has received
        std::uint64_t last_saturated{0}; // number of the last sample that was at the rail, 0 = never
        std::uint64_t last_big_dc{0}; // number of the last sample with big DC offset, 0 = never
    };

    bool recently(std::uint64_t pushed, std::uint64_t event) const;

    std::array<Channel, CHANNELS> channels_{};
    double b0_{0.0}, b2_{0.0}, a1_{0.0}, a2_{0.0}; // filter weights
    double sampling_rate_hz_{0.0};
    double microvolts_per_count_{0.0};
    std::size_t average_size_{0};
};

#endif // libperun32_IMPEDANCE_CALCULATOR_H
