// SPDX-License-Identifier: AGPL-3.0-or-later
// 由来: SONOVEIL Source/UI/Common/Header.cpp のメーター (元は FMLUME)、POLYBRISK src/ui/Views.cpp の OutputMeter、
// FXtend src/ui/MeterView.h の落ち方 (docs/REUSE_LOG.md)。段階 6D で、目盛りと境目を値にして 1 つにした。
#include "cheebow/audio/ui/Meter.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace cheebow::audio::ui
{
float MeterScale::positionOf (float peak) const
{
    const float db = juce::Decibels::gainToDecibels (peak, minDb - 12.0f);
    return juce::jlimit (0.0f, 1.0f, (db - minDb) / -minDb);
}

juce::Colour MeterScale::colourOf (float peak, const Theme& theme) const
{
    const float db = juce::Decibels::gainToDecibels (peak, minDb - 12.0f);
    return db > highDb ? theme.meterHigh : (db > midDb ? theme.meterMid : theme.meterLow);
}

void drawMeterBars (juce::Graphics& g, juce::Rectangle<float> area, const float* peaks, int channels, const MeterScale& scale, const Theme& theme,
                    bool vertical, float thickness, float gap, float alpha)
{
    for (int ch = 0; ch < channels; ++ch)
    {
        const float offset = static_cast<float> (ch) * (thickness + gap);
        const auto bar = vertical ? juce::Rectangle<float> (area.getX() + offset, area.getY(), thickness, area.getHeight())
                                  : juce::Rectangle<float> (area.getX(), area.getY() + offset, area.getWidth(), thickness);
        g.setColour (theme.background.withMultipliedAlpha (alpha));
        g.fillRect (bar);
        const float fraction = scale.positionOf (peaks[ch]);
        g.setColour (scale.colourOf (peaks[ch], theme).withMultipliedAlpha (alpha));
        if (vertical) g.fillRect (bar.withTrimmedTop (bar.getHeight() * (1.0f - fraction)));
        else g.fillRect (bar.withWidth (bar.getWidth() * fraction));
    }
}

PeakMeter::PeakMeter (MeterScale scale, bool isVertical) : meterScale (scale), vertical (isVertical)
{
    setInterceptsMouseClicks (false, false);
}

void PeakMeter::setScale (MeterScale newScale)
{
    meterScale = newScale;
    repaint();
}

void PeakMeter::push (float peakL, float peakR)
{
    const float before[2] { shown[0], shown[1] };
    shown[0] = nextMeterLevel (shown[0], std::isfinite (peakL) ? std::abs (peakL) : 0.0f, meterScale.decay);
    shown[1] = nextMeterLevel (shown[1], std::isfinite (peakR) ? std::abs (peakR) : 0.0f, meterScale.decay);
    if (shown[0] < 1.0e-6f) shown[0] = 0.0f;
    if (shown[1] < 1.0e-6f) shown[1] = 0.0f;
    if (! juce::exactlyEqual (shown[0], before[0]) || ! juce::exactlyEqual (shown[1], before[1])) repaint();
}

void PeakMeter::reset()
{
    shown[0] = shown[1] = 0.0f;
    repaint();
}

bool PeakMeter::limitShown() const noexcept
{
    return meterScale.limitLevel > 0.0f && juce::jmax (shown[0], shown[1]) >= meterScale.limitLevel;
}

void PeakMeter::paint (juce::Graphics& g)
{
    const auto& theme = themeOf (*this);
    auto area = getLocalBounds().toFloat();
    const float alpha = isEnabled() ? 1.0f : theme.disabledAlpha;
    const float thickness = juce::jmax (2.0f, ((vertical ? area.getWidth() : area.getHeight()) - 1.0f) * 0.5f);
    drawMeterBars (g, area, shown, 2, meterScale, theme, vertical, thickness, 1.0f, alpha);
}
} // namespace cheebow::audio::ui
