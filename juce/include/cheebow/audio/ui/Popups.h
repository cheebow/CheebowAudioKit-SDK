// SPDX-License-Identifier: AGPL-3.0-or-later
// メニューと確認ダイアログ: 出した部品 (エディター) のテーマで描き、エディターが閉じたら一緒に閉じる。
//
// 背景 (ROADMAP「Phase 3 の必須項目」): JUCE のメニューとダイアログは、指定しなければアプリ全体の既定の LookAndFeel で描く。
// プラグインでは既定の LookAndFeel を変えない (ほかのプラグインやホストと共有するため)。そこで、出した部品の LookAndFeel を
// メニューとダイアログに渡す。また、メニューやダイアログを開いたままエディターを閉じたとき、結果の受け取り先が
// 既に無いことがある。ここの関数は、受け取り先が無くなっていたら結果を捨てる。
//
// 既存製品の形 (調査は docs/COMMONIZATION_6D_UI_FOUNDATION_REPORT.md §2):
//  - FXtend: menu.setLookAndFeel (&getLookAndFeel()) と SafePointer。ScopedMessageBox をエディターのメンバーに持つ。
//  - FMLUME・SONOVEIL: new AlertWindow + enterModalState (true, callback, true)、SafePointer。閉じたエディターの後に窓が残る。
// メッセージスレッドで使う。
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace cheebow::audio::ui
{
// target のテーマでメニューを出す。onResult は、選ばれた項目の ID (閉じただけなら 0) で呼ばれる。
// target が結果の前に壊れたら呼ばれない。出す位置は options のとおり (対象の部品がなければ、JUCE の既定どおりマウスの位置)。
// 部品の下に出すときは options.withTargetComponent (&target) を渡す。
void showMenu (juce::PopupMenu menu, juce::Component& target, std::function<void (int)> onResult,
               juce::PopupMenu::Options options = juce::PopupMenu::Options());

// エディター (owner) が持つダイアログの持ち主。開いているダイアログを覚え、closeAll() か、この持ち主が壊れたときに閉じる。
// 閉じたダイアログの結果は捨てる (コールバックは呼ばれない)。ダイアログは owner のテーマで描き、owner の上に置く。
//
//   // エディターのメンバー (owner より後に宣言して、先に壊れるようにする)
//   ui::DialogOwner dialogs { *this };
//   dialogs.confirm ("Replace preset?", "...", "Replace", "Cancel", [this] (bool yes) { if (yes) ... });
//
// 文言は製品が渡す (製品ごとの文面を保つ)。キー: Return = 確定、Esc = 取り消し。
class DialogOwner
{
public:
    // showOnDesktop: false なら窓をデスクトップに出さない (自動テスト用。動作と結果の受け渡しは同じ)
    explicit DialogOwner (juce::Component& owner, bool showOnDesktop = true);
    ~DialogOwner();

    // 確認。onAnswer (true) = 確定のボタン、(false) = 取り消し (Esc を含む)。
    void confirm (const juce::String& title, const juce::String& message, const juce::String& confirmText, const juce::String& cancelText,
                  std::function<void (bool)> onAnswer, juce::MessageBoxIconType icon = juce::MessageBoxIconType::QuestionIcon);
    // 1 行の文字の入力 (保存の名前など)。onOk は確定したときだけ、入力された文字列で呼ばれる。
    // fieldLabel: 入力欄の上の見出し (空なら出さない)。
    void askText (const juce::String& title, const juce::String& message, const juce::String& initialText, const juce::String& okText,
                  const juce::String& cancelText, std::function<void (const juce::String&)> onOk, const juce::String& fieldLabel = {});
    // 知らせるだけ (ボタン 1 つ)。
    void notify (const juce::String& title, const juce::String& message, const juce::String& buttonText = "OK",
                 juce::MessageBoxIconType icon = juce::MessageBoxIconType::WarningIcon);

    // 製品が欄 (入力欄、選択欄など) を足すダイアログ: create で窓を作り、欄とボタンを足してから show で出す。
    // onResult は、押したボタンの番号 (Esc などで閉じたら 0) と窓で呼ばれる (窓は、その呼び出しの後に消える)。
    // create した窓は、必ず show に渡す。
    juce::AlertWindow& create (const juce::String& title, const juce::String& message,
                               juce::MessageBoxIconType icon = juce::MessageBoxIconType::NoIcon);
    void show (juce::AlertWindow& window, std::function<void (juce::AlertWindow&, int)> onResult);

    // 開いているダイアログを閉じる (結果は捨てる)。
    void closeAll();
    int openCount() const;
    // テスト用: 開いている窓 (古い順)。
    std::vector<juce::AlertWindow*> openWindows() const;

private:

    juce::Component& owner;
    bool onDesktop;
    std::vector<juce::Component::SafePointer<juce::AlertWindow>> windows;
    std::shared_ptr<int> alive = std::make_shared<int> (0); // 結果を受け取ってよいか (持ち主が生きている間だけ)
    JUCE_DECLARE_NON_COPYABLE (DialogOwner)
};
} // namespace cheebow::audio::ui
