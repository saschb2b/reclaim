// Keep the number of rows. Find the narrowest width that still holds them all.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

namespace reclaim {

template<class Measure>
std::vector<std::string> balanced_rows(std::string_view words, double wide, Measure measure) {
    std::vector<std::string> rows;
    while (!words.empty()) {
        const auto paragraph = words.substr(0, words.find('\n'));
        words.remove_prefix(std::min(paragraph.size() + 1, words.size()));
        if (measure(paragraph) <= wide) {
            rows.emplace_back(paragraph);
            continue;
        }
        // Any better fit has to break the longest row sooner. Try just below its width.
        double limit = wide;
        std::vector<std::string_view> best, trial;
        for (;;) {
            auto left = paragraph;
            double longest = 0;
            trial.clear();
            while (!left.empty()) {
                size_t end = left.size();
                double width = measure(left);
                while (width > limit) {
                    const size_t gap = left.rfind(' ', end - 1);
                    if (gap == std::string_view::npos || !gap) break;  // never cut a word in two
                    end = gap;
                    width = measure(left.substr(0, end));
                }
                longest = std::max(longest, width);
                trial.push_back(left.substr(0, end));
                left.remove_prefix(std::min(end + 1, left.size()));
            }
            if (!best.empty() && (trial.size() > best.size() || longest > limit)) break;
            best.swap(trial);
            if (best.size() == 1 || longest > wide || !longest) break;
            limit = std::nextafter(longest, 0.);
        }
        for (auto line : best) rows.emplace_back(line);
    }
    return rows;
}

}  // namespace reclaim
