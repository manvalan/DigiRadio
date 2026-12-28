// uses-cert: stamp-file GOLD 6771-1C29-A54D-9243
/// @file
/// The crystal job port before and after the radio exists.
#include "composition/late_crystal_job.hpp"

namespace composition {
namespace {

/// What a call answers while no radio is attached.
constexpr auto kNoJob = std::unexpected(api::JobFailure::Unavailable);

}  // namespace

// uses-cert: stamp GOLD 10A1-1CF5-63F3-FEAF
void LateCrystalJob::attach(api::ICrystalJob& job) noexcept { job_ = &job; }

std::expected<api::CrystalJobView, api::JobFailure>
// uses-cert: stamp GOLD 0E92-EE77-8A30-A101
LateCrystalJob::snapshot() const
{
    if (job_ == nullptr) {
        return kNoJob;
    }
    return job_->snapshot();
}

// uses-cert: stamp GOLD 4C0E-E88B-2C58-0FC9
std::expected<void, api::JobFailure> LateCrystalJob::start(
    const api::CrystalJobRequest& request)
{
    if (job_ == nullptr) {
        return kNoJob;
    }
    return job_->start(request);
}

// uses-cert: stamp GOLD D63D-0039-E971-88CF
std::expected<void, api::JobFailure> LateCrystalJob::cancel()
{
    if (job_ == nullptr) {
        return kNoJob;
    }
    return job_->cancel();
}

std::expected<api::CrystalInUseView, api::JobFailure>
// uses-cert: stamp GOLD D27A-1E81-0EB7-F90A
LateCrystalJob::factory()
{
    if (job_ == nullptr) {
        return kNoJob;
    }
    return job_->factory();
}

}  // namespace composition
