// uses-cert: stamp-file GOLD B7D2-B5A2-D480-2274
/// @file
/// The return of the crystal to the values without the NVS record.

#include "radio/crystal_factory.hpp"

namespace radio {

// uses-cert: stamp GOLD CA79-4CCC-98DC-B31D
CrystalFactory::CrystalFactory(CrystalSettings& settings, IXtalStore& store,
                               const ResolvedCrystal& fallback) noexcept
    : settings_(settings), store_(store), fallback_(fallback)
{
}

// uses-cert: stamp GOLD CD4D-F776-BCB8-AA8F
std::expected<ResolvedCrystal, XtalError> CrystalFactory::run()
{
    const auto erased = store_.erase();
    if (!erased) {
        return std::unexpected(erased.error());
    }
    settings_.restore(fallback_);
    return fallback_;
}

}  // namespace radio
