// SPDX-License-Identifier: AGPL-3.0-or-later
// 由来: SONOVEIL Source/UI/Common/Theme.cpp (元は FMLUME Source/UI/Common/Theme.cpp) (docs/REUSE_LOG.md)。
// 変更: 色を固定の定数から Theme の値へ。テーマの差し替え。SONOVEIL 固有の変調リングとロゴは持ち込まない。
// 段階 6D: グラデーションの始点、書体、角の丸み、メーターの色をトークンに。派生できる LookAndFeel。無効なピルスイッチの表示。
// 段階 6E-2: アクセント以外の色のグラデーションの組 (Theme::gradientPairs。FMLUME の橙 → ピンク)。
#include "cheebow/audio/ui/Theme.h"

namespace cheebow::audio::ui
{
namespace
{
// シリーズの縦型ロッカースイッチ
void drawRocker (juce::Graphics& g, const Theme& t, juce::Rectangle<float> body, bool on, juce::Colour colour, bool enabled)
{
    const float alpha = enabled ? 1.0f : 0.4f;
    g.setColour (t.background.withAlpha (alpha));
    g.fillRoundedRectangle (body, 5.0f);
    g.setColour (t.outline.brighter (0.25f).withAlpha (alpha));
    g.drawRoundedRectangle (body.reduced (0.5f), 5.0f, 1.2f);
    auto inner = body.reduced (3.0f);
    const auto cap = on ? inner.removeFromTop (inner.getHeight() * 0.48f) : inner.removeFromBottom (inner.getHeight() * 0.48f);
    if (on)
    {
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.25f).withAlpha (alpha), cap.getX(), cap.getY(), colour.withAlpha (alpha), cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 3.5f);
        g.setColour (juce::Colours::white.withAlpha (0.9f * alpha));
        g.fillRoundedRectangle (cap.withSizeKeepingCentre (cap.getWidth() * 0.45f, 2.4f), 1.2f);
    }
    else
    {
        g.setColour (t.switchOff.withAlpha (alpha));
        g.fillRoundedRectangle (cap, 3.5f);
        g.setColour (t.textSecondary.withAlpha (alpha));
        const float d = juce::jmin (cap.getHeight() * 0.42f, 8.0f);
        g.drawEllipse (cap.withSizeKeepingCentre (d, d), 1.4f);
    }
}

juce::Font makeFont (const Theme& t, float size, bool bold)
{
    const float height = size * t.fontHeightScale;
    if (t.typefaceName.isEmpty()) return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
    const auto& style = bold ? t.typefaceBoldStyle : t.typefaceStyle;
    if (style.isNotEmpty()) return juce::Font (juce::FontOptions (t.typefaceName, style, height));
    return juce::Font (juce::FontOptions (t.typefaceName, height, bold ? juce::Font::bold : juce::Font::plain));
}

const Theme& defaultTheme()
{
    static const Theme theme;
    return theme;
}
} // namespace

juce::Font Theme::font (float size, bool bold) const
{
    return makeFont (*this, size, bold);
}

const Theme& themeOf (const juce::Component& component)
{
    if (const auto* lf = dynamic_cast<const LookAndFeel*> (&component.getLookAndFeel())) return lf->theme();
    return defaultTheme();
}

const Interaction& interactionOf (const juce::Component& component)
{
    static const Interaction standard;
    if (const auto* lf = dynamic_cast<const LookAndFeel*> (&component.getLookAndFeel())) return lf->interaction;
    return standard;
}

LookAndFeel::LookAndFeel (Theme theme) : tok (std::move (theme))
{
    applyColours();
}

void LookAndFeel::setTheme (Theme theme)
{
    tok = std::move (theme);
    applyColours();
    themeChanged();
}

