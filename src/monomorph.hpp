#pragma once
#include <vector>

#include "ast.hpp"
#include "diag.hpp"

// Replaces every call of a generic function by a call of a copy specialised to the call's type arguments. The copies
// are appended to the module of the generic function and shared between call sites. Run after sema.
std::vector<Diagnostic> monomorphize(Project &project);
