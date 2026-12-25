#pragma once
#include <iosfwd>

// Speaks the Language Server Protocol until the client says exit. Returns the process exit code.
int serveLsp(std::istream &in, std::ostream &out);
