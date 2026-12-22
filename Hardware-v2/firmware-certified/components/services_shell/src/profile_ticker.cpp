// uses-cert: stamp-file GOLD B359-F627-0D80-C732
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

// uses-cert: stamp GOLD CDD0-1A49-D683-93BB
ProfileTicker::ProfileTicker(svc::ProfileBook& book) noexcept : book_(book) {}

// uses-cert: stamp GOLD 2BCD-D61B-A65D-BEB5
void ProfileTicker::tick(core::Instant<core::ms> now) { book_.tick(now); }

}  // namespace svc_shell
