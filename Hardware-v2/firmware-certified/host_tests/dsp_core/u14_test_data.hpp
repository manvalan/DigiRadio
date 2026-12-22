// uses-cert: stamp-file GOLD 1E4D-418E-E29A-2FE5
/// @file
/// The committed data of the U14 operation, read from the files.
#pragma once

#include <fstream>
#include <iterator>

#include "service_bench.hpp"

namespace dsp::test {

/// The bytes of a file.
// uses-cert: stamp GOLD 0F90-4D9B-ADD2-13DB
inline Buffer fileBytes(const char* path)
{
    std::ifstream file{path, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// The committed self boot image of program v5.
// uses-cert: stamp GOLD 1991-6BDA-3B68-6116
inline Buffer committedSelfBoot()
{
    return fileBytes(SELFBOOT_V5_PATH);
}

/// The committed writer program.
// uses-cert: stamp GOLD 14A9-8CB9-0A61-3A76
inline Buffer committedWriter()
{
    return fileBytes(EEPROM_WRITER_PATH);
}

}  // namespace dsp::test
