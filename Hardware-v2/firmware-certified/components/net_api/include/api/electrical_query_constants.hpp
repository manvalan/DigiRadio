// uses-cert: stamp-file GOLD 08EA-A0E1-3533-0A58
/// @file
/// Names and marks of the query of the electrical route.
#pragma once

#include <string_view>

namespace api {

/// Ends one "name=value".
constexpr char kPairEnd = '&';
/// Separates a name from its value.
constexpr char kPairValue = '=';
/// Name that asks for the series.
constexpr std::string_view kHistoryName = "history";
/// Name of the first minute of the page.
constexpr std::string_view kFromName = "from";
/// Value that asks for the series.
constexpr std::string_view kYes = "1";
/// Value that does not.
constexpr std::string_view kNo = "0";
/// Reason of a refused query.
constexpr std::string_view kInvalidQuery = "invalid_query";

}  // namespace api
