#include "Weapons.h"
#include "TexturedCube.h"
#include "Boss.h"
#include "worldTransformUpdate.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

namespace {
const float kTwoPi = 6.2831853f;

// 守護オーブ（Lv1〜5）
const int kOrbCount[Skill::kLevelMax] = {2, 3, 3, 4, 5};
const int kOrbDamage[Skill::kLevelMax] = {8, 10, 12, 14, 16};

// 落雷（Lv1〜5）
const int kThunderInterval[Skill::kLevelMax] = {90, 80, 70, 60, 50};
const int kThunderStrikes[Skill::kLevelMax] = {1, 1, 2, 2, 3};
const int kThunderDamage[Skill::kLevelMax] = {25, 30, 35, 40, 50};
const float kThunderRange = 20.0f; // プレイヤーからこの距離以内の敵に落ちる

// 炎の魔法陣（Lv1〜5）
const int kZoneInterval[Skill::kLevelMax] = {180, 160, 140, 120, 100};
const float kZoneRadius[Skill::kLevelMax] = {2.0f, 2.3f, 2.6f, 3.0f, 3.5f};
const int kZoneDamage[Skill::kLevelMax] = {6, 7, 8, 10, 12};
const int kZoneLife = 180;

// 氷の槍（Lv1〜5）
const int kLanceInterval[Skill::kLevelMax] = {100, 90, 80, 70, 60};
const int kLanceCount[Skill::kLevelMax] = {1, 1, 2, 2, 3};
const int kLanceDamage[Skill::kLevelMax] = {20, 25, 30, 35, 45};

// ブーメラン（Lv1〜5）
const int kBoomerangInterval[Skill::kLevelMax] = {120, 110, 100, 90, 80};
const int kBoomerangCount[Skill::kLevelMax] = {1, 1, 2, 2, 3};
const int kBoomerangDamage[Skill::kLevelMax] = {15, 18, 22, 26, 30};

int MaxInt(int a, int b) { return a > b ? a : b; }
} // namespace

void Weapons::Initialize(Model* model) {
	model_ = model;
	orbTexture_ = TexturedCube::Load("orb.png");
	thunderTexture_ = TexturedCube::Load("thunder.png");
	zoneTexture_ = TexturedCube::Load("zone.png");
	iceTexture_ = TexturedCube::Load("ice.png");
	boomerangTexture_ = TexturedCube::Load("boomerang.png");
	for (Lance& l : lances_) {
		l.wt.Initialize();
	}
	for (Boomerang& b : boomerangs_) {
		b.wt.Initialize();
	}
	for (WorldTransform& wt : orbs_) {
		wt.Initialize();
	}
	for (Bolt& b : bolts_) {
		b.flash.Initialize();
		b.beam.Initialize();
	}
	for (Zone& z : zones_) {
		z.wt.Initialize();
	}
	aura_.Initialize();
	hits_.reserve(256);
	candidates_.reserve(256);
	Reset();
}

void Weapons::Reset() {
	hits_.clear();
	orbCount_ = 0;
	orbitAngle_ = 0.0f;
	orbitTick_ = 0;
	thunderTimer_ = 60;
	zoneTimer_ = 60;
	auraActive_ = false;
	auraTick_ = 0;
	for (Bolt& b : bolts_) {
		b.life = 0;
	}
	for (Zone& z : zones_) {
		z.life = 0;
	}
	for (Lance& l : lances_) {
		l.life = 0;
	}
	for (Boomerang& b : boomerangs_) {
		b.active = false;
	}
	lanceTimer_ = 60;
	boomerangTimer_ = 60;
}

// void Weapons::AddHit(Enemy* enemy, Boss* boss, int baseDamage, float damageRate) { // 旧
void Weapons::AddHit(Enemy* enemy, Boss* boss, int baseDamage, float damageRate, int slow) {
	Hit hit;
	hit.slow = slow;
	hit.enemy = enemy;
	hit.boss = boss;
	hit.critical = (rand() % 10 == 0);
	hit.damage = static_cast<int>(static_cast<float>(baseDamage) * damageRate);
	if (hit.critical) {
		hit.damage *= 2;
	}
	hits_.push_back(hit);
}

