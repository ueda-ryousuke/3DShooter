#include "Enemy.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

void Enemy::Initialize(Model* model) {
	model_ = model;
	worldTransform_.Initialize();
	alive_ = false;
}

void Enemy::Spawn(float x, float z, bool shooter, int hp) {
	worldTransform_.translation_ = {x, 0.0f, z};
	shotTimer_ = 60 + rand() % 60;
	shooter_ = shooter;
	hp_ = hp;
	hitCooldown_ = 0;
	stopDist_ = 0.8f + (rand() % 100) / 100.0f * 1.2f;
	speed_ = 0.09f + (rand() % 100) / 100.0f * 0.07f;
	// 雑魚は小さく、撃つ敵は従来の大きさ
	float s = shooter ? 1.0f : 0.6f;
	worldTransform_.scale_ = {s, s, s};
	alive_ = true;
}

bool Enemy::TakeDamage(int damage) {
	hp_ -= damage;
	if (hp_ <= 0) {
		alive_ = false;
		return true;
	}
	hitCooldown_ = 3;
	return false;
}

bool Enemy::Update(const Vector3& playerPosition) {
	if (!alive_) {
		return false;
	}


	float dx = playerPosition.x - worldTransform_.translation_.x;
	float dz = playerPosition.z - worldTransform_.translation_.z;
	float len = std::sqrtf(dx * dx + dz * dz);
	if (hitCooldown_ > 0) {
		hitCooldown_--;
	}
	// 撃つ敵は従来どおり8m手前で止まる。雑魚は密着する
	float stopDist = shooter_ ? 8.0f : stopDist_;
	float speed = shooter_ ? 0.08f : speed_;
	if (len > stopDist) {
		worldTransform_.translation_.x += dx / len * speed;
		worldTransform_.translation_.z += dz / len * speed;
	}
	WorldTransformUpdate(worldTransform_);

	if (!shooter_) {
		return false; // 雑魚は撃たない
	}
	if (--shotTimer_ <= 0) {
		shotTimer_ = 120;
		return true;
	}
	return false;
}

void Enemy::Draw(const Camera& camera) {
	if (alive_) {
		model_->Draw(worldTransform_, camera);
	}
}