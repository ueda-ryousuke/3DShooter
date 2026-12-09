#pragma once
#include "KamataEngine.h"
#include <string>

// テクスチャを貼ったキューブを描くための仕組み
// KamataEngine の Model は、Draw でテクスチャを指定すると同じモデルの他の描画にもそのテクスチャが反映されてしまう。
// そこで「テクスチャ1枚につきキューブのモデルを1つ」用意して、テクスチャごとに別のモデルで描く。
namespace TexturedCube {
// テクスチャを読み込み、そのテクスチャ専用のキューブモデルも作る（Initialize の中で呼ぶ）
uint32_t Load(const std::string& fileName);
// texture 専用のモデルで描く
void Draw(const KamataEngine::WorldTransform& worldTransform, const KamataEngine::Camera& camera, uint32_t texture);
// 作ったモデルをすべて解放する（GameScene のデストラクタで呼ぶ）
void Finalize();
} // namespace TexturedCube
