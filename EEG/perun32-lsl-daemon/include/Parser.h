//
// Created by Szymon on 12/12/2026.
//

#ifndef agent_PARSER
#define agent_PARSER

#include "libperun32.h"
#include <string>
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
    // used when no path is given on the command line
    static constexpr std::string_view default_config_path{"/home/eegpi/EEG/stream_config.ini"};
    static Configuration Parse(const std::string& config_path);
};


#endif // agent_PARSER
