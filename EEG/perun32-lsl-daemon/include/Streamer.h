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
    Streamer(uint16_t vid, uint16_t pid);
    ~Streamer();

    [[nodiscard]] bool Connect() const;

    bool StartStream(const Configuration& config);
    bool StopStream();

    std::vector<Perun32::Sample> ReadSamples();
private:
    Perun32 device_;
};


#endif // agent_STREAMER
#
