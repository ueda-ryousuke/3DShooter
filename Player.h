#pragma once
#include "Bullet.h"
#include "KamataEngine.h"
#include <array>

// プレイヤー：移動(WASD)・360度射撃(←→で向き回転 / SPACEで発射)・HPを担当
class Player {
public:
	static constexpr int kBulletMax = 64;
	static constexpr int kHpMax = 3;

	void Initialize(KamataEngine::Model* model);
	void Reset();
	void Update(KamataEngine::Input* input);
	void Draw(const KamataEngine::Camera& camera);

	// 被弾処理。HPが0になったら true を返す
	bool TakeDamage();
	bool IsInvincible() const { return invincible_ > 0; }
	int GetHp() const { return hp_; }
	const KamataEngine::Vector3& GetPosition() const { return worldTransform_.translation_; }
	std::array<Bullet, kBulletMax>& GetBullets() { return bullets_; }

private:
	void Shoot();

	KamataEngine::Model* model_ = nullptr; // 所有しない
	KamataEngine::WorldTransform worldTransform_;
	float aimAngle_ = 0.0f; // 0 = +Z方向、ラジアン
	int shotCooldown_ = 0;
	int invincible_ = 0; // 被弾後の無敵フレーム
	int hp_ = kHpMax;
	std::array<Bullet, kBulletMax> bullets_;
};
