// uses-cert: stamp-file GOLD 9D41-BB11-F303-EDE3
/// @file
/// The diagnostic report the diag tests share.
#pragma once

#include "api/diag_views.hpp"
#include "diag_test_constants.hpp"

namespace api_test {

/// A check with a name and an outcome.
// uses-cert: stamp GOLD 3059-BD94-353B-0858
inline api::DiagCheck check(const char *name, api::CheckOutcome outcome)
{
    return api::DiagCheck{name, outcome, "read"};
}

/// Firmware figures of a sample run.
// uses-cert: stamp GOLD 6641-6DB5-2C2A-8230
inline api::DiagFirmware sampleFirmware()
{
    return api::DiagFirmware{{"2.0", "v6.0", "Dec 21 2026 10:00:00"},
                             {kResetCode, kUptimeSeconds, kHeapFree,
                              kHeapMin, kPsramFree}};
}

/// System figures of a sample run.
// uses-cert: stamp GOLD B3DD-D4AB-C70D-6987
inline api::DiagSystem sampleSystem()
{
    return api::DiagSystem{
        {"power_on", static_cast<std::uint32_t>(kUptimeSeconds), "ota_0",
         false},
        {kHeapFree, kHeapMin, kLargestBlock},
        {"ready", true},
        {{"httpd", kStackFree}},
        {true, kMillivolts, kPercent, kChargerStatus, kChargerFault}};
}

/// The body of the sample run with one check of each outcome, member by
/// member as the legacy firmware writes it.
constexpr char kSampleDiagBody[] =
    R"({"ok":false,"passed":1,"failed":1,"skipped":1,)"
    R"("serial":"0004000000000001",)"
    R"("firmware":{"version":"2.0","idf":"v6.0",)"
    R"("built":"Dec 21 2026 10:00:00","reset_reason":1,"uptime_s":120,)"
    R"("heap_free":200000,"heap_min":150000,"psram_free":8000000},)"
    R"("checks":[{"name":"si4684","status":"pass","detail":"read"},)"
    R"({"name":"battery","status":"skip","detail":"read"},)"
    R"({"name":"wifi","status":"fail","detail":"read"}],)"
    R"("system":{"reset_reason":"power_on","uptime_s":120,)"
    R"("heap_free":200000,"heap_min_free":150000,)"
    R"("heap_largest_block":90000,"partition":"ota_0",)"
    R"("ota_pending_verify":false,"si4684_store":"ready",)"
    R"("si4684_embedded":true,"stack_min_free":{"httpd":800},)"
    R"("power":{"valid":true,"mv":3900,"percent":80,"bq_status":36,)"
    R"("bq_fault":0}}})";

}  // namespace api_test
