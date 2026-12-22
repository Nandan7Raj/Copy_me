#pragma once
#include <filesystem>
#include<string>
namespace fs = std::filesystem;
bool execute_copy(const fs::path& source_path, const fs::path& target_path);