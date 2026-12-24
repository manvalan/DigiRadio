// uses-cert: stamp-file GOLD CB69-EA3D-1FB8-73CE
/// @file
/// Health names of the program source and of the file defects.

#include "dsp/program_source.hpp"

#include <cstddef>

#include "dsp/dsp_program_file_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 9B85-AF61-521B-500B
std::string_view healthText(ProgramSource source)
{
    return kProgramSourceNames[static_cast<std::size_t>(source)];
}

// uses-cert: stamp GOLD 05F4-7D68-F449-400B
std::string_view healthText(ProgramFileDefect defect)
{
    return kProgramFileDefectNames[static_cast<std::size_t>(defect)];
}

}  // namespace dsp
