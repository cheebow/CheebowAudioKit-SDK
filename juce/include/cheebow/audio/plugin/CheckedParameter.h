// SPDX-License-Identifier: AGPL-3.0-or-later
// ホストのパラメーターのうち、値ではない文字列で今の値を動かさないもの (6F-6)。
//
// juce::AudioParameterFloat と ...Int は、どんな文字列も数値にする: "loud" は 0、"12abc" は 12 になり、パラメーターが
// そこへ動いて、ホストがオートメーションとして記録する (既存 4 製品の LEGACY-004 など)。プラグインの形式には
// 「それは値ではない」と答える手段がないので、ここでは今の正規化値をそのまま返す。ホストがその答えを適用しても何も変わらない。
//
// 共通なのは「値でない文字列なら今の値」の部分だけ。文字列 → 実値の規則 (数値の解析、単位、float と double の精度、
// 丸め・切り捨て・snapToLegalValue、範囲外の扱い、動的な表示) は製品が ValueFromText で渡す。
// ID・名前・範囲・既定値・versionHint・属性は、渡した引数のまま JUCE の基底クラスが持つ (このクラスは何も変えない)。
// 値の通知とジェスチャーも基底クラスのまま (getValueForText は値を変えず、通知もしない)。
//
// スレッド: getValueForText は、ホストやエディターが呼ぶ (オーディオスレッドではない)。ValueFromText はパラメーターより
// 長く生きるものだけを参照すること。今の値は基底クラスの atomic から読む。
//
// 由来: POLYBRISK src/state/Parameters.cpp・FXtend src/Parameters.cpp・SONOVEIL Source/Plugin/CheckedParameter.h・
// FMLUME Source/Plugin/PluginProcessor.cpp の Checked* / Strict*Parameter (docs/REUSE_LOG.md)。
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <cmath>
#include <functional>
#include <optional>
#include <type_traits>
#include <utility>

namespace cheebow::audio::plugin
{
// 文字列 → パラメーターの実値 (正規化していない値)。値でなければ nullopt。
// 第 1 引数は、問い合わせを受けたパラメーター自身 (単位・範囲を読むため)。
using ValueFromText = std::function<std::optional<float> (const juce::RangedAudioParameter&, const juce::String&)>;

template <typename JuceParameter>
class TextCheckedParameter final : public JuceParameter
{
    static_assert (std::is_base_of_v<juce::RangedAudioParameter, JuceParameter>);

public:
    // 残りの引数は、JuceParameter の構築子にそのまま渡す。
    template <typename... Args>
    explicit TextCheckedParameter (ValueFromText valueFromText, Args&&... args)
        : JuceParameter (std::forward<Args> (args)...), parse (std::move (valueFromText))
    {
        jassert (parse != nullptr);
    }

    // 文字列が表す実値 (製品の規則のまま)。値でない、または有限でなければ nullopt。
    std::optional<float> valueForText (const juce::String& text) const
    {
        auto value = parse != nullptr ? parse (*this, text) : std::nullopt;
        if (value.has_value() && ! std::isfinite (*value)) return std::nullopt;
        return value;
    }

    // 値でない文字列には、今の正規化値をそのまま返す (getValue() と同じビット)。
    float getValueForText (const juce::String& text) const override
    {
        if (const auto value = valueForText (text)) return this->convertTo0to1 (*value);
        return static_cast<const juce::AudioProcessorParameter&> (*this).getValue();
    }

private:
    const ValueFromText parse;
};

using CheckedFloatParameter = TextCheckedParameter<juce::AudioParameterFloat>;
using CheckedIntParameter = TextCheckedParameter<juce::AudioParameterInt>;
} // namespace cheebow::audio::plugin
