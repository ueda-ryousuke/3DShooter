#include "Player.h"
#include "Field.h"
#include "worldTransformUpdate.h"
#include <cmath>

using namespace KamataEngine;

void Player::Initialize(Model* model) {
	model_ = model;
	worldTransform_.Initialize();
	// 魔法使い：体を縦長に、帽子(細長いキューブ)を頭に、杖(細い棒)を前に
	worldTransform_.scale_ = {0.7f, 0.9f, 0.7f};
	hat_.Initialize();
	hat_.scale_ = {0.45f, 0.8f, 0.45f};
	staff_.Initialize();
	staff_.scale_ = {0.1f, 0.1f, 1.1f};
	for (Bullet& b : bullets_) {
		b.Initialize(model_, 0.3f);
	}
	Reset();
}

void Player::Reset() {
	worldTransform_.translation_ = {0.0f, 0.0f, 0.0f};
	aimAngle_ = 0.0f;
	shotCooldown_ = 0;
	burstTimer_ = 120;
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

// 魔法の3方向ショット（貫通あり）。1回で3発ぶん弾を使う
void Player::Shoot3() {
	const float speed = 0.9f;
	const float spread = 0.2f;
	for (int k = -1; k <= 1; k++) {
		for (Bullet& b : bullets_) {
			if (b.IsActive()) {
				continue;
			}
			float a = aimAngle_ + spread * k;
			b.Fire(worldTransform_.translation_, std::sinf(a) * speed, std::cosf(a) * speed, 60, 1);
			break;
		}
	}
}

void Player::Burst() {
	const int kCount = 24;
	const float speed = 0.55f;
	for (int i = 0; i < kCount; i++) {
		for (Bullet& b : bullets_) {
			if (b.IsActive()) {
				continue;
			}
			float a = 6.2831853f * i / kCount;
			b.Fire(worldTransform_.translation_, std::sinf(a) * speed, std::cosf(a) * speed, 45, 4);
			break;
		}
	}
}

bool Player::TakeDamage() {
	invincible_ = 60;
	return --hp_ <= 0;
}

void Player::Update(Input* input, const Vector3* target) {
	firedThisFrame_ = false;
	burstThisFrame_ = false;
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
	// オート射撃：いちばん近い敵の方向へ自動で向く（敵がいなければ Q/E で向けた方向のまま）
	if (target) {
		aimAngle_ = std::atan2f(target->x - pos.x, target->z - pos.z);
	}
	worldTransform_.rotation_.y = aimAngle_;

	if (shotCooldown_ > 0) {
		shotCooldown_--;
	}
	if ((autoFire_ || input->PushKey(DIK_SPACE)) && shotCooldown_ == 0) {
		Shoot3();
		firedThisFrame_ = true;
		shotCooldown_ = 6;
	}
	// 一定間隔で全方位バースト（無双感の演出）
	if (--burstTimer_ <= 0) {
		Burst();
		burstThisFrame_ = true;
		burstTimer_ = 150;
	}
	if (invincible_ > 0) {
		invincible_--;
	}

	for (Bullet& b : bullets_) {
		b.Update();
	}
	WorldTransformUpdate(worldTransform_);

	// 帽子は頭の上、杖は向いている方向の少し前に置く
	hat_.translation_ = {pos.x, pos.y + 1.2f, pos.z};
	WorldTransformUpdate(hat_);
	staff_.translation_ = {pos.x + std::sinf(aimAngle_) * 1.1f, pos.y + 0.2f, pos.z + std::cosf(aimAngle_) * 1.1f};
	staff_.rotation_.y = aimAngle_;
	WorldTransformUpdate(staff_);
}

void Player::Draw(const Camera& camera) {
	// 被弾後の無敵中は自機を点滅させる
	if (invincible_ == 0 || (invincible_ / 5) % 2 == 0) {
		model_->Draw(worldTransform_, camera);
		model_->Draw(hat_, camera);
		model_->Draw(staff_, camera);
	}
	for (Bullet& b : bullets_) {
		b.Draw(camera);
	}
}