void LookAndFeel::applyColours()
{
    setColour (juce::ResizableWindow::backgroundColourId, tok.background);
    setColour (juce::Label::textColourId, tok.text);
    setColour (juce::Label::backgroundWhenEditingColourId, tok.background);
    setColour (juce::Label::textWhenEditingColourId, tok.text);
    setColour (juce::Label::outlineWhenEditingColourId, tok.accent);
    setColour (juce::Slider::textBoxTextColourId, tok.text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, tok.accent.withAlpha (0.4f));
    setColour (juce::Slider::rotarySliderFillColourId, tok.accent);
    setColour (juce::Slider::trackColourId, tok.accent);
    setColour (juce::TextButton::buttonColourId, tok.panelRaised);
    setColour (juce::TextButton::buttonOnColourId, tok.accent);
    setColour (juce::TextButton::textColourOffId, tok.textSecondary);
    setColour (juce::TextButton::textColourOnId, tok.onAccent);
    setColour (juce::ComboBox::backgroundColourId, tok.panelRaised);
    setColour (juce::ComboBox::outlineColourId, tok.outline);
    setColour (juce::ComboBox::textColourId, tok.text);
    setColour (juce::ComboBox::arrowColourId, tok.textSecondary);
    setColour (juce::PopupMenu::backgroundColourId, tok.panel);
    setColour (juce::PopupMenu::textColourId, tok.text);
    setColour (juce::PopupMenu::headerTextColourId, tok.accent);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, tok.accent);
    setColour (juce::PopupMenu::highlightedTextColourId, tok.onAccent);
    setColour (juce::TextEditor::backgroundColourId, tok.background);
    setColour (juce::TextEditor::outlineColourId, tok.outline);
    setColour (juce::TextEditor::focusedOutlineColourId, tok.accent);
    setColour (juce::TextEditor::textColourId, tok.text);
    setColour (juce::TextEditor::highlightColourId, tok.accent.withAlpha (0.4f));
    setColour (juce::TextEditor::highlightedTextColourId, tok.text);
    setColour (juce::CaretComponent::caretColourId, tok.accent);
    setColour (juce::ListBox::backgroundColourId, tok.background);
    setColour (juce::ListBox::outlineColourId, tok.outline);
    setColour (juce::ScrollBar::thumbColourId, tok.outline);
    setColour (juce::ToggleButton::textColourId, tok.text);
    setColour (juce::ToggleButton::tickColourId, tok.accent);
    setColour (juce::ToggleButton::tickDisabledColourId, tok.textSecondary);
    setColour (juce::TabbedComponent::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TabbedComponent::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TabbedButtonBar::tabOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TabbedButtonBar::frontOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::AlertWindow::backgroundColourId, tok.panel);
    setColour (juce::AlertWindow::textColourId, tok.text);
    setColour (juce::AlertWindow::outlineColourId, tok.outline);
    setColour (juce::TooltipWindow::backgroundColourId, tok.panelRaised);
    setColour (juce::TooltipWindow::textColourId, tok.text);
    setColour (juce::TooltipWindow::outlineColourId, tok.outline);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float thickness = juce::jmax (2.5f, radius * 0.16f);
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float alpha = s.isEnabled() ? 1.0f : tok.disabledAlpha;
    const juce::Colour fill = s.findColour (juce::Slider::rotarySliderFillColourId);
    // テーマのアクセントなら、テーマのグラデーション。部品ごとに色を変えたものは、テーマの組 (gradientPairs) か、その色から明るい色へ
    const bool themed = fill == tok.accent;
    const juce::Colour fill1 = themed ? tok.accentGradientStart : fill;
    const juce::Colour fill2 = themed ? tok.accentPartner : tok.gradientEndFor (fill);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - thickness * 0.5f, radius - thickness * 0.5f, 0.0f, startAngle, endAngle, true);
    g.setColour (tok.outline.withAlpha (alpha));
    g.strokePath (track, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // 値の弧: bipolar は中央から、それ以外は始点から伸びる
    const bool bipolar = s.getProperties()["bipolar"];
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - thickness * 0.5f, radius - thickness * 0.5f, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
    g.setGradientFill (juce::ColourGradient (fill1.withAlpha (alpha), centre.x - radius, centre.y + radius, fill2.withAlpha (alpha), centre.x + radius, centre.y - radius, false));
    g.strokePath (value, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float inner = radius - thickness * 1.6f;
    g.setColour ((s.isMouseOverOrDragging() && s.isEnabled() ? tok.panelRaised.brighter (tok.hoverBrighten) : tok.panelRaised).withAlpha (alpha));
    g.fillEllipse (centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f);
    juce::Path pointer;
    pointer.addRoundedRectangle (-thickness * 0.3f, -inner, thickness * 0.6f, inner * 0.55f, thickness * 0.3f);
    g.setColour (tok.text.withAlpha (alpha));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    if (s.hasKeyboardFocus (false))
    {
        g.setColour (tok.text.withAlpha (tok.focusRingAlpha));
        g.drawEllipse (centre.x - radius - 1.0f, centre.y - radius - 1.0f, radius * 2.0f + 2.0f, radius * 2.0f + 2.0f, 1.0f);
    }
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos, juce::Slider::SliderStyle style, juce::Slider& s)
{
    const auto r = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float alpha = s.isEnabled() ? 1.0f : tok.disabledAlpha;
    if (style == juce::Slider::TwoValueHorizontal)
    {
        // 範囲: 2 つのつまみの間が光る
        const auto track = r.withSizeKeepingCentre (r.getWidth(), 5.0f);
        g.setColour (tok.outline.withAlpha (alpha));
        g.fillRoundedRectangle (track, 2.5f);
        g.setColour (s.findColour (juce::Slider::trackColourId).withAlpha (alpha));
        g.fillRoundedRectangle (juce::Rectangle<float> (minPos, track.getY(), juce::jmax (0.0f, maxPos - minPos), track.getHeight()), 2.5f);
        g.setColour (tok.text.withAlpha (alpha));
        for (float thumb : { minPos, maxPos }) g.fillRoundedRectangle (thumb - 3.0f, r.getCentreY() - 7.0f, 6.0f, 14.0f, 2.0f);
        return;
    }
    const bool horizontal = style == juce::Slider::LinearHorizontal || style == juce::Slider::LinearBar;
    const juce::Colour fill = s.findColour (juce::Slider::trackColourId).withAlpha (alpha);
    const bool bipolar = s.getProperties()["bipolar"];
    const auto thumbColour = (s.isMouseOverOrDragging() && s.isEnabled() ? juce::Colours::white : tok.text).withAlpha (alpha);
    if (horizontal)
    {
        const auto track = r.withSizeKeepingCentre (r.getWidth(), 5.0f);
        g.setColour (tok.outline.withAlpha (alpha));
        g.fillRoundedRectangle (track, 2.5f);
        const float from = bipolar ? track.getCentreX() : track.getX();
        g.setColour (fill);
        g.fillRoundedRectangle (juce::Rectangle<float> (juce::jmin (from, pos), track.getY(), std::abs (pos - from), track.getHeight()), 2.5f);
        g.setColour (thumbColour);
        g.fillEllipse (pos - 6.0f, r.getCentreY() - 6.0f, 12.0f, 12.0f);
    }
    else
    {
        const auto track = r.withSizeKeepingCentre (5.0f, r.getHeight());
        g.setColour (tok.outline.withAlpha (alpha));
        g.fillRoundedRectangle (track, 2.5f);
        const float from = bipolar ? track.getCentreY() : track.getBottom();
        g.setColour (fill);
        g.fillRoundedRectangle (juce::Rectangle<float> (track.getX(), juce::jmin (from, pos), track.getWidth(), std::abs (from - pos)), 2.5f);
        g.setColour (thumbColour);
        g.fillEllipse (r.getCentreX() - 6.0f, pos - 6.0f, 12.0f, 12.0f);
    }
}

namespace
{
const juce::Identifier roundedCornersProperty { "cheebowRoundedCorners" };
}

void setRoundedCorners (juce::Button& button, bool rounded)
{
    if (rounded) button.getProperties().set (roundedCornersProperty, true);
    else button.getProperties().remove (roundedCornersProperty);
    button.repaint();
}

bool hasRoundedCorners (const juce::Button& button) { return button.getProperties().contains (roundedCornersProperty); }

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    juce::Colour c = base;
    if (! b.isEnabled()) c = c.withMultipliedAlpha (0.4f);
    else if (down) c = c.brighter (tok.pressedBrighten);
    else if (highlighted) c = c.brighter (tok.hoverBrighten);
    const float radius = tok.controlRadius;
    const auto rim = b.getToggleState() ? c.brighter (0.3f) : (b.hasKeyboardFocus (false) ? tok.textSecondary : tok.outline);
    const auto rimColour = b.isEnabled() ? rim : rim.withMultipliedAlpha (0.5f); // 無効なら縁も薄く (6D)
    const bool left = b.isConnectedOnLeft(), right = b.isConnectedOnRight(), top = b.isConnectedOnTop(), bottom = b.isConnectedOnBottom();
    if (! (left || right || top || bottom) || hasRoundedCorners (b))
    {
        g.setColour (c);
        g.fillRoundedRectangle (r, radius);
        g.setColour (rimColour);
        g.drawRoundedRectangle (r, radius, 1.0f);
        return;
    }
    // 隣とつながる辺 (セグメントの切替) は角を丸めない
    juce::Path shape;
    shape.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), radius, radius, ! (left || top), ! (right || top), ! (left || bottom),
                               ! (right || bottom));
    g.setColour (c);
    g.fillPath (shape);
    g.setColour (rimColour);
    g.strokePath (shape, juce::PathStrokeType (1.0f));
}

