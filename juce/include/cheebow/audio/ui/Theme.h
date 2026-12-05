// SPDX-License-Identifier: AGPL-3.0-or-later
// 共通テーマ: デザイントークン (色・状態) と、それで描く LookAndFeel。POLYBRISK / FMLUME / SONOVEIL のシリーズの見た目。
// 製品ごとの違い (製品名、アクセント、グラデーション、書体、角の丸み、メーターの色) は Theme の値として渡す。部品は色を覚えず、
// 描くたびに themeOf() で LookAndFeel から読むので、テーマは実行中に差し替えられる (LookAndFeel::setTheme)。
// 製品の部品の形そのもの (ノブの描き方など) を変えるときは、LookAndFeel を派生して draw... を上書きする (段階 6D)。
//
// 由来: SONOVEIL Source/UI/Common/Theme.{h,cpp} (ThemeTokens、SeriesLookAndFeel、paintPanel)。その元は FMLUME
// Source/UI/Common/Theme.{h,cpp} (docs/REUSE_LOG.md)。
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace cheebow::audio::ui
{
struct Theme
{
    // ---- 製品ごと ----
    juce::String productName { "CHEEBOW" };
    juce::Colour accent { 0xffeba2b8 };        // 主役の色 (単色で塗るところ: スライダーの塗り、ON のスイッチ、メニューの選択、入力欄の枠)
    juce::Colour accentPartner { 0xffc9a6e6 }; // グラデーションの終点
    juce::Colour accentGradientStart { 0xffeba2b8 }; // グラデーションの始点 (ノブの弧、見出しの棒、タブの下線、製品名)。series() は accent と同じにする

    // ---- シリーズ共通 (既定値は docs/DESIGN_SYSTEM.md の表) ----
    juce::Colour background { 0xff12131c };
    juce::Colour panel { 0xff1b1d2b };
    juce::Colour panelRaised { 0xff262940 };
    juce::Colour outline { 0xff34385a };
    juce::Colour text { 0xffe8e9f3 };
    juce::Colour textSecondary { 0xff9a9db8 };
    juce::Colour good { 0xff5fe0a0 };
    juce::Colour warn { 0xffffd23c };          // 警告、メーターの上の方
    juce::Colour bad { 0xffff5470 };           // エラー、クリップ
    juce::Colour onAccent { 0xff0d0e17 };      // アクセントで塗った上の文字 (選択中のボタンなど)
    juce::Colour devTag { 0xffff6a3c };        // 開発版の印
    juce::Colour switchOff { 0xff5a5e78 };     // オフのスイッチのつまみ

    // アクセント以外の色をノブに付けたときのグラデーションの組 (段階 6E-2)。弧は from から to へ。
    // ここにない色は、その色から明るい色へ (6D と同じ)。例: FMLUME の 2 番目の強調色 (橙 → ピンク)
    struct GradientPair
    {
        juce::Colour from, to;
    };
    std::vector<GradientPair> gradientPairs;
    juce::Colour gradientEndFor (juce::Colour start) const
    {
        for (const auto& pair : gradientPairs)
            if (pair.from == start) return pair.to;
        return start.brighter (0.3f);
    }

    // ---- 状態 ----
    float disabledAlpha = 0.35f;               // 無効な部品の濃さ
    float hoverBrighten = 0.12f;               // ポインターが乗ったとき
    float pressedBrighten = 0.25f;             // 押している間
    float focusRingAlpha = 0.5f;               // キーボードフォーカスの輪 (text の色)

    // ---- メーター ---- 低い / 中 (警告) / 高い (クリップ近く) の帯の色
    juce::Colour meterLow { 0xff5fe0a0 };
    juce::Colour meterMid { 0xffffd23c };
    juce::Colour meterHigh { 0xffff5470 };

    // ---- 形 ---- 角の丸み (px)
    float panelRadius = 8.0f;
    float controlRadius = 5.0f;                // ボタン
    float tabRadius = 6.0f;

    // ---- 書体 ---- 空ならシステムの書体。名前のある書体が無い環境では、JUCE がほかの書体で代える。
    // 同梱の書体を使うときは、ライセンスを確かめてから (docs/DESIGN_SYSTEM.md)。
    juce::String typefaceName;
    juce::String typefaceStyle;                // 例: "Medium"。空なら普通
    juce::String typefaceBoldStyle;            // 例: "Demi Bold"。空なら太字
    float fontHeightScale = 1.0f;              // 書体ごとの大きさの補正 (字の高さ = 指定 x この値)

    // この Theme の書体で、大きさ size の字。
    juce::Font font (float size, bool bold = false) const;

    // シリーズの土台に、製品名とアクセントだけを載せたテーマ。
    static Theme series (juce::String productName, juce::Colour accent, juce::Colour accentPartner)
    {
        Theme t;
        t.productName = std::move (productName);
        t.accent = accent;
        t.accentGradientStart = accent;
        t.accentPartner = accentPartner;
        return t;
    }
};

// ノブとスライダーの操作 (新製品の標準は docs/DESIGN_SYSTEM.md)。製品ごとに LookAndFeel::interaction で変えられる。
// 部品単位で変えるには ValueSlider::interactionOverride。
struct Interaction
{
    enum class DoubleClick { typeValue, resetToDefault, none };
    int dragPixels = 220;        // 全範囲を動かすのに要るドラッグ量 (juce::Slider::setMouseDragSensitivity の単位)
    int fineDragPixels = 1200;   // Shift を押している間
    DoubleClick doubleClick = DoubleClick::typeValue;
    bool altClickResets = true;  // Alt (Option) + クリックで既定値
    bool contextMenu = true;     // 右クリックのメニュー (既定値に戻す / 数値を入力)
    // contextMenu が false のとき、右クリック (Mac の Control + クリックも) を、ふつうのクリックとして juce::Slider に渡す
    // (つまみを押してドラッグできる。JUCE のスライダーの既定の動作)。false なら何もしない。POLYBRISK が使う (段階 6E-3)。
    bool rightClickDrags = false;
};

// システムの書体の字 (テーマの書体を使わない場所。部品の中では themeOf (c).font を使う)。
inline juce::Font font (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

// ボタンの角を、隣とつながった辺 (setConnectedEdges) があっても全部丸く描く (FMLUME・SONOVEIL・POLYBRISK の
// SIMPLE / ADVANCED: 辺はつながったまま (文字の余白は JUCE の、つながった形のもの)、角は丸い)。
void setRoundedCorners (juce::Button& button, bool rounded);
bool hasRoundedCorners (const juce::Button& button);

// 製品は、部品の形を変えるときだけ派生する (draw... を上書き)。色・書体・丸みは Theme で足りる。
class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    explicit LookAndFeel (Theme theme = {});
    const Theme& theme() const noexcept { return tok; }
    // テーマを差し替える。呼んだあと、画面の最上位の部品で sendLookAndFeelChange() を呼ぶと全体が描き直される。
    void setTheme (Theme theme);

    Interaction interaction;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return tok.font (juce::jmin (13.0f, static_cast<float> (h) * 0.6f), true); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return tok.font (13.0f); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    juce::Font getPopupMenuFont() override { return tok.font (13.5f); }
    juce::Font getAlertWindowTitleFont() override { return tok.font (16.0f, true); }
    juce::Font getAlertWindowMessageFont() override { return tok.font (14.0f); }
    juce::Font getAlertWindowFont() override { return tok.font (13.0f); }
    void drawTabButton (juce::TabBarButton&, juce::Graphics&, bool over, bool down) override;
    int getTabButtonBestWidth (juce::TabBarButton&, int) override;

protected:
    // setTheme の直後 (色を設定し直したあと)。派生した製品が、自分の色の設定を足す場所。
    // 構築時は呼ばれない (派生の構築の前なので): 派生のコンストラクターでも同じ設定をする。
    virtual void themeChanged() {}

private:
    void applyColours();
    Theme tok;
};

// 部品が使っているテーマと操作設定。Kit の LookAndFeel が付いていなければ既定値 (シリーズの土台)。
const Theme& themeOf (const juce::Component& component);
const Interaction& interactionOf (const juce::Component& component);

// 角の丸いパネルと、シリーズの見出し (アクセントの縦棒 + 太字の大文字)。
// theme.panelRadius の角。見出しの棒は accentGradientStart → accentPartner。
void paintPanel (juce::Graphics& g, juce::Rectangle<int> area, const Theme& theme, const juce::String& title = {});
inline constexpr int panelHeaderHeight = 26;
inline juce::Rectangle<int> panelContent (juce::Rectangle<int> area, int padX = 12, int padY = 9, int headerTrim = 4)
{
    return area.reduced (padX, padY).withTrimmedTop (panelHeaderHeight - headerTrim);
}

// スライダーの塗りを中央 (0 の位置) から伸ばす。パン、±の量など。
inline void setBipolar (juce::Slider& slider, bool bipolar = true) { slider.getProperties().set ("bipolar", bipolar); }
} // namespace cheebow::audio::ui
