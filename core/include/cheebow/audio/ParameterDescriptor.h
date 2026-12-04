// SPDX-License-Identifier: AGPL-3.0-or-later
// パラメーターの記述 (JUCE 非依存)。ホストとプリセットに見えるパラメーターを 1 か所に書き、APVTS のレイアウト、
// 状態の保存・検証、テストをそこから作る。表の中身 (どんなパラメーターを持つか) は製品が所有する。
//
// 規則:
//  - `id` は公開したら変えない。再利用もしない。
//  - 登録順、範囲、スキュー、選択肢の順、versionHint はホストとの互換性の一部。選択肢は末尾にだけ足す。
//  - 文字列は string_view で持つ。指す先 (文字列リテラルなど) は、記述子を使う間ずっと生きていること。
//
// 由来: SONOVEIL Source/Core/ParameterDescriptor.h、ParameterRegistry.cpp の値の変換 (docs/REUSE_LOG.md)。
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace cheebow::audio
{
enum class ParamKind : std::uint8_t
{
    continuous, // [minValue, maxValue] の実数
    toggle,     // 0 か 1
    choice      // `choices` の添字 (整数)。minValue = 0、maxValue = 選択肢の数 - 1
};

struct ParameterDescriptor
{
    std::string_view id;       // 変えない ID。例 "filter.cutoff"
    std::string_view name;     // ホストに見せる名前
    std::string_view group;    // 表示・文書用のまとまり。例 "Filter"
    ParamKind kind = ParamKind::continuous;
    float minValue = 0.0f;
    float maxValue = 1.0f;
    float defaultValue = 0.0f;
    // 正規化した値 0.5 のときの実値。NaN なら線形。
    float skewCentre = std::numeric_limits<float>::quiet_NaN();
    float interval = 0.0f;     // 0 = 連続
    std::string_view unit;     // "dB"、"Hz"、"%"、"s"、"ms"、"" など
    bool automatable = true;
    int versionHint = 1;       // juce::ParameterID の version hint (AU / VST3 での並び)
    std::span<const std::string_view> choices {};
    // 下限が「無音」を意味する dB のパラメーターだけ true にする (下限で DSP が本当に出力を 0 にする場合)。
    // true なら下限を "-inf dB" と表示し、"-inf" の入力を下限として受け付ける。false なら下限もただの数値。
    bool silentAtMinimum = false;

    bool isSkewed() const noexcept { return ! std::isnan (skewCentre); }
};

// ---- 表を書くための関数 (省いた項目は既定値。automatable と versionHint は、返ってきた値に代入して変える) ----
inline constexpr float linearSkew = std::numeric_limits<float>::quiet_NaN();

constexpr ParameterDescriptor continuousParam (std::string_view id, std::string_view name, std::string_view group,
                                               float minValue, float maxValue, float defaultValue, std::string_view unit = {},
                                               float interval = 0.0f, float skewCentre = linearSkew)
{
    ParameterDescriptor d;
    d.id = id;
    d.name = name;
    d.group = group;
    d.kind = ParamKind::continuous;
    d.minValue = minValue;
    d.maxValue = maxValue;
    d.defaultValue = defaultValue;
    d.unit = unit;
    d.interval = interval;
    d.skewCentre = skewCentre;
    return d;
}

constexpr ParameterDescriptor toggleParam (std::string_view id, std::string_view name, std::string_view group, bool defaultOn)
{
    ParameterDescriptor d;
    d.id = id;
    d.name = name;
    d.group = group;
    d.kind = ParamKind::toggle;
    d.defaultValue = defaultOn ? 1.0f : 0.0f;
    d.interval = 1.0f;
    return d;
}

constexpr ParameterDescriptor choiceParam (std::string_view id, std::string_view name, std::string_view group,
                                           std::span<const std::string_view> choices, int defaultIndex = 0)
{
    ParameterDescriptor d;
    d.id = id;
    d.name = name;
    d.group = group;
    d.kind = ParamKind::choice;
    d.maxValue = choices.empty() ? 0.0f : static_cast<float> (choices.size() - 1);
    d.defaultValue = static_cast<float> (defaultIndex);
    d.interval = 1.0f;
    d.choices = choices;
    return d;
}

// 正規化 0..1 <-> 実値。juce::NormalisableRange (start, end, interval, 中央値からのスキュー) と同じ結果になる。
float skewExponent (const ParameterDescriptor& d) noexcept;
float toNormalised (const ParameterDescriptor& d, float value) noexcept;
float fromNormalised (const ParameterDescriptor& d, float normalised) noexcept;
// 範囲に収め、interval や整数の刻みに合わせる。有限でない値は既定値になる。
float sanitise (const ParameterDescriptor& d, float value) noexcept;

// 表の中での位置 (登録順)。なければ nullopt。線形探索なので、オーディオスレッドでは使わない。
std::optional<std::size_t> indexOf (std::span<const ParameterDescriptor> table, std::string_view id) noexcept;

// 表の誤りを列挙する (空なら正しい): 空または重複した ID、範囲の逆転、範囲外の既定値、選択肢と範囲の不一致、
// versionHint < 1。製品のテストと、デバッグビルドの起動時に呼ぶ。
std::vector<std::string> validateTable (std::span<const ParameterDescriptor> table);
} // namespace cheebow::audio
