//
// Created by Szymon on 12/12/2026.
//

#include "../include/Streamer.h"
Streamer::Streamer(const uint16_t vid, const uint16_t pid)
    : device_(Perun32{vid, pid})
{}

Streamer::~Streamer()
{
    device_.disconnect();
}

bool Streamer::Connect() const
{
    return device_.connect();
}

bool Streamer::StartStream(const Configuration &config)
{
    return false;
}

bool Streamer::StopStream()
{
    return false;
}

std::vector<Perun32::Sample> Streamer::ReadSamples()
{
    return std::vector<Perun32::Sample>{};
}
