//
// Created by Szymon on 12/12/2026.
//

#ifndef agent_STREAMER
#define agent_STREAMER

#include "Parser.h"
#include "libperun32.h"

class Streamer
{
public:
    Streamer() = default;

    bool StartStream(const Configuration& config);
    bool StopStream();

    std::vector<Perun32::Sample> ReadSamples();

};


#endif // agent_STREAMER
#
