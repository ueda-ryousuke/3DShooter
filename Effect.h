#pragma once
#include "KamataEngine.h"

// 見た目だけの演出（撃破の煙、爆発、レベルアップの光など）
// 平たいキューブを広げながら消していく
class EffectManager {
public:
	static constexpr int kMax = 128;

	void Reset();
	// position に、startSize から endSize まで life フレームかけて広がる演出を出す
	void Spawn(const KamataEngine::Vector3& position, float startSize, float endSize, int life, uint32_t texture, float height = 1.0f);
	void Update();
	void Draw(const KamataEngine::Camera& camera);

private:
	struct Effect {
		bool active = false;
		KamataEngine::WorldTransform wt;
		bool initialized = false;
		float startSize = 1.0f;
		float endSize = 1.0f;
		int life = 0;
		int maxLife = 1;
		uint32_t texture = 0;
	};
	Effect effects_[kMax];
};
