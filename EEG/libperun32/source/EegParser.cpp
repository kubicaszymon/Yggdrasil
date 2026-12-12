//
// Created by Szymon on 11/11/2026.
//

#include "../include/EegParser.h"
#include "definitions.h"

void EegParser::init(const std::uint32_t amp_start_time_us, const double pi_start_time_s)
{
    reset();
    pi_start_time_s_ = pi_start_time_s;
    last_amp_us_ = amp_start_time_us;
    elapsed_us_ = 0;
}

void EegParser::push(const std::vector<std::uint8_t> &chunk, std::vector<Perun32::Sample> &out)
{
    buffer_.insert(buffer_.end(), chunk.begin(), chunk.end());
    std::size_t pos{0};
    // Check whether we already have full frame or we need to collect more chunks to have one
    while (buffer_.size() - pos >= IsoCommunication::FRAME_SIZE)
    {
        // Put to parse pointer that points to the start of each frame
        out.push_back(parseFrame(buffer_.data() + pos));
        // pos will always point at the start of entire frame
        pos += IsoCommunication::FRAME_SIZE;
    }
    // Erase from buffer parsed fragment
    // If we didn't parse anything then pos = 0 so we won't erase anything but wait for more data
    buffer_.erase(buffer_.begin(), buffer_.begin() + static_cast<std::ptrdiff_t>(pos));
}

Perun32::Sample EegParser::parseFrame(const std::uint8_t *data)
{
    Perun32::Sample sample;

    // The amp counter has 24 bits and wraps every 16.78 s, so we only add the difference to the previous reading
    const std::uint32_t amp_us = data[0] | (data[1] << 8) | (data[2] << 16);
    elapsed_us_ += (amp_us - last_amp_us_) & 0xFFFFFF;
    last_amp_us_ = amp_us;

    // the real PI time does not matter at all so we just add amplifier time to add time so in the end we have proper amp time without any synchronization!
    sample.timestamp = pi_start_time_s_ + static_cast<double>(elapsed_us_) * 1e-6;
    sample.events = static_cast<std::uint8_t>(data[3] ^ 0x0F);
    data += 4;

    std::array<std::int32_t, 32> raw{};
    bool status_ok = true;
    for (int adc = 0; adc < 4; adc++)
    {
        if ((get24Bits(data) >> 20) != 0xC)
        {
            status_ok = false;
        }

        data += 3;
        for (int ch = 0; ch < 8; ch++)
        {
            raw[adc * 8 + ch] = static_cast<std::int32_t>(get24Bits(data) ^ 0x800000u) - 0x800000;
            data += 3;
        }
    }

    if (false == status_ok)
    {
        ++bad_status_frames_;
    }

    for (std::size_t i = 0; i < 32; i++)
    {
        // reorder once so for example index = 3 (T6) becomes index = 18 in sample channels vector
        sample.channels[i] = raw[EegData::layout32.raw_index[i]];
    }
    return sample;
}

std::uint32_t EegParser::get24Bits(const std::uint8_t *data)
{
    return (static_cast<std::uint32_t>(data[0]) << 16) | (static_cast<std::uint32_t>(data[1]) << 8) | data[2];
}

void EegParser::reset()
{
    buffer_.clear();
}
