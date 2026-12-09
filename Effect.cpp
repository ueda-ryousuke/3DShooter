#include "Effect.h"
#include "TexturedCube.h"
#include "worldTransformUpdate.h"

using namespace KamataEngine;

void EffectManager::Reset() {
	for (Effect& e : effects_) {
		e.active = false;
	}
}

void EffectManager::Spawn(const Vector3& position, float startSize, float endSize, int life, uint32_t texture, float height) {
	for (Effect& e : effects_) {
		if (e.active) {
			continue;
		}
		if (!e.initialized) {
			e.wt.Initialize();
			e.initialized = true;
		}
		e.active = true;
		e.wt.translation_ = {position.x, height, position.z};
		e.wt.rotation_.y = 0.0f;
		e.startSize = startSize;
		e.endSize = endSize;
		e.life = life;
		e.maxLife = life;
		e.texture = texture;
		e.wt.scale_ = {startSize, 0.05f, startSize};
		WorldTransformUpdate(e.wt);
		return;
	}
	// 空きがなければ出さない（大量撃破時の負荷対策）
}

void EffectManager::Update() {
	for (Effect& e : effects_) {
		if (!e.active) {
			continue;
		}
		if (--e.life <= 0) {
			e.active = false;
			continue;
		}
		float t = 1.0f - static_cast<float>(e.life) / static_cast<float>(e.maxLife);
		float s = e.startSize + (e.endSize - e.startSize) * t;
		// 最後の方は薄く（細く）なって消える
		float thin = e.life < 8 ? static_cast<float>(e.life) / 8.0f : 1.0f;
		e.wt.scale_ = {s * thin, 0.05f, s * thin};
		e.wt.rotation_.y += 0.08f;
		WorldTransformUpdate(e.wt);
	}
}

void EffectManager::Draw(const Camera& camera) {
	for (Effect& e : effects_) {
		if (e.active) {
			TexturedCube::Draw(e.wt, camera, e.texture);
		}
	}
}
