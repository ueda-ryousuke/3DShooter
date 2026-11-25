#pragma once
#include "Bullet.h"
#include "KamataEngine.h"
#include <array>

// プレイヤー：移動(WASD)・360度射撃(←→で向き回転 / SPACEで発射)・HPを担当
class Player {
public:
	static constexpr int kBulletMax = 256; // 3方向の連射＋全方位バーストで弾が増えるので多めに
	static constexpr int kHpMax = 10;      // 大量の敵に囲まれるのでHPを増やした

	void Initialize(KamataEngine::Model* model);
	void Reset();
	// target: いちばん近い敵の位置（いなければ nullptr）。オート射撃はこの方向を狙う
	void Update(KamataEngine::Input* input, const KamataEngine::Vector3* target = nullptr);
	void Draw(const KamataEngine::Camera& camera);

	// 被弾処理。HPが0になったら true を返す
	bool TakeDamage();
	bool IsInvincible() const { return invincible_ > 0; }
	int GetHp() const { return hp_; }
	const KamataEngine::Vector3& GetPosition() const { return worldTransform_.translation_; }
	std::array<Bullet, kBulletMax>& GetBullets() { return bullets_; }
	// このフレームに撃ったか（効果音用）
	bool HasFired() const { return firedThisFrame_; }
	bool HasBursted() const { return burstThisFrame_; }

private:
	void Shoot();
	// 魔法の3方向ショット（貫通あり）
	void Shoot3();
	// 魔法使いの全方位バースト（周囲360度に貫通弾を放つ）
	void Burst();

	// 魔法使いの見た目（帽子と杖。モデルはキューブのままなので組み合わせで表現）
	KamataEngine::WorldTransform hat_;
	KamataEngine::WorldTransform staff_;
	bool autoFire_ = true;       // true: SPACEを押さなくても自動で撃つ
	int burstTimer_ = 0;         // 次のバーストまでのフレーム
	bool firedThisFrame_ = false;
	bool burstThisFrame_ = false;

	KamataEngine::Model* model_ = nullptr; // 所有しない
	KamataEngine::WorldTransform worldTransform_;
	float aimAngle_ = 0.0f; // 0 = +Z方向、ラジアン
	int shotCooldown_ = 0;
	int invincible_ = 0; // 被弾後の無敵フレーム
	int hp_ = kHpMax;
	std::array<Bullet, kBulletMax> bullets_;
};
