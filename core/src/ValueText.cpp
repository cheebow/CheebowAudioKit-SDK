// SPDX-License-Identifier: AGPL-3.0-or-later
#include "cheebow/audio/ValueText.h"

#include "cheebow/audio/NumberText.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace cheebow::audio
{
namespace
{
std::string lowered (std::string_view s)
{
    std::string out (s);
    for (auto& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char> (c - 'A' + 'a');
    return out;
}

std::string_view trimmed (std::string_view s) noexcept
{
    auto space = [] (char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; };
    while (! s.empty() && space (s.front())) s.remove_prefix (1);
    while (! s.empty() && space (s.back())) s.remove_suffix (1);
    return s;
}
} // namespace

std::optional<float> parseValueText (std::string_view text, std::string_view unit, float minValue, float maxValue, bool silentAtMinimum)
{
    const std::string unitLower = lowered (unit);
    const std::string whole = lowered (trimmed (text));

    if (silentAtMinimum && unitLower == "db")
    {
        // 無音: 負の無限大だけ。"inf" や "+inf" は下限ではない
        std::string_view rest = whole;
        if (rest.starts_with ("-inf"))
        {
            rest.remove_prefix (4);
            if (rest.starts_with ("inity")) rest.remove_prefix (5);
            rest = trimmed (rest);
            if (rest.empty() || rest == "db") return minValue;
        }
    }

    const auto split = splitNumberAndSuffix (whole);
    if (! split.has_value()) return std::nullopt;
    double value = split->value;
    const std::string_view suffix = split->suffix;

    if (unitLower == "hz")
    {
        if (suffix == "k" || suffix == "khz") value *= 1000.0;
        else if (! (suffix.empty() || suffix == "hz")) return std::nullopt;
    }
    else if (unitLower == "s")
    {
        if (suffix == "ms") value *= 0.001;
        else if (suffix.empty()) { if (value > static_cast<double> (maxValue)) value *= 0.001; } // 単位なしで範囲を超える数は ms のつもり
        else if (suffix != "s") return std::nullopt;
    }
    else if (unitLower == "ms")
    {
        if (suffix == "s") value *= 1000.0;
        else if (! (suffix.empty() || suffix == "ms")) return std::nullopt;
    }
    else if (! (suffix.empty() || (! unitLower.empty() && suffix == unitLower)))
    {
        return std::nullopt;
    }

    if (! std::isfinite (value)) return std::nullopt;
    return static_cast<float> (std::clamp (value, static_cast<double> (minValue), static_cast<double> (maxValue)));
}
} // namespace cheebow::audio
