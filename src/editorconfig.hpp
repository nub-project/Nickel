#pragma once
#include "format.hpp"

#include <filesystem>

// The formatter options that the .editorconfig files from the file's folder upwards give to it.
FormatOptions editorConfigOptions(const std::filesystem::path &file);
