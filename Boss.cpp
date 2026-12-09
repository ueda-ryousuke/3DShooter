#include "Boss.h"
#include "TexturedCube.h"
#include "worldTransformUpdate.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

void Boss::Initialize(Model* model, uint32_t texture, uint32_t flashTexture) {
	model_ = model;
	texture_ = texture;
	flashTexture_ = flashTexture;
	body_.Initialize();
	body_.scale_ = {1.8f, 1.8f, 1.8f};
	crown_.Initialize();
	crown_.scale_ = {1.0f, 0.5f, 1.0f};
	alive_ = false;
}

void Boss::Spawn(const Vector3& position, int hp) {
	position_ = position;
	hp_ = hp;
	maxHp_ = hp;
	// state_ = State::Chase; // 旧：いきなり追いかけてきた
	// timer_ = 120;
	state_ = State::Intro; // 空から落ちてくる登場演出
	timer_ = 70;
	flashTimer_ = 0;
	spin_ = 0.0f;
	alive_ = true;
	enraged_ = false;
	spiralAngle_ = 0.0f;
	height_ = 18.0f;
}

void Boss::SetArena(float minX, float maxX, float minZ, float maxZ) {
	minX_ = minX;
	maxX_ = maxX;
	minZ_ = minZ;
	maxZ_ = maxZ;
}

bool Boss::TakeDamage(int damage) {
	hp_ -= damage;
	flashTimer_ = 3;
	if (hp_ <= 0) {
		hp_ = 0;
		alive_ = false;
		return true;
	}
	return false;
}

void Boss::NextState() {
	// switch (rand() % 3) { // 旧：突進・全方位弾・召喚の3種類
	// switch (rand() % 6) {
	switch (rand() % 7) {
	case 0:
		state_ = State::ChargeReady;
		timer_ = 45;
		break;
	case 1:
		state_ = State::Radial;
		timer_ = 20;
		count_ = 3;
		break;
	case 2:
		state_ = State::Summon;
		timer_ = 40;
		break;
	case 3:
		state_ = State::Spiral;
		timer_ = enraged_ ? 180 : 140;
		break;
	case 4:
		state_ = State::Meteor;
		timer_ = 100;
		break;
	case 5:
		state_ = State::Jump;
		timer_ = 50;
		break;
	default:
		state_ = State::WallCall;
		timer_ = 130;
		break;
	}
	// 怒ると次の行動までの溜めが短い
	if (enraged_ && state_ == State::ChargeReady) {
		timer_ = 30;
	}
}

