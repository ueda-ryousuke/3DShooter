#pragma once
#include "KamataEngine.h"
#include"worldTransformUpdate.h"
// 敵：フィールドの縁に出現 → 一定距離までプレイヤーに近づく → 一定間隔で撃つ
class Enemy {
public:
	void Initialize(KamataEngine::Model* model);
	// shooter=false: 雑魚（プレイヤーに密着して殴ってくる）/ true: 従来どおり距離を取って撃つ敵
	void Spawn(float x, float z, bool shooter = false, int hp = 10);
	// 戻り値が true のフレームで弾を撃つ
	bool Update(const KamataEngine::Vector3& playerPosition);
	void Draw(const KamataEngine::Camera& camera);

	bool IsAlive() const { return alive_; }
	void Kill() { alive_ = false; }
	// ダメージを与える。倒れたら true
	bool TakeDamage(int damage);
	// 貫通弾が連続フレームで同じ敵に当たり続けないための短い無敵
	bool CanBeHit() const { return hitCooldown_ == 0; }
	bool IsShooter() const { return shooter_; }
	const KamataEngine::Vector3& GetPosition() const { return worldTransform_.translation_; }

private:
	KamataEngine::Model* model_ = nullptr; // 所有しない
	KamataEngine::WorldTransform worldTransform_;
	int shotTimer_ = 0;
	int hp_ = 1;
	int hitCooldown_ = 0;
	float stopDist_ = 1.0f; // 雑魚がプレイヤーの手前で止まる距離（密集して重ならないようにばらす）
	float speed_ = 0.1f;
	bool shooter_ = false;
	bool alive_ = false;
};
