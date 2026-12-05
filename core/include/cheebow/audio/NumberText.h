// SPDX-License-Identifier: AGPL-3.0-or-later
// 数値と文字列の変換 (JUCE 非依存)。保存する状態と、利用者が入力した値の両方で使う。
//  - プロセスの数値ロケール (setlocale) に左右されない。小数点は常に '.'。
//  - 文字列の全体が数値であることを要求する ("12abc" や "1,5" は数値ではない)。
//  - formatNumber の結果を parseNumber に通すと、同じ double に戻る。
// オーディオスレッドでは使わない (確保する)。
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace cheebow::audio
{
// 受け付ける形: [空白] [+-] 数字列 [. 数字列] [e|E [+-] 数字列] [空白]。".5" と "5." も可。
// "inf" / "infinity" / "nan" (符号つき、大文字小文字を問わない) は有限でない値として返す
// (呼び出し側が拒否できるように)。それ以外は nullopt。範囲を超える指数 ("1e999") も nullopt。
std::optional<double> parseNumber (std::string_view text);

// 往復できる最短に近い十進表記 (必要なら指数表記)。有限でない値は "inf" / "-inf" / "nan"。
std::string formatNumber (double value);

// 先頭の数値と、残りの文字列 (単位など) に分ける。数値は parseNumber と同じ形 (inf / nan は含まない)。
// 先頭が数値でなければ nullopt。suffix は前後の空白を除いたもの。
struct NumberWithSuffix
{
    double value = 0.0;
    std::string_view suffix;
};
std::optional<NumberWithSuffix> splitNumberAndSuffix (std::string_view text);
} // namespace cheebow::audio
