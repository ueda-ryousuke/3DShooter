#include "Enemy.h"
#include "TexturedCube.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

uint32_t Enemy::sTypeTexture_[Enemy::kTypeCount] = {};
bool Enemy::sHasTypeTexture_[Enemy::kTypeCount] = {};

void Enemy::Initialize(Model* model) {
	model_ = model;
	worldTransform_.Initialize();
	alive_ = false;
}

void Enemy::SetTextures(uint32_t flashTexture, uint32_t eliteTexture) {
	flashTexture_ = flashTexture;
	eliteTexture_ = eliteTexture;
	hasTextures_ = true;
}

void Enemy::SetTypeTexture(EnemyType type, uint32_t texture) {
	sTypeTexture_[static_cast<int>(type)] = texture;
	sHasTypeTexture_[static_cast<int>(type)] = true;
}

// void Enemy::Spawn(float x, float z, bool shooter, int hp) { // 旧
void Enemy::Spawn(float x, float z, bool shooter, int hp, bool elite) {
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
	// エリート：大きくてゆっくり
	elite_ = elite;
	if (elite_) {
		worldTransform_.scale_ = {1.4f, 1.4f, 1.4f};
		speed_ = 0.06f;
		stopDist_ = 1.2f;
	}
	flashTimer_ = 0;
	knockX_ = 0.0f;
	knockZ_ = 0.0f;
	alive_ = true;
	// 種類を使わない呼び方（従来の Spawn）のときは、雑魚か射撃にする
	type_ = shooter ? EnemyType::Shooter : EnemyType::Normal;
	child_ = false;
	age_ = 0;
	state_ = 0;
	stateTimer_ = 0;
	fuse_ = 0;
	slowTimer_ = 0;
	exploded_ = false;
	dashed_ = false;
}

void Enemy::SpawnType(EnemyType type, float x, float z, int hp, bool elite, bool child) {
	bool shooter = (type == EnemyType::Shooter || type == EnemyType::Spreader);
	Spawn(x, z, shooter, hp, elite);
	type_ = type;
	child_ = child;
	float s = worldTransform_.scale_.x;
	switch (type) {
	case EnemyType::Fast:
		s = 0.45f;
		speed_ = 0.17f + (rand() % 100) / 100.0f * 0.05f;
		break;
	case EnemyType::Tank:
		s = 1.1f;
		speed_ = 0.045f;
		stopDist_ = 1.2f;
		break;
	case EnemyType::Dasher:
		s = 0.7f;
		speed_ = 0.08f;
		break;
	case EnemyType::Bomber:
		s = 0.6f;
		speed_ = 0.13f;
		break;
	case EnemyType::Splitter:
		s = child ? 0.4f : 0.85f;
		speed_ = child ? 0.15f : 0.07f;
		break;
	case EnemyType::Spreader:
		s = 1.0f;
		shotTimer_ = 90 + rand() % 60;
		break;
	default:
		break;
	}
	if (elite) {
		s = 1.4f; // エリートは種類に関係なく大きい
	}
	worldTransform_.scale_ = {s, s, s};
}

float Enemy::GetRadius() const {
	if (elite_) {
		return 1.0f;
	}
	switch (type_) {
	case EnemyType::Tank:
		return 0.8f;
	case EnemyType::Fast:
		return 0.35f;
	case EnemyType::Splitter:
		return child_ ? 0.35f : 0.65f;
	default:
		return 0.5f;
	}
}

bool Enemy::TakeDamage(int damage) {
	hp_ -= damage;
	if (hp_ <= 0) {
		alive_ = false;
		return true;
	}
	hitCooldown_ = 3;
	flashTimer_ = 4; // 少しだけ白く光る
	return false;
}

void Enemy::Knockback(float dx, float dz) {
	// float rate = elite_ ? 0.2f : 1.0f; // 旧
	float rate = (elite_ || type_ == EnemyType::Tank) ? 0.2f : 1.0f; // ゴーレムも押されにくい
	if (type_ == EnemyType::Dasher && state_ == 2) {
		rate = 0.0f; // 突進中は止まらない
	}
	knockX_ += dx * rate;
	knockZ_ += dz * rate;
}

void Enemy::Slow(int frames) {
	if (slowTimer_ < frames) {
		slowTimer_ = frames;
	}
}