void Weapons::Update(const Player& player, Enemy* enemies, int enemyCount, Boss* boss) {
	hits_.clear();
	thundered_ = false;
	lanceFired_ = false;
	boomerangThrown_ = false;
	zonePlaced_ = false;
	UpdateOrbit(player, enemies, enemyCount, boss);
	UpdateThunder(player, enemies, enemyCount, boss);
	AnimateBolts();
	UpdateZone(player, enemies, enemyCount, boss);
	UpdateIceLance(player, enemies, enemyCount, boss);
	UpdateBoomerang(player, enemies, enemyCount, boss);
}

// ---- 守護オーブ：自分の周りを回り、触れた敵にダメージ ----
void Weapons::UpdateOrbit(const Player& player, Enemy* enemies, int enemyCount, Boss* boss) {
	orbCount_ = 0;
	int lv = player.GetSkillLevel(SkillId::Orbit);
	if (lv == 0) {
		return;
	}
	bool ex = player.IsEvolved(SkillId::Orbit); // 進化：星環
	int count = ex ? 8 : kOrbCount[lv - 1];
	int damage = ex ? 22 : kOrbDamage[lv - 1];
	float radius = ex ? 3.4f : 2.6f;
	float speed = ex ? 0.1f : 0.05f + 0.006f * static_cast<float>(lv);
	float size = ex ? 0.6f : 0.45f;

	const Vector3& p = player.GetPosition();
	orbitAngle_ += speed;
	for (int i = 0; i < count; i++) {
		float a = orbitAngle_ + kTwoPi * static_cast<float>(i) / static_cast<float>(count);
		WorldTransform& wt = orbs_[i];
		wt.translation_ = {p.x + std::sinf(a) * radius, 0.3f, p.z + std::cosf(a) * radius};
		wt.scale_ = {size, size, size};
		wt.rotation_.y = a * 2.0f;
		WorldTransformUpdate(wt);
	}
	orbCount_ = count;

	// 毎フレーム当てると強すぎるので、一定間隔でまとめて判定
	if (--orbitTick_ > 0) {
		return;
	}
	orbitTick_ = 10;
	float rate = player.GetDamageRate();
	for (int e = 0; e < enemyCount; e++) {
		if (!enemies[e].IsAlive()) {
			continue;
		}
		const Vector3& ep = enemies[e].GetPosition();
		float r = size + enemies[e].GetRadius();
		for (int i = 0; i < count; i++) {
			float dx = ep.x - orbs_[i].translation_.x;
			float dz = ep.z - orbs_[i].translation_.z;
			if (dx * dx + dz * dz < r * r) {
				AddHit(&enemies[e], nullptr, damage, rate);
				break; // 1体に1回まで
			}
		}
	}
	if (boss && boss->IsAlive()) {
		float r = size + boss->GetRadius();
		for (int i = 0; i < count; i++) {
			float dx = boss->GetPosition().x - orbs_[i].translation_.x;
			float dz = boss->GetPosition().z - orbs_[i].translation_.z;
			if (dx * dx + dz * dz < r * r) {
				AddHit(nullptr, boss, damage, rate);
				break;
			}
		}
	}
}

