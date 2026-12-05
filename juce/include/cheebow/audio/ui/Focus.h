// SPDX-License-Identifier: AGPL-3.0-or-later
// ホスト (DAW) のキー操作を横取りしないための仕組み。
// JUCE のボタンや選択欄は、クリックするとキーボードフォーカスを受け取り、そのあとの Return・矢印・スペースを
// 自分で処理する。プラグインでは、それがホストのキー操作 (再生 / 停止など) の横取りになる。
// 方針: キーを受け取ってよいのは文字の入力欄だけ。ほかの部品がフォーカスを受け取ったら、すぐに「受け皿」へ移す。
// 受け皿はキーを処理しないので、キーはホストへ渡る。入力欄は、入力を終えたら (Return / Esc) フォーカスを手放す。
//
// 部品ごとの setWantsKeyboardFocus (false) だけには頼らない: JUCE は有効 / 無効の切り替えや見た目の更新で
// その設定を戻すことがあり (Label、ComboBox)、表示していない部品には設定が届かない。
//
// 使い方: エディターのメンバーに KeyboardFocusGuard を置く (受け皿は、エディター内の全体を覆う部品など)。
//   focusGuard = std::make_unique<ui::KeyboardFocusGuard> (*this, content);
// メッセージスレッドで使う。
//
// 由来: POLYBRISK src/ui/Controls.{h,cpp} (markAsFocusSink、mayHoldKeyboardFocus、releaseKeysAfterTextEntry)、
// src/PluginEditor.cpp (focusTargetFor、globalFocusChanged) (docs/REUSE_LOG.md)。
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace cheebow::audio::ui
{
// キーボードフォーカスの受け皿にする。受け皿はフォーカスを受け取るが、キーは処理しない。
void markAsFocusSink (juce::Component& component);
bool isFocusSink (const juce::Component& component);

// キーを自分で使う部品として許す (その内側も)。例: 矢印キーで行を選ぶリスト (SONOVEIL のプリセットのブラウザー)。
// 製品が、キーを使う機能のある部品にだけ付ける。ほかの部品のキーは、これまでどおりホストのもの。
void allowKeyboardFocus (juce::Component& component, bool allow = true);

// この部品がキーボードフォーカスを持ち続けてよいか。文字の入力欄 (juce::TextEditor) とその内側、
// allowKeyboardFocus を付けた部品とその内側、受け皿なら true。
bool mayHoldKeyboardFocus (const juce::Component& component);

// root 以下の文字の入力欄が、入力を終えたらフォーカスを手放すようにする: Esc、および 1 行の欄の Return。
// 既にある Return / Esc の処理は残し、そのあとに手放す。何度呼んでもよい。
// KeyboardFocusGuard は、入力欄がフォーカスを受け取るたびにこれを呼ぶ (あとから作られる数値入力欄にも効く)。
void releaseKeysAfterTextEntry (juce::Component& root);

class KeyboardFocusGuard final : private juce::FocusChangeListener
{
public:
    // root: 見張る範囲 (エディター)。sink: 受け皿 (root の内側の部品。root 自身でもよい)。どちらも guard より長く生きること。
    KeyboardFocusGuard (juce::Component& root, juce::Component& sink);
    ~KeyboardFocusGuard() override;

    // focused がフォーカスを受け取ったとき、移す先。移さなくてよければ nullptr
    // (範囲の外、入力欄、受け皿)。テストから直接呼べる。
    juce::Component* targetFor (juce::Component* focused) const;

private:
    void globalFocusChanged (juce::Component* focused) override;
    juce::Component& root;
    juce::Component& sink;
};
} // namespace cheebow::audio::ui
