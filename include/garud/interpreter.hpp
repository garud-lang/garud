#pragma once

#include <iosfwd>

#include "garud/ast.hpp"

namespace garud {

// Runs a checked program (see checkProgram). Throws garud::Error (Phase::Run) on a runtime error.
// Output of show/write goes to `out`; read() reads lines from `in`.
void runProgram(const Program& program, std::istream& in, std::ostream& out);

}  // namespace garud
