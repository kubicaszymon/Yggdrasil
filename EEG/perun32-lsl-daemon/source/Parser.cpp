//
// Created by Szymon on 12/12/2026.
//

#include "../include/Parser.h"
#include "../third_party/inih/cpp/INIReader.h"

static Perun32::SamplingRate SamplingRateFromLong(const long rate)
{
    if (rate == 500)
        return Perun32::SamplingRate::Hz500;
    if (rate == 1000)
        return Perun32::SamplingRate::Hz1000;
    if (rate == 2000)
        return Perun32::SamplingRate::Hz2000;
    if (rate == 4000)
        return Perun32::SamplingRate::Hz4000;
    if (rate == 8000)
        return Perun32::SamplingRate::Hz8000;
    if (rate == 16000)
        return Perun32::SamplingRate::Hz16000;

    return Perun32::SamplingRate::Undefined;
}

Configuration Parser::Parse(const std::string& config_path)
{

    Configuration config{};
    const INIReader reader(config_path);
    if (reader.ParseError() < 0)
    {
        return config;
    }

    config.impedance = reader.GetInteger("stream", "impedance", -1);
    config.sampling_rate = SamplingRateFromLong(reader.GetInteger("stream", "sampling rate", -1));

    return config;
}
