// SPDX-License-Identifier: AGPL-3.0-or-later
// 厳密な数値の解析 (JUCE 非依存。K-8)。既存 4 製品が、数値の入力欄・ホストの値の文字列・保存した数値に使う規則。
//
// Kit の NumberText (parseNumber) と ValueText (parseValueText) とは別の規則で、どちらも変えない:
//
//   入力                         | strict (この文書)                | NumberText::parseNumber
//   -----------------------------+----------------------------------+--------------------------------
//   前後の空白 (" 1"、"5\n")    | 拒否 (parseValueText だけは許す) | 受け付ける
//   アンダーフロー (1e-400 など) | 拒否 (非正規化数になる値も)      | 0 や非正規化数
//   "inf"・"nan"・16 進・1e999   | 拒否                             | inf / nan は非有限として返す。ほかは拒否
//   指数が 5 桁以上 ("0e99999")  | 拒否 (Policy で変えられる)       | 受け付ける
//
// 規則 (どの関数も、文字列の全体が 1 つの数値であることを要求する。"loud" は 0 ではなく、"12abc34" は 12 でも 1234 でもない):
//   数値の形: [+-] 数字列 [. 数字列] [e|E [+-] 数字列]。仮数に数字が 1 つ以上 (".5"・"5." も可)。
//            'e' の後に数字がなければ、'e' は数値の一部ではない (parseValueText では単位の側になる)。
//   指数: 先頭の 0 を除いて 5 桁以上は、形として認めない (LongExponent::refuse。既定)。
//   値: "C" ロケールのストリームで読む (setlocale の影響を受けない)。ストリームが範囲の誤りとして報告した値
//       (double に入らない大きさ、正規化数より小さい大きさ) と有限でない値は、値なし。丸めた値や折り返した値にしない。
//
// 由来: FMLUME Source/Core/NumberText.cpp、POLYBRISK src/state/NumberText.cpp、FXtend src/NumberText.cpp (3 製品で同じ規則)、
// SONOVEIL Source/Core/ValueText.cpp の数値の部分 (指数の長さを制限しない。LongExponent::readAsWritten) (docs/REUSE_LOG.md)。
// アンダーフローの拒否はストリーム (libc++ の num_get と strtod の ERANGE) の動作による。標準ライブラリーを変えたら、
// tests/core/StrictNumberTextTests.cpp の表で確かめ直す。
//
// 値なしを受け取った呼び出し側は、今の値を保つ (0 や下限へ動かさない)。オーディオスレッドでは使わない (確保する)。
#pragma once

#include <cstddef>
#include <optional>
#include <string_view>

namespace cheebow::audio::strict
{
// 指数の桁数が多い数値 (先頭の 0 を除いて 5 桁以上。double の指数は 3 桁) の扱い。
enum class LongExponent
{
    refuse,       // 形として認めない ("0e99999"、"1e-00099999" は値なし)。FMLUME・POLYBRISK・FXtend の規則
    readAsWritten // 形として認め、値はストリームに任せる ("0e99999" は 0、"1e99999" は範囲外で値なし)。SONOVEIL の規則
};

struct Policy
{
    LongExponent longExponent = LongExponent::refuse;
};

// text の先頭にある十進数の長さ (数値で始まらなければ 0)。符号の前の空白は数えない。
std::size_t decimalPrefixLength (std::string_view text, Policy policy = {}) noexcept;

// 全体が 1 つの十進数の形か (値の大きさは見ない)。
bool isDecimal (std::string_view text, Policy policy = {}) noexcept;

// 全体が 1 つの十進数で、double の範囲 (正規化数) にあれば、その値。空白は許さない。
std::optional<double> parseDecimal (std::string_view text, Policy policy = {});

// parseDecimal のうち、大きさが float の最大値以下のもの (float へ丸めた値)。
std::optional<float> parseDecimalFloat (std::string_view text, Policy policy = {});

// int に収まる整数 ("3"、"-1"、"+2"、"007")。符号の後の数字は 10 桁まで (先頭の 0 も数える)。"3.0"・"1e2"・空白は値なし。
std::optional<int> parseInteger (std::string_view text) noexcept;

// 入力欄の値: 数値と、その後ろに付けてもよい単位 ("-6"、"-6 dB"、"-6db"、" 120 ms ")。前後と単位の前の空白
// (' '、'\t'、'\n'、'\r') は許す。単位は前後の空白を除いて、ASCII の大文字小文字を区別せずに比べる。単位が空なら、数値だけを受け付ける。
// 範囲に収めない (呼び出し側が収める)。数値の部分は parseDecimal と同じ規則。
std::optional<double> parseValueText (std::string_view text, std::string_view unit, Policy policy = {});

// parseValueText で、数値の部分を parseDecimalFloat で読むもの (float の最大値を超える大きさは値なし)。
std::optional<float> parseValueTextFloat (std::string_view text, std::string_view unit, Policy policy = {});
} // namespace cheebow::audio::strict
