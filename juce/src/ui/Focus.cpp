// SPDX-License-Identifier: AGPL-3.0-or-later
// 由来: POLYBRISK src/ui/Controls.cpp、src/PluginEditor.cpp (docs/REUSE_LOG.md)。
// 変更: エディターへ足せるクラス (KeyboardFocusGuard) にまとめた。入力欄がフォーカスを受け取った時点で
// 「入力を終えたら手放す」を設定する (元は、入力欄を作り直すたびに呼び直す必要があった)。
// 段階 6E-1: キーを使う部品を製品が許す (allowKeyboardFocus。SONOVEIL のブラウザーの、矢印キーで試聴するリスト)。
#include "cheebow/audio/ui/Focus.h"

namespace cheebow::audio::ui
{
namespace
{
const juce::Identifier focusSinkProperty { "cheebowFocusSink" };
const juce::Identifier focusReleaseProperty { "cheebowReleasesFocus" };
const juce::Identifier keyboardUserProperty { "cheebowUsesKeys" };
} // namespace

void allowKeyboardFocus (juce::Component& component, bool allow)
{
    if (allow) component.getProperties().set (keyboardUserProperty, true);
    else component.getProperties().remove (keyboardUserProperty);
}

void markAsFocusSink (juce::Component& component)
{
    component.getProperties().set (focusSinkProperty, true);
    component.setWantsKeyboardFocus (true);
}

bool isFocusSink (const juce::Component& component)
{
    return component.getProperties().contains (focusSinkProperty);
}

bool mayHoldKeyboardFocus (const juce::Component& component)
{
    if (isFocusSink (component)) return true;
    // 入力欄そのもの、またはその内側 (ノブの数値入力や、編集できる選択欄の入力欄も TextEditor)。
    // キーを使うと製品が示した部品 (allowKeyboardFocus) とその内側
    for (const auto* c = &component; c != nullptr; c = c->getParentComponent())
        if (dynamic_cast<const juce::TextEditor*> (c) != nullptr || c->getProperties().contains (keyboardUserProperty)) return true;
    return false;
}

void releaseKeysAfterTextEntry (juce::Component& root)
{
    if (auto* editor = dynamic_cast<juce::TextEditor*> (&root))
    {
        if (! editor->getProperties().contains (focusReleaseProperty))
        {
            editor->getProperties().set (focusReleaseProperty, true);
            const juce::Component::SafePointer<juce::TextEditor> safe (editor);
            const auto thenRelease = [safe] (std::function<void()> existing) {
                return [safe, handler = std::move (existing)] {
                    if (handler != nullptr) handler();
                    if (safe != nullptr) safe->giveAwayKeyboardFocus();
                };
            };
            editor->onEscapeKey = thenRelease (editor->onEscapeKey);
            // 複数行の欄では Return は改行に使うことがあるので、1 行の欄だけ
            if (! editor->isMultiLine()) editor->onReturnKey = thenRelease (editor->onReturnKey);
        }
        return; // 入力欄の内側の部品には触れない
    }
    for (auto* child : root.getChildren()) releaseKeysAfterTextEntry (*child);
}

KeyboardFocusGuard::KeyboardFocusGuard (juce::Component& rootComponent, juce::Component& sinkComponent) : root (rootComponent), sink (sinkComponent)
{
    markAsFocusSink (sink);
    releaseKeysAfterTextEntry (root);
    juce::Desktop::getInstance().addFocusChangeListener (this);
}

KeyboardFocusGuard::~KeyboardFocusGuard()
{
    juce::Desktop::getInstance().removeFocusChangeListener (this);
}

juce::Component* KeyboardFocusGuard::targetFor (juce::Component* focused) const
{
    // 見張る範囲の外 (ほかのウインドウ、選択欄のメニュー) には関与しない
    if (focused == nullptr || ! (focused == &root || root.isParentOf (focused))) return nullptr;
    return mayHoldKeyboardFocus (*focused) ? nullptr : &sink;
}

void KeyboardFocusGuard::globalFocusChanged (juce::Component* focused)
{
    if (focused != nullptr && (focused == &root || root.isParentOf (focused)))
    {
        // あとから作られた入力欄 (スライダーの数値入力など) にも「終えたら手放す」を付ける
        for (auto* c = focused; c != nullptr && c != root.getParentComponent(); c = c->getParentComponent())
            if (auto* editor = dynamic_cast<juce::TextEditor*> (c)) releaseKeysAfterTextEntry (*editor);
    }
    // ボタンや選択欄がフォーカスを受け取った: キーを処理しない受け皿へ移す。以後のキーはホストへ渡る
    if (auto* target = targetFor (focused)) target->grabKeyboardFocus();
}
} // namespace cheebow::audio::ui
