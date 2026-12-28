// uses-cert: stamp-file GOLD F5AC-EEA1-6C46-7950
/// @file
/// JSON of the crystal job.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/crystal_job_views.hpp"

namespace api {

/// Body of POST /api/tuner/xtal-job: {"station":kHz,"second":kHz,
/// "trim":"search|keep"}. The station is needed; without "trim" the job
/// searches CTUN.
[[nodiscard]] std::expected<CrystalJobRequest, ApiError>
parseCrystalJobRequest(std::string_view body);

/// Answer to GET /api/tuner/xtal-job.
[[nodiscard]] std::string serializeCrystalJob(const CrystalJobView& job);

/// Answer to the factory: the values in use.
[[nodiscard]] std::string serializeCrystalInUse(
    const CrystalInUseView& inUse);

}  // namespace api
