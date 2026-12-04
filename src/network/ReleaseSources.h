#pragma once

namespace release_sources {
constexpr const char* const kUrls[] = {
    // CrossMonk releases only. A CrossMonk device must never be offered a
    // CrossNext build: that would replace this firmware with another project's.
    "https://api.github.com/repos/Snouzy/crossmonk/releases/latest",
};
constexpr int kCount = static_cast<int>(sizeof(kUrls) / sizeof(kUrls[0]));
}  // namespace release_sources
