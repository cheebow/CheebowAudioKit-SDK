// SPDX-License-Identifier: AGPL-3.0-or-later
// 利用者が入力した値の解釈 (JUCE 非依存)。数値の欄、ホストの値入力の両方で使う。
// 文字列の全体が「数値 + そのパラメーターで意味のある単位」であることを要求する。
// 受け付けない入力は nullopt を返すので、呼び出し側は今の値を保てる (0 や下限へ動かさない)。
//
//   単位 "Hz" : "440"、"440 Hz"、"2.4 kHz"、"2.4k"
//   単位 "s"  : "1.5"、"1.5 s"、"300 ms"。単位なしで上限を超える数は ms とみなす ("500" -> 0.5 s)
//   単位 "ms" : "300"、"300 ms"、"1.5 s"
//   単位 "dB" : "-6"、"-6 dB"。silentAtMinimum のときだけ "-inf" / "-inf dB" が下限
//   そのほか  : 数値だけ、または数値 + その単位 ("50 %"、"12 ct")
// 単位は大文字小文字を区別しない。範囲の外の数値は範囲に収める。"inf"、"+inf"、"nan"、"12abc34"、"loud"、
// 別の単位 ("5 Hz" を dB の欄へ) は受け付けない。
#pragma once

#include "cheebow/audio/ParameterDescriptor.h"

#include <optional>
#include <string_view>

namespace cheebow::audio
{
std::optional<float> parseValueText (std::string_view text, std::string_view unit, float minValue, float maxValue, bool silentAtMinimum);

inline std::optional<float> parseValueText (const ParameterDescriptor& d, std::string_view text)
{
    return parseValueText (text, d.unit, d.minValue, d.maxValue, d.silentAtMinimum);
}
} // namespace cheebow::audio
