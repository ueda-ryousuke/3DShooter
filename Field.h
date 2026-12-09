#pragma once

// フィールドの広さ（上空から見たときの移動範囲の半分の長さ）
namespace Field {
// constexpr float kHalfX = 22.0f; // 左右 // 旧：固定（画面の端まで行けなかった）
// constexpr float kHalfZ = 14.0f; // 前後
// → GameScene::Initialize で、カメラに映る範囲に合わせて計算し直す（下の値は計算前の初期値）
inline float kHalfX = 22.0f; // 左右
inline float kHalfZ = 14.0f; // 前後
} // namespace Field
