// uses-cert: stamp-file GOLD 35FA-1581-01F6-0C24
/// @file
/// The gate to writing U3.

#include "storage/flash_session.hpp"

#include <optional>

namespace storage {

namespace {

/// Why the part answering now is not the probed one, if it is not.
// uses-cert: stamp GOLD CB0C-339F-2491-C8BC
std::optional<FlashRefusal> identityRefusal(
    const platform::PlatformResult<JedecId>& now, const JedecId& probed)
{
    if (!now) {
        return FlashRefusal::ReadFailed;
    }
    return *now == probed ? std::nullopt
                          : std::optional{FlashRefusal::IdentityChanged};
}

}  // namespace

// uses-cert: stamp GOLD BF34-592E-683F-4B37
std::expected<WriteSession, FlashRefusal> FlashSession::open()
{
    if (ota_.activity() == OtaActivity::Running) {
        return std::unexpected{FlashRefusal::OtaRunning};
    }
    const auto probed = probe_.id();
    if (!probed) {
        return std::unexpected{FlashRefusal::NotProbed};
    }
    const auto refusal = identityRefusal(io_.identity(), *probed);
    if (refusal) {
        return std::unexpected{*refusal};
    }
    return WriteSession{io_};
}

}  // namespace storage
