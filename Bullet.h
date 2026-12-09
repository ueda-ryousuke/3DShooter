#pragma once
#include "KamataEngine.h"

// 自機・敵で共通に使う弾（XZ平面を一定速度で直進する）
class Bullet {
public:
	void Initialize(KamataEngine::Model* model, float scale);
	// pierce: 敵に当たっても消えずに貫通できる回数(0なら最初の命中で消える)
	void Fire(const KamataEngine::Vector3& position, float vx, float vz, int life, int pierce = 0);
	void Update();
	// 命中時に呼ぶ。弾が消えたら true（貫通が残っていれば false で飛び続ける）
	bool OnHit();
	void Draw(const KamataEngine::Camera& camera);

	bool IsActive() const { return active_; }
	void Deactivate() { active_ = false; }
	const KamataEngine::Vector3& GetPosition() const { return worldTransform_.translation_; }
	// 弾の見た目のテクスチャ（設定しなければモデルのまま）
	void SetTexture(uint32_t texture) {
		texture_ = texture;
		hasTexture_ = true;
	}

private:
	KamataEngine::Model* model_ = nullptr; // 所有しない
	KamataEngine::WorldTransform worldTransform_;
	float vx_ = 0.0f;
	float vz_ = 0.0f;
	int life_ = 0;
	int pierce_ = 0; // 残り貫通回数
	bool active_ = false;
	bool hasTexture_ = false;
	uint32_t texture_ = 0;
};
