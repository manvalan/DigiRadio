// uses-cert: stamp-file GOLD 3062-62E5-572A-7930
/// @file
/// The committed data of the U14 operation, read from the files.
#pragma once

#include <fstream>
#include <iterator>

#include "service_bench.hpp"

namespace dsp::test {

/// The bytes of a file.
// uses-cert: stamp GOLD B569-18E1-AB46-5F59
inline Buffer fileBytes(const char* path)
{
    std::ifstream file{path, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// The committed self boot image of program v5.
// uses-cert: stamp GOLD 1DB3-0A84-FB3E-B047
inline Buffer committedSelfBoot()
{
    return fileBytes(SELFBOOT_V5_PATH);
}

/// The committed writer program.
// uses-cert: stamp GOLD 4FC2-E3B6-8229-14E1
inline Buffer committedWriter()
{
    return fileBytes(EEPROM_WRITER_PATH);
}

}  // namespace dsp::test
