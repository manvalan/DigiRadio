// uses-cert: stamp-file GOLD 491E-115F-2526-8EF8
/// @file
/// The files of the committed v6 export, read at test time.
#pragma once

#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace dsp::test {

/// The whole text of the export file that ends with the suffix.
// uses-cert: stamp GOLD 31FB-17F2-002A-08A4
inline std::string exportV6(std::string_view suffix)
{
    std::ifstream file{std::string{DSP_V6_EXPORT_STEM}.append(suffix)};
    return {std::istreambuf_iterator<char>{file}, {}};
}

}  // namespace dsp::test