Boss::Action Boss::Update(const Vector3& playerPosition) {
	if (!alive_) {
		return Action::None;
	}
	Action action = Action::None;
	if (flashTimer_ > 0) {
		flashTimer_--;
	}

	float dx = playerPosition.x - position_.x;
	float dz = playerPosition.z - position_.z;
	float len = std::sqrtf(dx * dx + dz * dz);

	// HPが半分を切ったら怒る（1回だけ）
	if (!enraged_ && hp_ * 2 < maxHp_ && state_ != State::Jump && state_ != State::Intro) {
		enraged_ = true;
		state_ = State::Chase;
		timer_ = 60;
		action = Action::Enrage;
	}

	switch (state_) {
	case State::Chase:
		if (len > 0.1f) {
			// position_.x += dx / len * 0.05f; // 旧：速さは一定
			// position_.z += dz / len * 0.05f;
			float chaseSpeed = enraged_ ? 0.08f : 0.05f;
			position_.x += dx / len * chaseSpeed;
			position_.z += dz / len * chaseSpeed;
		}
		if (--timer_ <= 0) {
			NextState();
		}
		break;
	case State::ChargeReady:
		// 溜め終わったら、その時点のプレイヤーの方向へ突進
		if (--timer_ <= 0) {
			if (len > 0.1f) {
				dirX_ = dx / len;
				dirZ_ = dz / len;
			}
			state_ = State::Charge;
			timer_ = 35;
			action = Action::ChargeStart;
		}
		break;
	case State::Charge:
		// position_.x += dirX_ * 0.45f; // 旧
		// position_.z += dirZ_ * 0.45f;
		position_.x += dirX_ * (enraged_ ? 0.6f : 0.45f);
		position_.z += dirZ_ * (enraged_ ? 0.6f : 0.45f);
		if (--timer_ <= 0) {
			state_ = State::Chase;
			// timer_ = 100;
			timer_ = enraged_ ? 50 : 100;
		}
		break;
	case State::Radial:
		if (--timer_ <= 0) {
			action = Action::Radial;
			timer_ = 25;
			if (--count_ <= 0) {
				state_ = State::Chase;
				timer_ = 90;
			}
		}
		break;
	case State::Summon:
		if (timer_ == 30) {
			action = Action::Summon;
		}
		if (--timer_ <= 0) {
			state_ = State::Chase;
			timer_ = 90;
		}
		break;
	case State::Spiral:
		// その場で回りながら弾をばらまく（怒ると間隔が短い）
		spiralAngle_ += enraged_ ? 0.23f : 0.17f;
		if (timer_ % (enraged_ ? 4 : 6) == 0) {
			action = Action::Spiral;
		}
		if (--timer_ <= 0) {
			state_ = State::Chase;
			timer_ = enraged_ ? 60 : 90;
		}
		break;
	case State::Meteor:
		// 3回に分けて隕石を呼ぶ
		if (timer_ == 90 || timer_ == 60 || timer_ == 30) {
			action = Action::Meteor;
		}
		if (--timer_ <= 0) {
			state_ = State::Chase;
			timer_ = enraged_ ? 60 : 90;
		}
		break;
	case State::Intro: {
		// 空からドスンと落ちてくる（加速しながら）
		float t = 1.0f - static_cast<float>(timer_) / 70.0f;
		height_ = 18.0f * (1.0f - t * t);
		if (--timer_ <= 0) {
			height_ = 0.0f;
			action = Action::Shockwave; // 着地の衝撃波
			state_ = State::Chase;
			timer_ = 60;
		}
		break;
	}
	case State::WallCall:
		// 止まってぐるぐる回り、壁に一斉射撃をさせる
		spin_ += 0.25f;
		if (timer_ == 125) {
			action = Action::WallBarrage;
		}
		if (--timer_ <= 0) {
			state_ = State::Chase;
			timer_ = enraged_ ? 40 : 70;
		}
		break;
	case State::Jump: {
		// 跳び始め：プレイヤーのいる場所を着地点にする
		if (timer_ == 50) {
			jumpFromX_ = position_.x;
			jumpFromZ_ = position_.z;
			jumpToX_ = playerPosition.x;
			jumpToZ_ = playerPosition.z;
		}
		float t = 1.0f - static_cast<float>(timer_) / 50.0f; // 0 → 1
		position_.x = jumpFromX_ + (jumpToX_ - jumpFromX_) * t;
		position_.z = jumpFromZ_ + (jumpToZ_ - jumpFromZ_) * t;
		height_ = std::sinf(t * 3.1415927f) * 8.0f;
		if (--timer_ <= 0) {
			height_ = 0.0f;
			action = Action::Shockwave; // 着地
			state_ = State::Chase;
			timer_ = enraged_ ? 50 : 80;
		}
		break;
	}
	}

	// 闘技場の中にとどめる
	float r = GetRadius();
	if (position_.x > maxX_ - r) {
		position_.x = maxX_ - r;
	}
	if (position_.x < minX_ + r) {
		position_.x = minX_ + r;
	}
	if (position_.z > maxZ_ - r) {
		position_.z = maxZ_ - r;
	}
	if (position_.z < minZ_ + r) {
		position_.z = minZ_ + r;
	}

	// 見た目：突進中は高速回転、溜め中は震える
	spin_ += (state_ == State::Charge) ? 0.35f : 0.02f;
	Vector3 drawPos = position_;
	drawPos.y += height_; // 跳んでいるときは上に
	if (state_ == State::Spiral) {
		spin_ += 0.3f; // 回転弾幕中はぐるぐる回る
	}
	if (state_ == State::ChargeReady) {
		drawPos.x += (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.3f;
		drawPos.z += (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.3f;
	}
	body_.translation_ = drawPos;
	body_.rotation_.y = spin_;
	float bodyScale = enraged_ ? 2.2f : 1.8f; // 怒ると少し大きくなる
	body_.scale_ = {bodyScale, bodyScale, bodyScale};
	WorldTransformUpdate(body_);
	crown_.translation_ = {drawPos.x, drawPos.y + 2.2f, drawPos.z};
	crown_.rotation_.y = -spin_;
	WorldTransformUpdate(crown_);
	return action;
}

void Boss::Draw(const Camera& camera) {
	if (!alive_) {
		return;
	}
	TexturedCube::Draw(body_, camera, flashTimer_ > 0 ? flashTexture_ : texture_);
	TexturedCube::Draw(crown_, camera, texture_);
}
