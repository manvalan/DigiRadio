// uses-cert: stamp-file GOLD C543-E70D-2C95-B67E
/// @file
/// Reading of DAB_DIGRAD_STATUS.

#include "radio/dab_signal.hpp"

#include "radio/dab_constants.hpp"
#include "reply_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD 855A-01D1-D0A9-31AA
RadioResult<DabSignal> parseDigradStatus(const SiReply& reply) noexcept
{
    if (reply.payload().size() < kDigradPayloadBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return DabSignal{};
}

}  // namespace radio
