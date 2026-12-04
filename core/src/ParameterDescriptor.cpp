// SPDX-License-Identifier: AGPL-3.0-or-later
// 由来: SONOVEIL Source/Core/ParameterRegistry.cpp の値の変換 (docs/REUSE_LOG.md)。
#include "cheebow/audio/ParameterDescriptor.h"

#include <algorithm>
#include <unordered_set>

namespace cheebow::audio
{
float skewExponent (const ParameterDescriptor& d) noexcept
{
    if (! d.isSkewed() || d.kind != ParamKind::continuous) return 1.0f;
    const float proportion = (d.skewCentre - d.minValue) / (d.maxValue - d.minValue);
    if (! (proportion > 0.0f && proportion < 1.0f)) return 1.0f;
    return std::log (0.5f) / std::log (proportion);
}

static float snap (const ParameterDescriptor& d, float value) noexcept
{
    if (d.kind == ParamKind::toggle) return value >= 0.5f ? 1.0f : 0.0f; // juce::AudioParameterBool と同じ
    // 選択肢: nearbyint (偶数丸め) は juce::roundToInt と同じ結果になる
    if (d.kind != ParamKind::continuous) return std::nearbyint (value);
    // 刻み: juce::NormalisableRange::snapToLegalValue と同じ式 (ちょうど中間は上へ)。
    // SONOVEIL の元の実装は偶数丸めで、中間の値でホスト側と刻み 1 つ分ずれることがあった。
    if (d.interval > 0.0f) return d.minValue + d.interval * std::floor ((value - d.minValue) / d.interval + 0.5f);
    return value;
}

float sanitise (const ParameterDescriptor& d, float value) noexcept
{
    if (! std::isfinite (value)) return d.defaultValue;
    return std::clamp (snap (d, std::clamp (value, d.minValue, d.maxValue)), d.minValue, d.maxValue);
}

float toNormalised (const ParameterDescriptor& d, float value) noexcept
{
    const float span = d.maxValue - d.minValue;
    if (span <= 0.0f) return 0.0f;
    const float proportion = std::clamp ((sanitise (d, value) - d.minValue) / span, 0.0f, 1.0f);
    const float skew = skewExponent (d);
    return skew == 1.0f ? proportion : std::pow (proportion, skew); // NOLINT: 1.0f は「スキューなし」の印
}

float fromNormalised (const ParameterDescriptor& d, float normalised) noexcept
{
    float proportion = std::isfinite (normalised) ? std::clamp (normalised, 0.0f, 1.0f) : toNormalised (d, d.defaultValue);
    const float skew = skewExponent (d);
    if (skew != 1.0f && proportion > 0.0f) proportion = std::exp (std::log (proportion) / skew); // NOLINT
    return sanitise (d, d.minValue + (d.maxValue - d.minValue) * proportion);
}

std::optional<std::size_t> indexOf (std::span<const ParameterDescriptor> table, std::string_view id) noexcept
{
    for (std::size_t i = 0; i < table.size(); ++i)
        if (table[i].id == id) return i;
    return std::nullopt;
}

std::vector<std::string> validateTable (std::span<const ParameterDescriptor> table)
{
    std::vector<std::string> errors;
    std::unordered_set<std::string_view> seen;
    for (std::size_t i = 0; i < table.size(); ++i)
    {
        const auto& d = table[i];
        const std::string where = d.id.empty() ? "entry " + std::to_string (i) : std::string (d.id);
        if (d.id.empty()) errors.push_back (where + ": empty id");
        else if (! seen.insert (d.id).second) errors.push_back (where + ": duplicate id");
        if (d.name.empty()) errors.push_back (where + ": empty name");
        if (d.versionHint < 1) errors.push_back (where + ": versionHint must be 1 or more");
        if (! std::isfinite (d.minValue) || ! std::isfinite (d.maxValue) || ! std::isfinite (d.defaultValue))
        {
            errors.push_back (where + ": non-finite range or default");
            continue;
        }
        switch (d.kind)
        {
            case ParamKind::continuous:
                if (! (d.minValue < d.maxValue)) errors.push_back (where + ": minValue must be below maxValue");
                if (d.interval < 0.0f) errors.push_back (where + ": negative interval");
                if (d.isSkewed() && ! (d.skewCentre > d.minValue && d.skewCentre < d.maxValue))
                    errors.push_back (where + ": skewCentre must be inside the range");
                break;
            case ParamKind::toggle:
                if (d.minValue != 0.0f || d.maxValue != 1.0f) errors.push_back (where + ": a toggle has the range 0..1"); // NOLINT
                break;
            case ParamKind::choice:
                if (d.choices.empty()) errors.push_back (where + ": a choice needs choices");
                else if (d.minValue != 0.0f || d.maxValue != static_cast<float> (d.choices.size() - 1)) // NOLINT
                    errors.push_back (where + ": a choice has the range 0..(number of choices - 1)");
                break;
        }
        if (d.defaultValue < d.minValue || d.defaultValue > d.maxValue) errors.push_back (where + ": default outside the range");
    }
    return errors;
}
} // namespace cheebow::audio
