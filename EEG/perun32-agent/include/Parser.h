//
// Created by Szymon on 12/12/2026.
//

#ifndef agent_PARSER
#define agent_PARSER

#include "libperun32.h"
#include <string_view>

struct Configuration
{
    Perun32::SamplingRate sampling_rate{Perun32::SamplingRate::Undefined};
    bool impedance{false};
};

class Parser
{
public:
    Parser() = delete;

    static constexpr std::string_view config_path{"/home/eegpi/EEG/stream_config.ini"};

    static Configuration Parse();

};


#endif // agent_PARSER
