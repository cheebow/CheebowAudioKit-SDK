// SPDX-License-Identifier: AGPL-3.0-or-later
// 由来: FXtend src/NumberText.cpp の jsonHasUnsafeNumber (docs/REUSE_LOG.md)。'-' の検査を追加。
#include <cheebow/audio/JsonSafety.h>

#include <cstddef>

namespace cheebow::audio
{
namespace
{
constexpr bool isDigit (char c) noexcept { return c >= '0' && c <= '9'; }

// JUCE の CharacterFunctions::isWhitespace (char) と同じ: ' ' と \t \n \v \f \r。
// これ以外 (非 ASCII の空白を含む) は「数字でない」側に倒れるので、安全側になる。
constexpr bool isJsonWhitespace (char c) noexcept { return c == ' ' || (c >= 9 && c <= 13); }

constexpr std::size_t maxIntegerDigits = 18;  // int64 へ積んでもあふれない桁数
constexpr std::size_t maxExponentDigits = 4;  // int へ積む指数の、安全側の上限
} // namespace

bool jsonHasUnsafeNumber (std::string_view text) noexcept
{
    char quote = 0; // 文字列の中なら、それを開いた引用符。外なら 0

    for (std::size_t i = 0; i < text.size(); ++i)
    {
        const char c = text[i];

        if (quote != 0)
        {
            if (c == '\\')
                ++i; // エスケープされた文字は文字列を閉じない
            else if (c == quote)
                quote = 0;

            continue;
        }

        if (c == '"' || c == '\'')
        {
            quote = c;
            continue;
        }

        if (c == '-')
        {
            // JUCE は '-' の後の空白を飛ばし、次の 1 文字を最初の桁として積む
            std::size_t next = i + 1;

            while (next < text.size() && isJsonWhitespace (text[next]))
                ++next;

            if (next >= text.size() || ! isDigit (text[next]))
                return true;

            continue;
        }

        if (! isDigit (c))
            continue;

        // 数字の並び: 整数の部分、小数の部分、指数のどれか
        std::size_t end = i;

        while (end < text.size() && isDigit (text[end]))
            ++end;

        std::size_t significant = i;

        while (significant < end && text[significant] == '0')
            ++significant;

        const std::size_t digits = end - significant;

        // 並びの前の文字で、どの部分かを決める
        std::size_t before = i;

        if (before > 0 && (text[before - 1] == '+' || text[before - 1] == '-'))
            --before;

        const bool isExponent = before > 0 && (text[before - 1] == 'e' || text[before - 1] == 'E');
        const bool isFraction = i > 0 && text[i - 1] == '.';

        if (isExponent ? digits > maxExponentDigits : (! isFraction && digits > maxIntegerDigits))
            return true;

        i = end - 1;
    }

    return false;
}
} // namespace cheebow::audio
