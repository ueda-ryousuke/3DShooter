#include "Enemy.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

void Enemy::Initialize(Model* model) {
	model_ = model;
	worldTransform_.Initialize();
	alive_ = false;
}

void Enemy::Spawn(float x, float z) {
	worldTransform_.translation_ = {x, 0.0f, z};
	shotTimer_ = 60 + rand() % 60;
	alive_ = true;
}

bool Enemy::Update(const Vector3& playerPosition) {
	if (!alive_) {
		return false;
	}


	float dx = playerPosition.x - worldTransform_.translation_.x;
	float dz = playerPosition.z - worldTransform_.translation_.z;
	float len = std::sqrtf(dx * dx + dz * dz);
	if (len > 8.0f) {
		worldTransform_.translation_.x += dx / len * 0.08f;
		worldTransform_.translation_.z += dz / len * 0.08f;
	}
	WorldTransformUpdate(worldTransform_);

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