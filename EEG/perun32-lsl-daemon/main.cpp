#include "include/Parser.h"
#include "include/Publisher.h"
#include "include/Streamer.h"

static constexpr uint16_t kVID = 0x16d0;
static constexpr uint16_t kPID = 0x0fab;

using namespace std::chrono_literals;
int main(int argc, char* argv[])
{
   // optional first argument: path to config file
   const std::string config_path = argc > 1 ? argv[1] : std::string(Parser::default_config_path);
   const auto config = Parser::Parse(config_path);
   Streamer streamer{kVID, kPID};
   if (!streamer.Connect())
   {
      return 1;
   }
   if (streamer.StartStream(config))
   {
      const auto end = std::chrono::steady_clock::now() + 10s;
      while (std::chrono::steady_clock::now() < end)
      {
         auto samples = streamer.ReadSamples();
      }
   }

   streamer.StopStream();

   return 0;
}
