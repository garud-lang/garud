#pragma once

#include "garud/ast.hpp"

namespace garud {

// Name resolution, type checking and mutability/return analysis.
// Throws garud::Error (Phase::Check) on the first problem. On success the AST is
// annotated for the interpreter: Expr::type, variable slots, resolved calls,
// struct field indices, FnDecl::slotCount and Program::mainFn.
void checkProgram(Program& program);

}  // namespace garud
