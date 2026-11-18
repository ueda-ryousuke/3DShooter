#pragma once
#include "KamataEngine.h"
#include"worldTransformUpdate.h"
// 敵：フィールドの縁に出現 → 一定距離までプレイヤーに近づく → 一定間隔で撃つ
class Enemy {
public:
	void Initialize(KamataEngine::Model* model);
	void Spawn(float x, float z);
	// 戻り値が true のフレームで弾を撃つ
	bool Update(const KamataEngine::Vector3& playerPosition);
	void Draw(const KamataEngine::Camera& camera);

	bool IsAlive() const { return alive_; }
	void Kill() { alive_ = false; }
	const KamataEngine::Vector3& GetPosition() const { return worldTransform_.translation_; }

private:
	KamataEngine::Model* model_ = nullptr; // 所有しない
	KamataEngine::WorldTransform worldTransform_;
	int shotTimer_ = 0;
	bool alive_ = false;
};
