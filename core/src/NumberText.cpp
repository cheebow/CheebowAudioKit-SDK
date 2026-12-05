// SPDX-License-Identifier: AGPL-3.0-or-later
#include "cheebow/audio/NumberText.h"

#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

namespace cheebow::audio
{
namespace
{
bool isSpace (char c) noexcept { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
bool isDigit (char c) noexcept { return c >= '0' && c <= '9'; }
char lower (char c) noexcept { return c >= 'A' && c <= 'Z' ? static_cast<char> (c - 'A' + 'a') : c; }

std::string_view trim (std::string_view s) noexcept
{
    while (! s.empty() && isSpace (s.front())) s.remove_prefix (1);
    while (! s.empty() && isSpace (s.back())) s.remove_suffix (1);
    return s;
}

bool equalsIgnoreCase (std::string_view a, std::string_view b) noexcept
{
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (lower (a[i]) != b[i]) return false;
    return true;
}

// s の先頭にある数値の長さ (なければ 0)。指数は、数字が続くときだけ数値の一部とする ("3 e" の e は単位)。
std::size_t numberLength (std::string_view s) noexcept
{
    std::size_t i = 0;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) ++i;
    std::size_t digits = 0;
    while (i < s.size() && isDigit (s[i])) { ++i; ++digits; }
    if (i < s.size() && s[i] == '.')
    {
        ++i;
        while (i < s.size() && isDigit (s[i])) { ++i; ++digits; }
    }
    if (digits == 0) return 0;
    if (i < s.size() && (s[i] == 'e' || s[i] == 'E'))
    {
        std::size_t j = i + 1;
        if (j < s.size() && (s[j] == '+' || s[j] == '-')) ++j;
        std::size_t exponentDigits = 0;
        while (j < s.size() && isDigit (s[j])) { ++j; ++exponentDigits; }
        if (exponentDigits > 0) i = j;
    }
    return i;
}

// 形を確かめた数値を double にする。クラシックロケールのストリームを使うので、setlocale の影響を受けない。
std::optional<double> convert (std::string_view number)
{
    std::istringstream stream { std::string (number) };
    stream.imbue (std::locale::classic());
    double value = 0.0;
    stream >> value;
    // 失敗の印は、範囲を超えたとき (大きすぎる、または正規化数より小さい) に付く。形は確かめてあるので、ほかの理由はない。
    // 大きすぎる指数は数値として扱わない。小さすぎる側は、得られた値 (非正規化数か 0) をそのまま使う。
    if (! std::isfinite (value) || (stream.fail() && ! (std::abs (value) < 1.0))) return std::nullopt;
    return value;
}
} // namespace

std::optional<double> parseNumber (std::string_view text)
{
    const auto s = trim (text);
    if (s.empty()) return std::nullopt;

    auto body = s;
    bool negative = false;
    if (body.front() == '+' || body.front() == '-')
    {
        negative = body.front() == '-';
        body.remove_prefix (1);
    }
    if (equalsIgnoreCase (body, "inf") || equalsIgnoreCase (body, "infinity"))
        return negative ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity();
    if (equalsIgnoreCase (body, "nan")) return std::numeric_limits<double>::quiet_NaN();

    if (numberLength (s) != s.size()) return std::nullopt; // 全体が数値であること
    return convert (s);
}

std::optional<NumberWithSuffix> splitNumberAndSuffix (std::string_view text)
{
    const auto s = trim (text);
    const auto length = numberLength (s);
    if (length == 0) return std::nullopt;
    const auto value = convert (s.substr (0, length));
    if (! value.has_value()) return std::nullopt;
    return NumberWithSuffix { *value, trim (s.substr (length)) };
}

std::string formatNumber (double value)
{
    if (std::isnan (value)) return "nan";
    if (std::isinf (value)) return value < 0.0 ? "-inf" : "inf";
    std::string text;
    for (int precision : { 15, 16, 17 }) // 17 桁あれば必ず往復できる。短く済むならそれを使う
    {
        std::ostringstream stream;
        stream.imbue (std::locale::classic());
        stream << std::setprecision (precision) << value;
        text = stream.str();
        const auto back = parseNumber (text);
        if (back.has_value() && *back == value) break; // NOLINT: ビット単位の往復を確かめている
    }
    return text;
}
} // namespace cheebow::audio