// 種類ごとの特殊な動き
bool Enemy::UpdateTypeMove(float dx, float dz, float len) {
	Vector3& pos = worldTransform_.translation_;
	float nx = len > 0.001f ? dx / len : 0.0f;
	float nz = len > 0.001f ? dz / len : 0.0f;
	switch (type_) {
	case EnemyType::Fast: {
		// 進む向きに対して横に揺れながら飛ぶ
		float wobble = std::sinf(static_cast<float>(age_) * 0.18f) * 0.9f;
		float mx = nx + (-nz) * wobble;
		float mz = nz + nx * wobble;
		float ml = std::sqrtf(mx * mx + mz * mz);
		if (len > 0.5f && ml > 0.001f) {
			pos.x += mx / ml * speed_;
			pos.z += mz / ml * speed_;
		}
		return true;
	}
	case EnemyType::Dasher:
		switch (state_) {
		case 0: // 近づく
			if (len > 0.5f) {
				pos.x += nx * speed_;
				pos.z += nz * speed_;
			}
			if (len < 8.0f && --stateTimer_ <= 0) {
				state_ = 1;
				stateTimer_ = 40;
			}
			break;
		case 1: // 溜め（点滅して震える）
			flashTimer_ = (stateTimer_ / 4) % 2 == 0 ? 2 : 0;
			pos.x += (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.08f;
			if (--stateTimer_ <= 0) {
				state_ = 2;
				stateTimer_ = 22;
				dirX_ = nx;
				dirZ_ = nz;
				dashed_ = true;
			}
			break;
		case 2: // 突進
			pos.x += dirX_ * 0.55f;
			pos.z += dirZ_ * 0.55f;
			if (--stateTimer_ <= 0) {
				state_ = 3;
				stateTimer_ = 50;
			}
			break;
		default: // 休み
			if (--stateTimer_ <= 0) {
				state_ = 0;
				stateTimer_ = 30;
			}
			break;
		}
		return true;
	case EnemyType::Bomber:
		if (fuse_ > 0) {
			// 点滅して爆発を待つ（だんだん速く点滅）
			flashTimer_ = ((fuse_ / (fuse_ > 20 ? 6 : 3)) % 2 == 0) ? 2 : 0;
			if (--fuse_ <= 0) {
				exploded_ = true;
				alive_ = false;
			}
			return true;
		}
		if (len < 2.2f) {
			fuse_ = 50; // 近くまで来たら点火
			return true;
		}
		return false; // それまでは普通に寄ってくる
	default:
		return false;
	}
}

bool Enemy::Update(const Vector3& playerPosition) {
	exploded_ = false;
	dashed_ = false;
	if (!alive_) {
		return false;
	}
	age_++;


	float dx = playerPosition.x - worldTransform_.translation_.x;
	float dz = playerPosition.z - worldTransform_.translation_.z;
	float len = std::sqrtf(dx * dx + dz * dz);
	if (hitCooldown_ > 0) {
		hitCooldown_--;
	}
	if (flashTimer_ > 0) {
		flashTimer_--;
	}
	Vector3 before = worldTransform_.translation_;
	// 種類ごとの特殊な動き（なければ下の従来の動き）
	bool moved = UpdateTypeMove(dx, dz, len);
	if (!alive_) {
		return false; // 自爆した
	}
	// 撃つ敵は従来どおり8m手前で止まる。雑魚は密着する
	float stopDist = shooter_ ? 8.0f : stopDist_;
	float speed = shooter_ ? 0.08f : speed_;
	if (type_ == EnemyType::Spreader) {
		stopDist = 11.0f; // 3方向撃ちはもっと遠くから
		speed = 0.06f;
	}
	// if (len > stopDist) { // 旧：全員同じ動き
	if (!moved && len > stopDist) {
		worldTransform_.translation_.x += dx / len * speed;
		worldTransform_.translation_.z += dz / len * speed;
	}
	// 氷で遅くなっているときは、動いた量を半分にする
	if (slowTimer_ > 0) {
		slowTimer_--;
		worldTransform_.translation_.x = before.x + (worldTransform_.translation_.x - before.x) * 0.5f;
		worldTransform_.translation_.z = before.z + (worldTransform_.translation_.z - before.z) * 0.5f;
	}
	// ノックバック（だんだん弱まる）
	worldTransform_.translation_.x += knockX_;
	worldTransform_.translation_.z += knockZ_;
	knockX_ *= 0.75f;
	knockZ_ *= 0.75f;
	// 見た目：コウモリは羽ばたくように回る、突進中は回転
	if (type_ == EnemyType::Fast) {
		worldTransform_.rotation_.y = std::sinf(static_cast<float>(age_) * 0.4f) * 0.6f;
	} else if (type_ == EnemyType::Dasher && state_ == 2) {
		worldTransform_.rotation_.y += 0.5f;
	}
	WorldTransformUpdate(worldTransform_);

	if (!shooter_) {
		return false; // 雑魚は撃たない
	}
	if (--shotTimer_ <= 0) {
		shotTimer_ = 120;
		if (type_ == EnemyType::Spreader) {
			shotTimer_ = 150;
		}
		return true;
	}
	return false;
}

void Enemy::Draw(const Camera& camera) {
	if (alive_) {
		// model_->Draw(worldTransform_, camera); // 旧：見た目は1種類
		int t = static_cast<int>(type_);
		if (hasTextures_ && flashTimer_ > 0) {
			TexturedCube::Draw(worldTransform_, camera, flashTexture_); // 被弾中は白く光る
		} else if (hasTextures_ && elite_) {
			TexturedCube::Draw(worldTransform_, camera, eliteTexture_);
		} else if (sHasTypeTexture_[t]) {
			TexturedCube::Draw(worldTransform_, camera, sTypeTexture_[t]); // 種類ごとの見た目
		} else {
			model_->Draw(worldTransform_, camera);
		}
	}
}
