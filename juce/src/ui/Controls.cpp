// SPDX-License-Identifier: AGPL-3.0-or-later
// 由来: SegmentedControl は FMLUME・SONOVEIL・POLYBRISK の SIMPLE / ADVANCED (2 つの TextButton、ラジオグループ、
// setConnectedEdges) と FXtend のページの切替。PerformanceWheel は SONOVEIL Source/UI/Common/Widgets.cpp (元は FMLUME /
// POLYBRISK)。StatusLine は FMLUME・SONOVEIL の状態の行 (ctx.say) と FXtend の messageLabel (docs/REUSE_LOG.md)。
// 段階 6E-3: PerformanceWheel の色を製品が決められる (setAccentColour。POLYBRISK のモジュレーションは cyan)。
#include "cheebow/audio/ui/Controls.h"

namespace cheebow::audio::ui
{
// --------------------------------------------------------------------------------- SegmentedControl
SegmentedControl::SegmentedControl (const juce::StringArray& labels)
{
    setLabels (labels);
}

void SegmentedControl::setLabels (const juce::StringArray& labels)
{
    for (auto& b : buttons) removeChildComponent (b.get());
    buttons.clear();
    for (int i = 0; i < labels.size(); ++i)
    {
        auto b = std::make_unique<juce::TextButton> (labels[i]);
        b->setWantsKeyboardFocus (false);
        b->setClickingTogglesState (false);
        b->setTitle (labels[i]);
        b->onClick = [this, i] {
            setSelectedIndex (i, juce::sendNotification);
            if (onPress) onPress (i);
        };
        addAndMakeVisible (*b);
        buttons.push_back (std::move (b));
    }
    applyEdges();
    selected = -1;
    if (! buttons.empty()) setSelectedIndex (0);
    resized();
}

void SegmentedControl::setRoundedInnerCorners (bool rounded)
{
    roundedInnerCorners = rounded;
    applyEdges();
}

void SegmentedControl::applyEdges()
{
    const int count = size();
    for (int i = 0; i < count; ++i)
    {
        int edges = 0;
        if (i > 0) edges |= juce::Button::ConnectedOnLeft;
        if (i < count - 1) edges |= juce::Button::ConnectedOnRight;
        auto& b = *buttons[static_cast<std::size_t> (i)];
        b.setConnectedEdges (edges);
        setRoundedCorners (b, roundedInnerCorners);
    }
}

void SegmentedControl::setSelectedIndex (int index, juce::NotificationType notification)
{
    if (index < 0 || index >= size()) return;
    const bool changed = index != selected;
    selected = index;
    for (int i = 0; i < size(); ++i) buttons[static_cast<std::size_t> (i)]->setToggleState (i == index, juce::dontSendNotification);
    if (changed && notification != juce::dontSendNotification && onChange) onChange (index);
}

void SegmentedControl::resized()
{
    if (buttons.empty()) return;
    auto r = getLocalBounds();
    if (! widthProportions.empty())
    {
        const auto share = [this] (int i) {
            return i < static_cast<int> (widthProportions.size()) ? juce::jmax (0.0f, widthProportions[static_cast<std::size_t> (i)]) : 0.0f;
        };
        float total = 0.0f;
        for (int i = 0; i < size(); ++i) total += share (i);
        const auto full = static_cast<float> (r.getWidth());
        for (int i = 0; i < size(); ++i)
        {
            const bool last = i == size() - 1;
            const int w = last || total <= 0.0f ? (last ? r.getWidth() : r.getWidth() / (size() - i)) : juce::jmin (r.getWidth(), juce::roundToInt (full * share (i) / total));
            buttons[static_cast<std::size_t> (i)]->setBounds (r.removeFromLeft (w));
        }
        return;
    }
    if (widthPadding > 0)
    {
        const auto& theme = themeOf (*this);
        for (auto& b : buttons)
        {
            const int w = juce::GlyphArrangement::getStringWidthInt (theme.font (13.0f, true), b->getButtonText()) + widthPadding;
            b->setBounds (r.removeFromLeft (juce::jmin (w, r.getWidth())));
        }
        return;
    }
    const int count = size();
    for (int i = 0; i < count; ++i)
    {
        const int w = r.getWidth() / (count - i);
        buttons[static_cast<std::size_t> (i)]->setBounds (r.removeFromLeft (w));
    }
}

// --------------------------------------------------------------------------------- PerformanceWheel
PerformanceWheel::PerformanceWheel (Kind k, const juce::String& labelText) : kind (k), label (labelText)
{
    setWantsKeyboardFocus (false);
    setTitle (labelText);
}

juce::Rectangle<float> PerformanceWheel::track() const
{
    return getLocalBounds().toFloat().withTrimmedBottom (static_cast<float> (labelHeight)).reduced (5.0f, 4.0f);
}

void PerformanceWheel::setValue (float v, bool notify)
{
    v = juce::jlimit (kind == Kind::pitchBend ? -1.0f : 0.0f, 1.0f, v);
    if (juce::approximatelyEqual (v, value)) return;
    value = v;
    repaint();
    if (notify && onChange) onChange (value);
}

void PerformanceWheel::setAccentColour (juce::Colour colour)
{
    accentColour = colour;
    repaint();
}

void PerformanceWheel::setDisplayValue (float v)
{
    if (! dragging) setValue (v, false);
}

void PerformanceWheel::paint (juce::Graphics& g)
{
    const auto& tok = themeOf (*this);
    const auto area = track();
    const bool bend = kind == Kind::pitchBend;
    const auto colour = accentColour.value_or (bend ? tok.accent : tok.accentPartner);

    g.setColour (tok.background.darker (0.4f));
    g.fillRoundedRectangle (area, 5.0f);
    g.setColour (tok.outline);
    g.drawRoundedRectangle (area.reduced (0.5f), 5.0f, 1.0f);

    const float thumbHeight = 14.0f;
    const float travel = area.getHeight() - thumbHeight - 4.0f;
    const float position = bend ? 0.5f * (value + 1.0f) : value;
    const float thumbY = area.getBottom() - 2.0f - thumbHeight - position * travel;

    // 0 の位置からつまみまでを塗る
    const float zeroY = area.getBottom() - 2.0f - thumbHeight * 0.5f - (bend ? 0.5f : 0.0f) * travel;
    const float thumbCentre = thumbY + thumbHeight * 0.5f;
    g.setColour (colour.withAlpha (0.35f));
    g.fillRoundedRectangle ({ area.getX() + 3.0f, juce::jmin (zeroY, thumbCentre), area.getWidth() - 6.0f, std::abs (zeroY - thumbCentre) }, 2.0f);
    if (bend)
    {
        g.setColour (tok.textSecondary.withAlpha (0.5f));
        g.fillRect (juce::Rectangle<float> (area.getX() + 2.0f, zeroY - 0.5f, area.getWidth() - 4.0f, 1.0f));
    }

    // 3 本の溝のあるつまみ
    const juce::Rectangle<float> thumb (area.getX() + 2.0f, thumbY, area.getWidth() - 4.0f, thumbHeight);
    g.setColour (tok.panelRaised.brighter (isMouseButtonDown() ? 0.35f : 0.15f));
    g.fillRoundedRectangle (thumb, 3.0f);
    g.setColour (colour);
    g.fillRect (juce::Rectangle<float> (thumb.getX() + 3.0f, thumb.getCentreY() - 1.0f, thumb.getWidth() - 6.0f, 2.0f));
    g.setColour (tok.background.withAlpha (0.6f));
    g.fillRect (juce::Rectangle<float> (thumb.getX() + 3.0f, thumb.getY() + 3.0f, thumb.getWidth() - 6.0f, 1.0f));
    g.fillRect (juce::Rectangle<float> (thumb.getX() + 3.0f, thumb.getBottom() - 4.0f, thumb.getWidth() - 6.0f, 1.0f));

    g.setColour (tok.textSecondary);
    g.setFont (tok.font (9.5f, true));
    g.drawText (label, getLocalBounds().removeFromBottom (labelHeight), juce::Justification::centred);
}

void PerformanceWheel::mouseDown (const juce::MouseEvent&)
{
    dragging = true;
    valueAtDown = value;
    repaint();
}

void PerformanceWheel::mouseDrag (const juce::MouseEvent& e)
{
    // 相対ドラッグ: 溝の高さで全範囲
    const float travel = juce::jmax (1.0f, track().getHeight() - 18.0f);
    setValue (valueAtDown - static_cast<float> (e.getDistanceFromDragStartY()) / travel * (kind == Kind::pitchBend ? 2.0f : 1.0f), true);
}

void PerformanceWheel::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    if (kind == Kind::pitchBend) setValue (0.0f, true); // 中央へ戻る
    repaint();
}

