#pragma once

#include <array>
#include <filesystem>
#include <string_view>

namespace fallout::maine {

constexpr int numberedPatchCount = 1000;

inline int defaultPatchNumber(std::string_view name)
{
    if (name.size() != sizeof("patch000.dat") - 1) return -1;
    const auto lower = [](char ch) {
        return ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch;
    };
    constexpr std::string_view pattern = "patch000.dat";
    int number = 0;
    for (std::size_t index = 0; index < name.size(); ++index) {
        const char ch = name[index];
        if (index >= 5 && index < 8) {
            if (ch < '0' || ch > '9') return -1;
            number = number * 10 + ch - '0';
        } else if (lower(ch) != pattern[index]) {
            return -1;
        }
    }
    return number;
}

inline bool findDefaultPatches(const std::filesystem::path& directory,
    std::array<bool, numberedPatchCount>& present)
{
    present.fill(false);
    std::error_code error;
    std::filesystem::directory_iterator entries(directory, error), end;
    for (; !error && entries != end; entries.increment(error)) {
        const int number = defaultPatchNumber(entries->path().filename().u8string());
        if (number >= 0) present[number] = true;
    }
    return !error;
}

} // namespace fallout::maine