// ---- 落雷：一定間隔で近くの敵にランダムに雷 ----
// 雷の演出（だんだん細く消える）
void Weapons::AnimateBolts() {
	for (Bolt& b : bolts_) {
		if (b.life <= 0) {
			continue;
		}
		b.life--;
		float t = static_cast<float>(b.life) / 12.0f;
		float s = (b.big ? 2.5f : 1.3f) * (0.4f + 0.6f * t);
		b.flash.translation_ = {b.position.x, 2.0f, b.position.z};
		b.flash.scale_ = {s, 0.1f, s};
		b.flash.rotation_.y += 0.3f;
		WorldTransformUpdate(b.flash);
		// 画面の上から落ちてくる線（真上から見ているので、+Z側から伸ばして「落ちてきた」ように見せる）
		b.beam.translation_ = {b.position.x + (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.3f, 2.1f, b.position.z + 8.0f};
		b.beam.scale_ = {0.18f * t + 0.05f, 0.05f, 8.0f};
		WorldTransformUpdate(b.beam);
	}
}

void Weapons::UpdateThunder(const Player& player, Enemy* enemies, int enemyCount, Boss* boss) {
	int lv = player.GetSkillLevel(SkillId::Thunder);
	if (lv == 0) {
		return;
	}
	if (--thunderTimer_ > 0) {
		return;
	}
	bool ex = player.IsEvolved(SkillId::Thunder); // 進化：天雷（範囲ダメージ）
	int interval = ex ? 40 : kThunderInterval[lv - 1];
	int strikes = ex ? 5 : kThunderStrikes[lv - 1];
	int damage = ex ? 60 : kThunderDamage[lv - 1];
	float splash = ex ? 2.5f : 0.0f;
	thunderTimer_ = MaxInt(10, static_cast<int>(static_cast<float>(interval) * player.GetCooldownRate()));
	float rate = player.GetDamageRate();

	// 範囲内の敵を候補にする（-1 はボス）
	const Vector3& p = player.GetPosition();
	candidates_.clear();
	for (int e = 0; e < enemyCount; e++) {
		if (!enemies[e].IsAlive()) {
			continue;
		}
		float dx = enemies[e].GetPosition().x - p.x;
		float dz = enemies[e].GetPosition().z - p.z;
		if (dx * dx + dz * dz < kThunderRange * kThunderRange) {
			candidates_.push_back(e);
		}
	}
	if (boss && boss->IsAlive()) {
		candidates_.push_back(-1);
	}
	if (candidates_.empty()) {
		thunderTimer_ = 10; // 敵がいなければ少し待ってもう一度
		return;
	}

	for (int s = 0; s < strikes; s++) {
		int idx = candidates_[rand() % candidates_.size()];
		Vector3 target{};
		if (idx < 0) {
			target = boss->GetPosition();
			AddHit(nullptr, boss, damage, rate);
		} else {
			target = enemies[idx].GetPosition();
			AddHit(&enemies[idx], nullptr, damage, rate);
		}
		// 進化後は周りもまとめて焼く
		if (splash > 0.0f) {
			for (int e = 0; e < enemyCount; e++) {
				if (e == idx || !enemies[e].IsAlive()) {
					continue;
				}
				float dx = enemies[e].GetPosition().x - target.x;
				float dz = enemies[e].GetPosition().z - target.z;
				if (dx * dx + dz * dz < splash * splash) {
					AddHit(&enemies[e], nullptr, damage / 2, rate);
				}
			}
		}
		SpawnBolt(target, ex);
	}
	thundered_ = true;
}

void Weapons::SpawnBolt(const Vector3& position, bool big) {
	for (Bolt& b : bolts_) {
		if (b.life > 0) {
			continue;
		}
		b.position = position;
		b.life = 12;
		b.big = big;
		return;
	}
}

// ---- 炎の魔法陣：足元にダメージ床を置く（進化後は自分の周りに常に出る）----
void Weapons::UpdateZone(const Player& player, Enemy* enemies, int enemyCount, Boss* boss) {
	float rate = player.GetDamageRate();
	const Vector3& p = player.GetPosition();

	// 置いた魔法陣
	for (Zone& z : zones_) {
		if (z.life <= 0) {
			continue;
		}
		z.life--;
		z.wt.rotation_.y += 0.02f;
		// 消える直前は縮む
		float s = z.radius * (z.life < 20 ? static_cast<float>(z.life) / 20.0f : 1.0f);
		z.wt.scale_ = {s, 0.05f, s};
		WorldTransformUpdate(z.wt);
		if (--z.tick <= 0) {
			z.tick = 15;
			HitArea(z.position, z.radius, z.damage, rate, enemies, enemyCount, boss);
		}
	}

	auraActive_ = false;
	int lv = player.GetSkillLevel(SkillId::Zone);
	if (lv == 0) {
		return;
	}
	if (player.IsEvolved(SkillId::Zone)) {
		// 進化：煉獄の衣（自分の周りに常に炎）
		const float r = 4.5f;
		auraActive_ = true;
		aura_.translation_ = {p.x, -1.2f, p.z};
		aura_.scale_ = {r, 0.05f, r};
		aura_.rotation_.y += 0.03f;
		WorldTransformUpdate(aura_);
		if (--auraTick_ <= 0) {
			auraTick_ = 12;
			HitArea(p, r, 18, rate, enemies, enemyCount, boss);
		}
		return;
	}

	if (--zoneTimer_ > 0) {
		return;
	}
	zoneTimer_ = MaxInt(20, static_cast<int>(static_cast<float>(kZoneInterval[lv - 1]) * player.GetCooldownRate()));
	for (Zone& z : zones_) {
		if (z.life > 0) {
			continue;
		}
		z.position = p;
		z.radius = kZoneRadius[lv - 1];
		z.damage = kZoneDamage[lv - 1];
		z.life = kZoneLife;
		z.tick = 0;
		z.wt.translation_ = {p.x, -1.2f, p.z};
		z.wt.scale_ = {z.radius, 0.05f, z.radius};
		WorldTransformUpdate(z.wt);
		zonePlaced_ = true;
		break;
	}
}

void Weapons::HitArea(const Vector3& center, float half, int damage, float damageRate, Enemy* enemies, int enemyCount, Boss* boss) {
	for (int e = 0; e < enemyCount; e++) {
		if (!enemies[e].IsAlive()) {
			continue;
		}
		float r = half + enemies[e].GetRadius();
		float dx = std::fabsf(enemies[e].GetPosition().x - center.x);
		float dz = std::fabsf(enemies[e].GetPosition().z - center.z);
		if (dx < r && dz < r) {
			AddHit(&enemies[e], nullptr, damage, damageRate);
		}
	}
	if (boss && boss->IsAlive()) {
		float r = half + boss->GetRadius();
		float dx = std::fabsf(boss->GetPosition().x - center.x);
		float dz = std::fabsf(boss->GetPosition().z - center.z);
		if (dx < r && dz < r) {
			AddHit(nullptr, boss, damage, damageRate);
		}
	}
}

// ---- 氷の槍：近くの敵に向かって飛ぶ貫通の槍。当たった敵は遅くなる ----
void Weapons::UpdateIceLance(const Player& player, Enemy* enemies, int enemyCount, Boss* boss) {
	float rate = player.GetDamageRate();
	// 飛んでいる槍
	for (Lance& l : lances_) {
		if (l.life <= 0) {
			continue;
		}
		l.life--;
		l.position.x += l.vx;
		l.position.z += l.vz;
		l.wt.translation_ = {l.position.x, 0.5f, l.position.z};
		l.wt.rotation_.y = std::atan2f(l.vx, l.vz);
		l.wt.scale_ = l.big ? Vector3{0.45f, 0.15f, 1.8f} : Vector3{0.22f, 0.1f, 1.1f};
		WorldTransformUpdate(l.wt);
		float hitR = l.big ? 1.0f : 0.6f;
		for (int e = 0; e < enemyCount; e++) {
			if (!enemies[e].IsAlive() || l.hitCount >= kLanceHitMax) {
				continue;
			}
			bool already = false;
			for (int h = 0; h < l.hitCount; h++) {
				if (l.hitList[h] == &enemies[e]) {
					already = true;
					break;
				}
			}
			if (already) {
				continue;
			}
			float dx = enemies[e].GetPosition().x - l.position.x;
			float dz = enemies[e].GetPosition().z - l.position.z;
			float r = hitR + enemies[e].GetRadius();
			if (dx * dx + dz * dz < r * r) {
				AddHit(&enemies[e], nullptr, l.damage, rate, l.slow);
				l.hitList[l.hitCount++] = &enemies[e];
			}
		}
		if (boss && boss->IsAlive() && !l.hitBoss) {
			float dx = boss->GetPosition().x - l.position.x;
			float dz = boss->GetPosition().z - l.position.z;
			float r = hitR + boss->GetRadius();
			if (dx * dx + dz * dz < r * r) {
				AddHit(nullptr, boss, l.damage, rate);
				l.hitBoss = true;
			}
		}
	}

	int lv = player.GetSkillLevel(SkillId::IceLance);
	if (lv == 0 || --lanceTimer_ > 0) {
		return;
	}
	bool ex = player.IsEvolved(SkillId::IceLance); // 進化：氷河の槍（太くて本数が多い、長く遅くする）
	int count = ex ? 5 : kLanceCount[lv - 1];
	int damage = ex ? 55 : kLanceDamage[lv - 1];
	int interval = ex ? 45 : kLanceInterval[lv - 1];
	lanceTimer_ = MaxInt(10, static_cast<int>(static_cast<float>(interval) * player.GetCooldownRate()));

	// 近くの敵を狙う（いなければランダムな方向）
	const Vector3& p = player.GetPosition();
	candidates_.clear();
	for (int e = 0; e < enemyCount; e++) {
		if (!enemies[e].IsAlive()) {
			continue;
		}
		float dx = enemies[e].GetPosition().x - p.x;
		float dz = enemies[e].GetPosition().z - p.z;
		if (dx * dx + dz * dz < 18.0f * 18.0f) {
			candidates_.push_back(e);
		}
	}
	for (int k = 0; k < count; k++) {
		float angle = static_cast<float>(rand() % 628) / 100.0f;
		if (boss && boss->IsAlive() && k == 0) {
			angle = std::atan2f(boss->GetPosition().x - p.x, boss->GetPosition().z - p.z);
		} else if (!candidates_.empty()) {
			const Vector3& t = enemies[candidates_[rand() % candidates_.size()]].GetPosition();
			angle = std::atan2f(t.x - p.x, t.z - p.z);
		}
		for (Lance& l : lances_) {
			if (l.life > 0) {
				continue;
			}
			l.position = p;
			l.vx = std::sinf(angle) * 0.7f;
			l.vz = std::cosf(angle) * 0.7f;
			l.life = 40;
			l.damage = damage;
			l.slow = ex ? 120 : 60;
			l.big = ex;
			l.hitCount = 0;
			l.hitBoss = false;
			l.wt.translation_ = {p.x, 0.5f, p.z};
			l.wt.scale_ = {0.0f, 0.0f, 0.0f};
			WorldTransformUpdate(l.wt);
			lanceFired_ = true;
			break;
		}
	}
}

// ---- ブーメラン：向いている方向へ飛んで、プレイヤーのところへ戻ってくる ----
void Weapons::UpdateBoomerang(const Player& player, Enemy* enemies, int enemyCount, Boss* boss) {
	float rate = player.GetDamageRate();
	const Vector3& p = player.GetPosition();
	for (Boomerang& b : boomerangs_) {
		if (!b.active) {
			continue;
		}
		b.age++;
		if (b.age >= b.duration) {
			b.active = false;
			continue;
		}
		// 行って戻る（sin で 0 → 最大 → 0）
		float t = static_cast<float>(b.age) / static_cast<float>(b.duration);
		float dist = b.range * std::sinf(3.1415927f * t);
		b.wt.translation_ = {p.x + std::sinf(b.angle) * dist, 0.4f, p.z + std::cosf(b.angle) * dist};
		b.wt.scale_ = {b.size, 0.1f, b.size};
		b.wt.rotation_.y += 0.5f;
		WorldTransformUpdate(b.wt);
		if (--b.tick > 0) {
			continue;
		}
		b.tick = 8;
		const Vector3& bp = b.wt.translation_;
		for (int e = 0; e < enemyCount; e++) {
			if (!enemies[e].IsAlive()) {
				continue;
			}
			float dx = enemies[e].GetPosition().x - bp.x;
			float dz = enemies[e].GetPosition().z - bp.z;
			float r = b.size + 0.3f + enemies[e].GetRadius();
			if (dx * dx + dz * dz < r * r) {
				AddHit(&enemies[e], nullptr, b.damage, rate);
			}
		}
		if (boss && boss->IsAlive()) {
			float dx = boss->GetPosition().x - bp.x;
			float dz = boss->GetPosition().z - bp.z;
			float r = b.size + 0.3f + boss->GetRadius();
			if (dx * dx + dz * dz < r * r) {
				AddHit(nullptr, boss, b.damage, rate);
			}
		}
	}

	int lv = player.GetSkillLevel(SkillId::Boomerang);
	if (lv == 0 || --boomerangTimer_ > 0) {
		return;
	}
	bool ex = player.IsEvolved(SkillId::Boomerang); // 進化：双月輪（大きな刃が全方向に4つ）
	int count = ex ? 4 : kBoomerangCount[lv - 1];
	int interval = ex ? 70 : kBoomerangInterval[lv - 1];
	boomerangTimer_ = MaxInt(20, static_cast<int>(static_cast<float>(interval) * player.GetCooldownRate()));
	for (int k = 0; k < count; k++) {
		// 通常は向いている方向に扇状、進化後は全方向
		float angle = ex ? player.GetAimAngle() + kTwoPi * static_cast<float>(k) / static_cast<float>(count)
		                 : player.GetAimAngle() + (static_cast<float>(k) - static_cast<float>(count - 1) * 0.5f) * 0.5f;
		for (Boomerang& b : boomerangs_) {
			if (b.active) {
				continue;
			}
			b.active = true;
			b.angle = angle;
			b.range = ex ? 13.0f : 10.0f;
			b.size = ex ? 0.9f : 0.55f;
			b.damage = ex ? 45 : kBoomerangDamage[lv - 1];
			b.age = 0;
			b.duration = 70;
			b.tick = 0;
			b.wt.translation_ = {p.x, 0.4f, p.z};
			b.wt.scale_ = {0.0f, 0.0f, 0.0f};
			WorldTransformUpdate(b.wt);
			boomerangThrown_ = true;
			break;
		}
	}
}

void Weapons::DrawGround(const Camera& camera) {
	for (Zone& z : zones_) {
		if (z.life > 0) {
			TexturedCube::Draw(z.wt, camera, zoneTexture_);
		}
	}
	if (auraActive_) {
		TexturedCube::Draw(aura_, camera, zoneTexture_);
	}
}

void Weapons::Draw(const Camera& camera) {
	for (Lance& l : lances_) {
		if (l.life > 0) {
			TexturedCube::Draw(l.wt, camera, iceTexture_);
		}
	}
	for (Boomerang& b : boomerangs_) {
		if (b.active) {
			TexturedCube::Draw(b.wt, camera, boomerangTexture_);
		}
	}
	for (int i = 0; i < orbCount_; i++) {
		TexturedCube::Draw(orbs_[i], camera, orbTexture_);
	}
	for (Bolt& b : bolts_) {
		if (b.life > 0) {
			TexturedCube::Draw(b.beam, camera, thunderTexture_);
			TexturedCube::Draw(b.flash, camera, thunderTexture_);
		}
	}
}
