#include "Bullet.h"
#include "TexturedCube.h"
#include "worldTransformUpdate.h"

using namespace KamataEngine;

void Bullet::Initialize(Model* model, float scale) {
	model_ = model;
	worldTransform_.Initialize();
	worldTransform_.scale_ = {scale, scale, scale};
	active_ = false;
}

void Bullet::Fire(const Vector3& position, float vx, float vz, int life, int pierce) {
	worldTransform_.translation_ = position;
	vx_ = vx;
	vz_ = vz;
	life_ = life;
	pierce_ = pierce;
	active_ = true;
}

bool Bullet::OnHit() {
	if (pierce_ > 0) {
		pierce_--;
		return false;
	}
	active_ = false;
	return true;
}

void Bullet::Update() {
	if (!active_) {
		return;
	}
	worldTransform_.translation_.x += vx_;
	worldTransform_.translation_.z += vz_;
	if (--life_ <= 0) {
		active_ = false;
		return;
	}
	WorldTransformUpdate(worldTransform_);
}

void Bullet::Draw(const Camera& camera) {
	if (active_) {
		// model_->Draw(worldTransform_, camera); // 旧：モデルのまま
		if (hasTexture_) {
			TexturedCube::Draw(worldTransform_, camera, texture_);
		} else {
			model_->Draw(worldTransform_, camera);
		}
	}
}