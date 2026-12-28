// uses-cert: stamp-file GOLD AC76-31E9-DC14-FDF8
/// @file
/// A crystal job check that answers what the test set.
#pragma once

#include <vector>

#include "radio_api/crystal_job_proposal.hpp"

namespace radio_api_test {

/// Confirms or refuses every value, as the test set, and keeps what it was
/// asked.
// uses-cert: stamp GOLD 83B6-3622-7CD4-610E
class FakeCrystalJobProposal final : public radio_api::ICrystalJobProposal {
public:
    /// The answer of every check; none by default, as with no job.
    bool confirmed = false;

    /// See the interface.
    // uses-cert: stamp GOLD 489D-5B44-D0CA-2BD0
    [[nodiscard]] bool confirms(
        const radio::command::ApplyCrystal& asked) const override
    {
        checked_.push_back(asked);
        return confirmed;
    }

    /// How many values were checked.
    // uses-cert: stamp GOLD 0F5F-164A-AE37-5F96
    [[nodiscard]] std::size_t checks() const noexcept
    {
        return checked_.size();
    }

private:
    mutable std::vector<radio::command::ApplyCrystal> checked_;
};

}  // namespace radio_api_test
