#include "Bullet.h"
#include "worldTransformUpdate.h"

using namespace KamataEngine;

void Bullet::Initialize(Model* model, float scale) {
	model_ = model;
	worldTransform_.Initialize();
	worldTransform_.scale_ = {scale, scale, scale};
	active_ = false;
}

void Bullet::Fire(const Vector3& position, float vx, float vz, int life) {
	worldTransform_.translation_ = position;
	vx_ = vx;
	vz_ = vz;
	life_ = life;
	active_ = true;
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
		model_->Draw(worldTransform_, camera);
	}
}