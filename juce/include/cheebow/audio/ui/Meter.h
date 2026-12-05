// SPDX-License-Identifier: AGPL-3.0-or-later
// 出力のピークメーター: 目盛りと色の帯 (MeterScale)、落ち方 (MeterBallistics)、描き方 (drawMeterBars)、部品 (PeakMeter)。
// 4 製品とも同じ形 (オーディオスレッドが atomic にピークを置き、エディターの 30 Hz 前後のタイマーが読む) で、
// 違うのは目盛り・帯の境目・落ち方の数だけなので、それを MeterScale の値にした。
//   FMLUME・SONOVEIL: -48..0 dB、-9 / -1 dB、LIMIT 0.95、落ち方 0.86
//   POLYBRISK:        -48..0 dB、-9 / -2 dB、LIMIT 0.8、 落ち方 0.83
//   FXtend:           -60..0 dB、-9 / -1 dB、LIMIT なし、落ち方 0.86 (クリップの印は製品)
// 色はテーマの meterLow / meterMid / meterHigh。オーディオスレッドからは呼ばない (メッセージスレッドだけ)。
#pragma once

#include "cheebow/audio/ui/Theme.h"

namespace cheebow::audio::ui
{
struct MeterScale
{
    float minDb = -48.0f;      // 左端 (下端)
    float midDb = -9.0f;       // これを超えると meterMid
    float highDb = -1.0f;      // これを超えると meterHigh
    float limitLevel = 0.95f;  // ピーク (リニア) がこれ以上で "LIMIT" の印。0 以下なら出さない
    float decay = 0.86f;       // 1 回の更新ごとに、表示の値に掛ける数 (0..1)

    // ピーク (リニア) を、目盛りの上の位置 0..1 に。
    float positionOf (float peak) const;
    // ピーク (リニア) の帯の色。
    juce::Colour colourOf (float peak, const Theme& theme) const;
};

// 表示の値: 新しいピークが大きければそれ、小さければ前の値に decay を掛けたもの。
inline float nextMeterLevel (float shown, float newPeak, float decay) noexcept
{
    const float fallen = shown * decay;
    return newPeak > fallen ? newPeak : fallen;
}

// area に、チャンネルごとの細い棒を描く (横なら上から、縦なら左から)。thickness と gap は px。
void drawMeterBars (juce::Graphics& g, juce::Rectangle<float> area, const float* peaks, int channels, const MeterScale& scale, const Theme& theme,
                    bool vertical, float thickness, float gap, float alpha = 1.0f);

// ステレオのピークメーター。エディターのタイマーから push で新しいピークを渡す (落ち方は MeterScale)。
class PeakMeter final : public juce::Component
{
public:
    explicit PeakMeter (MeterScale scale = {}, bool vertical = false);
    void setScale (MeterScale newScale);
    const MeterScale& scale() const noexcept { return meterScale; }
    // 前回からのピーク (リニア)。表示の値を更新して描き直す。
    void push (float peakL, float peakR);
    void reset();
    float shownLevel (int channel) const noexcept { return shown[channel == 0 ? 0 : 1]; }
    bool limitShown() const noexcept;
    void paint (juce::Graphics&) override;

private:
    MeterScale meterScale;
    bool vertical;
    float shown[2] {};
};
} // namespace cheebow::audio::ui
