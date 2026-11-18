#pragma once
#include "KamataEngine.h"

// 自機・敵で共通に使う弾（XZ平面を一定速度で直進する）
class Bullet {
public:
	void Initialize(KamataEngine::Model* model, float scale);
	void Fire(const KamataEngine::Vector3& position, float vx, float vz, int life);
	void Update();
	void Draw(const KamataEngine::Camera& camera);

	bool IsActive() const { return active_; }
	void Deactivate() { active_ = false; }
	const KamataEngine::Vector3& GetPosition() const { return worldTransform_.translation_; }

private:
	KamataEngine::Model* model_ = nullptr; // 所有しない
	KamataEngine::WorldTransform worldTransform_;
	float vx_ = 0.0f;
	float vz_ = 0.0f;
	int life_ = 0;
	bool active_ = false;
};
