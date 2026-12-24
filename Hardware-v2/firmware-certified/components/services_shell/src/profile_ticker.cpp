// uses-cert: stamp-file GOLD F4A4-33DE-BEE4-D2BB
/// @file
/// Periodic work of the sound profiles.

#include "svc_shell/profile_ticker.hpp"

#include <cstddef>

#include "svc/profile_constants.hpp"
#include "svc_shell/services_shell_constants.hpp"

// The stored profiles must fit the store, or saving them fails only at run
// time.
static_assert(svc::kProfileBlobBytes <=
                  static_cast<std::size_t>(
                      svc_shell::kServicesBlobMaxBytes.value()),
              "the profiles must fit the services store");

namespace svc_shell {

// uses-cert: stamp GOLD A861-B2D9-AF18-8BD5
ProfileTicker::ProfileTicker(svc::ProfileBook& book) noexcept : book_(book) {}

// uses-cert: stamp GOLD FCEA-CCD4-7E2D-CDB1
void ProfileTicker::tick(core::Instant<core::ms> now) { book_.tick(now); }

}  // namespace svc_shell
