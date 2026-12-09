#pragma once

// ウィンドウ（画面）の大きさ。main.cpp のウィンドウ作成と、マウス座標の変換の両方でこれを使う
// （全画面ではなく、1920x1080 のウィンドウで起動する）
namespace Screen {
// constexpr int kWidth = 1920; // 旧：固定
// constexpr int kHeight = 1080;
// → 1920x1080 を目標にして、タスクバーに隠れる場合は 16:9 のまま入る大きさに縮める（main.cpp で実際の大きさに書きかえる）
inline int kWidth = 1920;
inline int kHeight = 1080;
} // namespace Screen
