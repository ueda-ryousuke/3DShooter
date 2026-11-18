#include "Player.h"
#include "Field.h"
#include "worldTransformUpdate.h"
#include <cmath>

using namespace KamataEngine;

void Player::Initialize(Model* model) {
	model_ = model;
	worldTransform_.Initialize();
	for (Bullet& b : bullets_) {
		b.Initialize(model_, 0.3f);
	}
	Reset();
}

void Player::Reset() {
	worldTransform_.translation_ = {0.0f, 0.0f, 0.0f};
	aimAngle_ = 0.0f;
	shotCooldown_ = 0;
	invincible_ = 0;
	hp_ = kHpMax;
	for (Bullet& b : bullets_) {
		b.Deactivate();
	}
}

void Player::Shoot() {
	for (Bullet& b : bullets_) {
		if (b.IsActive()) {
			continue;
		}
		const float speed = 0.8f;
		// 360度どの向きにも撃てる
		b.Fire(worldTransform_.translation_, std::sinf(aimAngle_) * speed, std::cosf(aimAngle_) * speed, 90);
		return;
	}
}

bool Player::TakeDamage() {
	invincible_ = 90;
	return --hp_ <= 0;
}

void Player::Update(Input* input) {
	// ---- 【移動】前後・左右の2軸方向に自由に移動（WASD）----
	const float moveSpeed = 0.3f;
	Vector3& pos = worldTransform_.translation_;
	if (input->PushKey(DIK_W)) {
		pos.z += moveSpeed;
	}
	if (input->PushKey(DIK_S)) {
		pos.z -= moveSpeed;
	}
	if (input->PushKey(DIK_D)) {
		pos.x += moveSpeed;
	}
	if (input->PushKey(DIK_A)) {
		pos.x -= moveSpeed;
	}
	if (pos.x > Field::kHalfX) {
		pos.x = Field::kHalfX;
	}
	if (pos.x < -Field::kHalfX) {
		pos.x = -Field::kHalfX;
	}
	if (pos.z > Field::kHalfZ) {
		pos.z = Field::kHalfZ;
	}
	if (pos.z < -Field::kHalfZ) {
		pos.z = -Field::kHalfZ;
	}

	// ---- 【攻撃】プレイヤーの周囲360度に向けて射撃
	const float turnSpeed = 0.08f;
	if (input->PushKey(DIK_Q)) {
		aimAngle_ += turnSpeed;
	}
	if (input->PushKey(DIK_E)) {
		aimAngle_ -= turnSpeed;
	}
	worldTransform_.rotation_.y = aimAngle_;

	if (shotCooldown_ > 0) {
		shotCooldown_--;
	}
	if (input->PushKey(DIK_SPACE) && shotCooldown_ == 0) {
		Shoot();
		shotCooldown_ = 8;
	}
	if (invincible_ > 0) {
		invincible_--;
	}

	for (Bullet& b : bullets_) {
		b.Update();
	}
	WorldTransformUpdate(worldTransform_);
}

void Player::Draw(const Camera& camera) {
	// 被弾後の無敵中は自機を点滅させる
	if (invincible_ == 0 || (invincible_ / 5) % 2 == 0) {
		model_->Draw(worldTransform_, camera);
	}
	for (Bullet& b : bullets_) {
		b.Draw(camera);
	}
}