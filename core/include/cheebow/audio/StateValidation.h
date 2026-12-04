// SPDX-License-Identifier: AGPL-3.0-or-later
// 保存した状態の検証 (JUCE 非依存)。プラグイン側がホストの塊やプリセットのファイルを (ID, 実値) の列に読み、
// ここで受け入れるかどうかを決めて、登録順の値の一式を作る。適用は「全部か、なし」: 検証に落ちたら、
// 呼び出し側は今の状態に手を付けない。
//
// 方針:
//  - stateVersion が 1 未満、または currentStateVersion より新しい -> 拒否 (理由つき)
//  - 重複した ID、有限でない値、多すぎる項目                    -> 拒否
//  - 知らない ID                                                -> 無視して警告
//  - 欠けている ID                                              -> 既定値にして警告
//  - 範囲外の値                                                 -> 範囲に収めて警告
// 古い版からの移行は製品が所有する: 検証の前に、製品が項目を今の版の形へ書き換える。
//
// 由来: SONOVEIL Source/Core/StateValidation.{h,cpp} (docs/REUSE_LOG.md)。
#pragma once

#include "cheebow/audio/ParameterDescriptor.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace cheebow::audio::state
{
inline constexpr std::size_t maxEntries = 65536;

struct Entry
{
    std::string id;
    double value = 0.0; // 実値 (正規化していない)。範囲を変えた後の版でも意味が読める
};

struct Result
{
    bool ok = false;
    std::string error;                 // ok でないときの理由
    std::vector<float> values;         // 登録順、sanitise 済み (ok のとき)
    std::vector<std::string> warnings; // 致命的でない指摘
};

Result validate (std::span<const ParameterDescriptor> table, int stateVersion, int currentStateVersion,
                 std::span<const Entry> entries, std::string_view productName = "this plug-in");
} // namespace cheebow::audio::state
