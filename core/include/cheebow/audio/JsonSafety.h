// SPDX-License-Identifier: AGPL-3.0-or-later
// JSON の文字列を juce::JSON::parse へ渡す前の、危険な数値の字句検査 (QUALITY_LESSONS Q02)。
// 由来: FXtend src/NumberText.cpp と POLYBRISK src/state/NumberText.cpp の jsonHasUnsafeNumber
// (同じ方式。単引用符の扱いは FXtend c8f448e)。Kit で「- の後の 1 文字」の検査を足した (下)。
//
//   if (jsonHasUnsafeNumber (text)) → 読まずに拒否する (今の状態・プリセットを変えない)
//   else                             → juce::JSON::parse (text, …)
//
// 何を防ぐか (JUCE 9.0.6 juce_JSON.cpp の JSONParser と CharacterFunctions::readDoubleValue で確認):
// - 整数の部分は int64 へ 1 桁ずつ積む。先頭の 0 を除いて 19 桁以上あると、符号付きのあふれ (未定義動作)。
//   小数点や指数があっても、そこへ着くまでに積む。
// - 指数は int へ積む。先頭の 0 を除いて 5 桁以上を拒否する (double の指数は 3 桁。安全側の上限)。
// - '-' の次の文字 (空白は飛ばす) は、数字でなくても「最初の桁」として int64 に入る
//   (例: "-a" は 'a' - '0' = 49、"-." は -2、非 ASCII の文字は最大 0x10FFFF)。その後に数字が続くと、
//   18 桁以下でもあふれる。正しい JSON では、文字列の外の '-' の次は必ず数字なので、
//   数字以外が来たら拒否する。**FXtend・POLYBRISK の検査には、この経路がない** (Kit で見つけた)。
//
// 文字列: JUCE は "…" と '…' の両方を文字列として読み、開いた引用符と同じ種類で閉じる。'\' の次の
// 1 文字は文字列を閉じない。文字列の中の数字は数えない。UTF-8 の多バイト文字は ASCII のバイトを
// 含まず、JUCE の UTF-8 の読み取りも ASCII のバイトを取り込まないので、バイト単位で数えてよい。
// JUCE が文法の誤りで止まる入力の、止まった後ろの部分は、安全側に (拒否する方向に) 数える。
//
// 読み書きできる数値の範囲 (API の契約。Kit の状態の EXTRA とプリセットは、この範囲で書く):
//   - 整数 (juce::var の int / int64): 絶対値が 999999999999999999 (18 桁) 以下。19 桁の整数は、int64 に収まって
//     いても拒否する (5-1 で許容と決めた制限。D-045)。JUCE は整数をそのまま書くので、19 桁の整数を入れた JSON は
//     Kit では読み戻せない。19 桁が要る値 (ハッシュ、時刻の ns など) は文字列で書く。
//   - double: 有限の値はすべて読み戻せる。JUCE は指数の形 (例 "1.0e300") で書き、指数は 3 桁を超えないため。
//     精度は書くときの桁数 (Kit は 9 桁) に丸められ、double の最大値の近くでは丸めで無限大になり得る
//     (読み込みの状態の検証が非有限として拒否する)。nan と inf は JUCE が null と書く。
//   - 文字列の中の数字は数えないので、文字列の長さに制限はない (サイズの上限は呼び出し側)。
//   これは tests/juce/JsonSafetyTests.cpp の「The documented range」で確かめている。
// JUCE を更新したら、上の前提を JUCE のソースで確かめ直す (QUALITY_LESSONS Q13)。
// 非 RT。確保しない。
#pragma once

#include <string_view>

namespace cheebow::audio
{
/** JSON の文字列に、JUCE のパーサーがあふれる数値 (または、あふれる形の '-') が文字列の外にあれば true。 */
bool jsonHasUnsafeNumber (std::string_view jsonText) noexcept;
} // namespace cheebow::audio
