#pragma once
#include "KamataEngine.h"
#include <array>

// ダメージ数字の演出：キューブを7セグメント状に並べて、敵の頭上に数字を浮かせる
// （テクスチャ不要。ふわっと上に流れて最後は縮んで消える。クリティカルは大きく表示）
class DamageText {
public:
	static constexpr int kMax = 48;       // 同時に出せる数字の数
	static constexpr int kMaxDigits = 3;  // 最大桁数（999まで）
	static constexpr int kSegments = 7;

	void Initialize(KamataEngine::Model* model);
	void Reset();
	void Add(const KamataEngine::Vector3& position, int value, bool critical);
	void Update();
	void Draw(const KamataEngine::Camera& camera);
	// 数字の画像（通常・クリティカル）。設定しなければモデルのまま
	void SetTextures(uint32_t normal, uint32_t critical);

private:
	struct Text {
		bool active = false;
		int life = 0;
		int age = 0;
		int digitCount = 0;
		int digits[kMaxDigits] = {};
		float size = 1.0f;
		bool critical = false;
		KamataEngine::Vector3 position{};
		KamataEngine::WorldTransform segments[kMaxDigits][kSegments];
	};

	KamataEngine::Model* model_ = nullptr; // 所有しない
	std::array<Text, kMax> texts_;
	bool hasTextures_ = false;
	uint32_t normalTexture_ = 0;
	uint32_t criticalTexture_ = 0;
};