// 2 通り: 高さ 50 px 以上はシリーズのロッカースイッチ (名前が上、ON / OFF が下)。低いものは横型のピルスイッチ (名前が右)。
void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const bool on = b.getToggleState(), enabled = b.isEnabled();
    const juce::Colour colour = b.findColour (juce::ToggleButton::tickColourId);
    auto r = b.getLocalBounds().toFloat();
    if (r.getHeight() >= 50.0f)
    {
        if (b.getButtonText().isNotEmpty())
        {
            g.setColour (enabled ? tok.textSecondary : tok.textSecondary.withAlpha (0.5f));
            g.setFont (tok.font (12.0f));
            g.drawFittedText (b.getButtonText(), r.removeFromTop (16.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
        const auto state = r.removeFromBottom (16.0f);
        g.setColour ((on ? colour : tok.textSecondary).withAlpha (enabled ? 1.0f : 0.5f));
        g.setFont (tok.font (11.5f, true));
        g.drawText (on ? "ON" : "OFF", state, juce::Justification::centred);
        const float bh = juce::jmin (r.getHeight() - 4.0f, 46.0f);
        drawRocker (g, tok, r.withSizeKeepingCentre (27.0f, bh), on, colour, enabled);
        return;
    }
    const float ph = juce::jmin (16.0f, r.getHeight() - 4.0f), pw = ph * 1.8f;
    const juce::Rectangle<float> pill (1.5f, (r.getHeight() - ph) * 0.5f, pw, ph);
    g.setColour (on ? colour.withAlpha (enabled ? 0.9f : tok.disabledAlpha) : tok.background);
    g.fillRoundedRectangle (pill, ph * 0.5f);
    // 無効なときは、ON でも縁とつまみを薄くする (Phase 2.2 の指摘: ON のピルスイッチが有効に見えた)
    const float alpha = enabled ? 1.0f : tok.disabledAlpha;
    const auto rim = (on ? colour : tok.outline.brighter (0.25f)).withMultipliedAlpha (alpha);
    g.setColour (b.hasKeyboardFocus (false) ? tok.text : (highlighted && enabled ? rim.brighter (tok.hoverBrighten * 2.0f) : rim));
    g.drawRoundedRectangle (pill.reduced (0.5f), ph * 0.5f, 1.2f);
    const float d = ph - 5.0f;
    g.setColour ((on ? juce::Colours::white : tok.textSecondary).withMultipliedAlpha (alpha));
    g.fillEllipse (on ? pill.getRight() - d - 2.5f : pill.getX() + 2.5f, pill.getCentreY() - d * 0.5f, d, d);
    g.setColour (enabled ? tok.text : tok.textSecondary.withAlpha (0.6f));
    g.setFont (tok.font (13.0f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().withTrimmedLeft (static_cast<int> (pw) + 9), juce::Justification::centredLeft, 2); // 切り捨て (製品と同じ位置)
}

void LookAndFeel::drawTabButton (juce::TabBarButton& b, juce::Graphics& g, bool over, bool)
{
    auto r = b.getActiveArea().toFloat().reduced (2.0f, 3.0f);
    const bool front = b.isFrontTab();
    g.setColour (front ? tok.panelRaised : (over ? tok.panel.brighter (0.08f) : tok.panel));
    g.fillRoundedRectangle (r, tok.tabRadius);
    if (front)
    {
        g.setGradientFill (juce::ColourGradient (tok.accentGradientStart, r.getX(), 0.0f, tok.accentPartner, r.getRight(), 0.0f, false));
        g.fillRoundedRectangle (juce::Rectangle<float> (r).removeFromBottom (3.0f).reduced (10.0f, 0.0f), 1.5f);
    }
    g.setColour (front ? tok.text : tok.textSecondary);
    g.setFont (tok.font (14.0f, true));
    g.drawText (b.getButtonText(), b.getActiveArea(), juce::Justification::centred);
}

int LookAndFeel::getTabButtonBestWidth (juce::TabBarButton& b, int)
{
    return 40 + juce::GlyphArrangement::getStringWidthInt (tok.font (14.0f, true), b.getButtonText());
}

void paintPanel (juce::Graphics& g, juce::Rectangle<int> area, const Theme& tok, const juce::String& title)
{
    g.setColour (tok.panel);
    g.fillRoundedRectangle (area.toFloat(), tok.panelRadius);
    g.setColour (tok.outline.withAlpha (0.8f));
    g.drawRoundedRectangle (area.toFloat().reduced (0.5f), tok.panelRadius, 1.0f);
    if (title.isNotEmpty())
    {
        auto head = area.reduced (12, 9).removeFromTop (16);
        g.setGradientFill (juce::ColourGradient (tok.accentGradientStart, 0.0f, static_cast<float> (head.getY()), tok.accentPartner, 0.0f, static_cast<float> (head.getBottom()), false));
        g.fillRoundedRectangle (head.removeFromLeft (3).toFloat(), 1.5f);
        g.setColour (tok.text);
        g.setFont (tok.font (13.5f, true));
        g.drawText (title.toUpperCase(), head.withTrimmedLeft (8), juce::Justification::centredLeft);
    }
}
} // namespace cheebow::audio::ui
