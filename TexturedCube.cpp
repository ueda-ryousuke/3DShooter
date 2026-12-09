#include "TexturedCube.h"
#include <map>

using namespace KamataEngine;

namespace {
// テクスチャ番号 → そのテクスチャ専用のモデル
std::map<uint32_t, Model*> sModels;
} // namespace

uint32_t TexturedCube::Load(const std::string& fileName) {
	uint32_t texture = TextureManager::Load(fileName);
	// 同じ画像を2回読み込んでもモデルは1つだけ
	if (sModels.find(texture) == sModels.end()) {
		// sModels[texture] = Model::CreateFromOBJ("cube", true); // 旧：用意されていた cube.obj を読み込んでいた
		sModels[texture] = Model::Create(); // 立方体をプログラムで作る（モデルのファイルを使わない）
	}
	return texture;
}

void TexturedCube::Draw(const WorldTransform& worldTransform, const Camera& camera, uint32_t texture) {
	auto it = sModels.find(texture);
	if (it == sModels.end()) {
		return; // Load していないテクスチャ
	}
	it->second->Draw(worldTransform, camera, texture);
}

void TexturedCube::Finalize() {
	for (auto& pair : sModels) {
		delete pair.second;
	}
	sModels.clear();
}