void PerformanceWheel::mouseDoubleClick (const juce::MouseEvent&)
{
    setValue (0.0f, true);
}

// --------------------------------------------------------------------------------- StatusLine
StatusLine::StatusLine (juce::String idleText) : idle (std::move (idleText)), text (idle)
{
    setInterceptsMouseClicks (false, false);
}

void StatusLine::setIdleText (const juce::String& t)
{
    const bool showingIdle = ! expires && text == idle && tone == Tone::normal;
    idle = t;
    if (showingIdle) text = idle;
    repaint();
}

void StatusLine::show (const juce::String& t, Tone newTone, int durationMs)
{
    text = t;
    tone = newTone;
    expires = durationMs > 0;
    if (expires)
    {
        expiresAt = juce::Time::getMillisecondCounter() + static_cast<juce::uint32> (durationMs);
        startTimer (juce::jmin (250, durationMs));
    }
    else
    {
        stopTimer();
    }
    repaint();
}

void StatusLine::clear()
{
    stopTimer();
    expires = false;
    text = idle;
    tone = Tone::normal;
    repaint();
}

void StatusLine::expireIfDue (juce::uint32 nowMs)
{
    // 時刻の折り返しを考えて、差で比べる
    if (expires && static_cast<juce::int32> (nowMs - expiresAt) >= 0) clear();
}

void StatusLine::paint (juce::Graphics& g)
{
    const auto& theme = themeOf (*this);
    g.setColour (tone == Tone::error ? theme.bad : (tone == Tone::good ? theme.good : (tone == Tone::info ? theme.text : theme.textSecondary)));
    g.setFont (theme.font (fontSize));
    g.drawFittedText (text, textInsets.subtractedFrom (getLocalBounds()), juce::Justification::centredLeft, 1, minimumHorizontalScale);
}
} // namespace cheebow::audio::ui
