// SPDX-License-Identifier: AGPL-3.0-or-later
// 段階 6D で新規。形は FXtend src/PluginEditor.cpp (メニューの LookAndFeel と whenAlive)、FMLUME・SONOVEIL の
// 保存のダイアログ (AlertWindow と enterModalState) を参考にした (docs/REUSE_LOG.md)。
// 段階 6E-1: 製品が欄を足すダイアログ (create / show)、入力欄の見出し。メニューの位置は options のまま (SONOVEIL の、
// マウスの位置に出すメニュー)。
#include "cheebow/audio/ui/Popups.h"

namespace cheebow::audio::ui
{
void showMenu (juce::PopupMenu menu, juce::Component& target, std::function<void (int)> onResult, juce::PopupMenu::Options options)
{
    menu.setLookAndFeel (&target.getLookAndFeel());
    menu.showMenuAsync (options, [safe = juce::Component::SafePointer<juce::Component> (&target), callback = std::move (onResult)] (int result) {
        if (safe != nullptr && callback != nullptr) callback (result);
    });
}

DialogOwner::DialogOwner (juce::Component& ownerComponent, bool showOnDesktop) : owner (ownerComponent), onDesktop (showOnDesktop) {}

DialogOwner::~DialogOwner()
{
    alive.reset(); // 以後の結果は捨てる
    closeAll();
}

juce::AlertWindow& DialogOwner::create (const juce::String& title, const juce::String& message, juce::MessageBoxIconType icon)
{
    auto* window = new juce::AlertWindow (title, message, icon, &owner);
    window->setLookAndFeel (&owner.getLookAndFeel());
    if (! onDesktop) window->removeFromDesktop();
    return *window;
}

void DialogOwner::show (juce::AlertWindow& window, std::function<void (juce::AlertWindow&, int)> onResult)
{
    windows.erase (std::remove_if (windows.begin(), windows.end(), [] (const auto& w) { return w == nullptr; }), windows.end());
    windows.emplace_back (&window);
    std::weak_ptr<int> token = alive;
    juce::Component::SafePointer<juce::AlertWindow> safe (&window);
    // deleteWhenDismissed: JUCE は結果を知らせたあとで窓を消す。closeAll で先に消したときは、safe が空になって捨てる
    window.enterModalState (onDesktop, juce::ModalCallbackFunction::create ([token, safe, callback = std::move (onResult)] (int result) {
        if (token.expired() || safe == nullptr || callback == nullptr) return;
        callback (*safe.getComponent(), result);
    }), true);
}

void DialogOwner::confirm (const juce::String& title, const juce::String& message, const juce::String& confirmText, const juce::String& cancelText,
                           std::function<void (bool)> onAnswer, juce::MessageBoxIconType icon)
{
    auto& window = create (title, message, icon);
    window.addButton (confirmText, 1, juce::KeyPress (juce::KeyPress::returnKey));
    window.addButton (cancelText, 0, juce::KeyPress (juce::KeyPress::escapeKey));
    show (window, [answer = std::move (onAnswer)] (juce::AlertWindow&, int result) {
        if (answer != nullptr) answer (result == 1);
    });
}

void DialogOwner::askText (const juce::String& title, const juce::String& message, const juce::String& initialText, const juce::String& okText,
                           const juce::String& cancelText, std::function<void (const juce::String&)> onOk, const juce::String& fieldLabel)
{
    auto& window = create (title, message, juce::MessageBoxIconType::NoIcon);
    window.addTextEditor ("text", initialText, fieldLabel);
    window.addButton (okText, 1, juce::KeyPress (juce::KeyPress::returnKey));
    window.addButton (cancelText, 0, juce::KeyPress (juce::KeyPress::escapeKey));
    show (window, [ok = std::move (onOk)] (juce::AlertWindow& w, int result) {
        if (result == 1 && ok != nullptr) ok (w.getTextEditorContents ("text"));
    });
}

void DialogOwner::notify (const juce::String& title, const juce::String& message, const juce::String& buttonText, juce::MessageBoxIconType icon)
{
    auto& window = create (title, message, icon);
    window.addButton (buttonText, 1, juce::KeyPress (juce::KeyPress::returnKey), juce::KeyPress (juce::KeyPress::escapeKey));
    show (window, {});
}

void DialogOwner::closeAll()
{
    auto open = std::move (windows);
    windows.clear();
    for (auto& w : open)
        if (auto* window = w.getComponent()) delete window; // JUCE のモーダルの管理は、消された部品を外し、結果 0 を送る (token で捨てる)
}

int DialogOwner::openCount() const
{
    return static_cast<int> (std::count_if (windows.begin(), windows.end(), [] (const auto& w) { return w != nullptr; }));
}

std::vector<juce::AlertWindow*> DialogOwner::openWindows() const
{
    std::vector<juce::AlertWindow*> result;
    for (const auto& w : windows)
        if (auto* window = w.getComponent()) result.push_back (window);
    return result;
}
} // namespace cheebow::audio::ui
