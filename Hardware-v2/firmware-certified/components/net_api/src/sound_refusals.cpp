// uses-cert: stamp-file GOLD 3F32-789F-F137-81EB
/// @file
/// The names of the refusals.

#include "api/sound_refusals.hpp"


#include <cstddef>

#include "api/sound_v6_keys.hpp"

namespace api {

// uses-cert: stamp GOLD 9EF6-B857-E987-4D24
std::string_view nameOf(SoundRefusal refusal)
{
    return words::kRefusals[static_cast<std::size_t>(refusal)];
}

}  // namespace api
