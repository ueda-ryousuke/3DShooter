#include "Player.h"
#include "TexturedCube.h"
#include "Field.h"
#include "worldTransformUpdate.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

namespace {
// ※旧：プレイヤーレベル1本でスキルの強さが決まっていた表（スキル選択制にしたので使っていない。残しておく）
#if 0
// レベルごとのスキルの強さ
struct SkillStatus {
	int shotCount;     // 1回に扇状に撃つ弾の数
	int cooldown;      // 次に撃てるまでのフレーム（小さいほど連射が速い）
	int pierce;        // 弾の貫通回数
	int burstCount;    // 全方位バーストの弾数（0ならまだ使えない）
	int burstInterval; // バーストの間隔（フレーム）
	int damageBonus;   // ダメージの上乗せ
};
const SkillStatus kSkill[Player::kLevelMax] = {
    // 弾数 間隔 貫通 バースト数 バースト間隔 ダメージ+
    {1, 15, 0, 0, 0, 0},     // Lv1 : 単発だけ
    {1, 12, 0, 0, 0, 2},     // Lv2 : 連射が速くなる
    {3, 12, 0, 0, 0, 2},     // Lv3 : 3方向ショット
    {3, 10, 1, 0, 0, 4},     // Lv4 : 貫通1
    {3, 10, 1, 12, 240, 4},  // Lv5 : 全方位バースト解放
    {3, 8, 1, 16, 210, 6},   // Lv6
    {5, 8, 1, 16, 210, 6},   // Lv7 : 5方向ショット
    {5, 7, 2, 20, 180, 8},   // Lv8 : 貫通2
    {5, 6, 2, 24, 150, 10},  // Lv9 : バーストが従来の強さに
    {7, 6, 3, 24, 150, 12},  // Lv10: 7方向・貫通3（従来の攻撃より強い）
};
const SkillStatus& GetSkill(int level) { return kSkill[level - 1]; }
#endif

// ---- スキル選択制の強さの表 ----
// 魔法弾（スキルレベル1〜5、進化後）
struct ShotStatus {
	int count;       // 1回に扇状に撃つ弾の数
	int cooldown;    // 次に撃てるまでのフレーム
	int pierce;      // 貫通回数
	int damageBonus; // ダメージの上乗せ
};
const ShotStatus kShot[Skill::kLevelMax] = {
    {1, 15, 0, 0}, // Lv1: 単発
    {1, 12, 0, 2}, // Lv2: 連射UP
    {3, 12, 0, 2}, // Lv3: 3方向
    {3, 10, 1, 4}, // Lv4: 貫通1
    {5, 8, 2, 6},  // Lv5: 5方向・貫通2
};
const ShotStatus kShotEvolved = {7, 5, 4, 10}; // 進化：アークミサイル（7方向・貫通4）

// 全方位バースト（スキルレベル1〜5）
const int kBurstCount[Skill::kLevelMax] = {12, 16, 20, 24, 28};
const int kBurstInterval[Skill::kLevelMax] = {240, 210, 180, 160, 140};
const int kBurstCountEvolved = 40;    // 進化：スーパーノヴァ
const int kBurstIntervalEvolved = 90;

// 再生の泉：回復までのフレーム（Lv1〜5）
const int kRegenInterval[Skill::kLevelMax] = {1200, 960, 780, 600, 420};

// クールタイムに高速詠唱の倍率をかける（最低2フレーム）
int CooldownFrames(int frames, float rate) {
	int f = static_cast<int>(static_cast<float>(frames) * rate);
	return f < 2 ? 2 : f;
}
} // namespace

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
	level_ = 1;
	exp_ = 0;
	for (Bullet& b : bullets_) {
		b.Deactivate();
	}
	// スキルは魔法弾Lv1だけ持った状態から
	for (int i = 0; i < Skill::kCount; i++) {
		skillLevel_[i] = 0;
		evolved_[i] = false;
	}
	skillLevel_[static_cast<int>(SkillId::Shot)] = 1;
	hasMoveLimit_ = false;
	expFraction_ = 0.0f;
	regenTimer_ = 0;
	evaded_ = false;
	regenerated_ = false;
}

void Player::SetTextures(uint32_t body, uint32_t hat, uint32_t staff, uint32_t bullet) {
	bodyTexture_ = body;
	hatTexture_ = hat;
	staffTexture_ = staff;
	hasTextures_ = true;
	for (Bullet& b : bullets_) {
		b.SetTexture(bullet);
	}
}

// 次のレベルまでに必要な経験値（レベルが上がるほど多く必要）
int Player::GetExpToNext() const {
	// if (level_ >= kLevelMax) { // 旧：Lv10が上限
	if (level_ >= kPlayerLevelMax) {
		return 0;
	}
	return 5 + level_ * 5;
}

// int Player::GetDamageBonus() const { return GetSkill(level_).damageBonus; } // 旧：プレイヤーレベルで決まっていた
int Player::GetDamageBonus() const {
	if (IsEvolved(SkillId::Shot)) {
		return kShotEvolved.damageBonus;
	}
	return kShot[GetSkillLevel(SkillId::Shot) - 1].damageBonus;
}

// bool Player::AddExp(int exp) { // 旧：上がったかどうかだけ返していた
int Player::AddExp(int exp) {
	// if (level_ >= kLevelMax) {
	if (level_ >= kPlayerLevelMax) {
		// return false;
		return 0;
	}
	// exp_ += exp; // 旧：そのまま加算
	// 知恵の書：1レベルにつき経験値+15%（端数はためておく）
	float gained = static_cast<float>(exp) * (1.0f + 0.15f * static_cast<float>(GetSkillLevel(SkillId::Wisdom))) + expFraction_;
	int add = static_cast<int>(gained);
	expFraction_ = gained - static_cast<float>(add);
	exp_ += add;
	// bool levelUp = false;
	int levelUp = 0;
	// 一度に大量に倒したときは複数レベル上がることもある
	// while (level_ < kLevelMax && exp_ >= GetExpToNext()) {
	while (level_ < kPlayerLevelMax && exp_ >= GetExpToNext()) {
		exp_ -= GetExpToNext();
		level_++;
		// levelUp = true;
		levelUp++; // 上がった回数ぶんスキルを選べる
	}
	// if (level_ >= kLevelMax) {
	if (level_ >= kPlayerLevelMax) {
		exp_ = 0;
	}
	return levelUp;
}

// ---- スキル ----
bool Player::CanEvolve(SkillId id) const {
	if (!Skill::IsWeapon(id) || IsEvolved(id) || GetSkillLevel(id) < Skill::kLevelMax) {
		return false;
	}
	SkillId partner = Skill::EvolvePartner(id);
	return partner != SkillId::Count && GetSkillLevel(partner) > 0;
}

bool Player::CanUpgrade(SkillId id) const {
	if (IsEvolved(id)) {
		return false;
	}
	return GetSkillLevel(id) < Skill::kLevelMax || CanEvolve(id);
}

void Player::UpgradeSkill(SkillId id) {
	int i = static_cast<int>(id);
	if (CanEvolve(id)) {
		evolved_[i] = true;
		return;
	}
	if (skillLevel_[i] < Skill::kLevelMax) {
		skillLevel_[i]++;
	}
	// 生命の加護：最大HPが増えたぶん回復もする
	if (id == SkillId::Vitality) {
		Heal(2);
	}
}

int Player::GetMaxHp() const {
	int hp = kHpMax + GetSkillLevel(SkillId::Vitality) * 2;
	return hp > kHpLimit ? kHpLimit : hp;
}

void Player::Heal(int amount) {
	hp_ += amount;
	if (hp_ > GetMaxHp()) {
		hp_ = GetMaxHp();
	}
}

float Player::GetDamageRate() const { return 1.0f + 0.15f * static_cast<float>(GetSkillLevel(SkillId::Power)); }

float Player::GetCooldownRate() const { return 1.0f - 0.08f * static_cast<float>(GetSkillLevel(SkillId::Rapid)); }

float Player::GetMoveRate() const { return 1.0f + 0.08f * static_cast<float>(GetSkillLevel(SkillId::Speed)); }

void Player::SetMoveLimit(float minX, float maxX, float minZ, float maxZ) {
	hasMoveLimit_ = true;
	limitMinX_ = minX;
	limitMaxX_ = maxX;
	limitMinZ_ = minZ;
	limitMaxZ_ = maxZ;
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

// レベルに応じた本数で扇状に撃つ（count=3, pierce=1 なら従来の Shoot3 とほぼ同じ）
void Player::ShootSpread(int count, int pierce) {
	const float speed = 0.9f;
	const float spread = 0.2f;
	for (int k = 0; k < count; k++) {
		for (Bullet& b : bullets_) {
			if (b.IsActive()) {
				continue;
			}
			// 真ん中が狙った方向になるように左右へ広げる
			float a = aimAngle_ + spread * (k - (count - 1) * 0.5f);
			b.Fire(worldTransform_.translation_, std::sinf(a) * speed, std::cosf(a) * speed, 60, pierce);
			break;
		}
	}
}

void Player::Burst(int count) {
	const int kCount = count;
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
	// 守りの指輪：1レベルにつき8%の確率で被弾を無効にする
	evaded_ = false;
	int armorLv = GetSkillLevel(SkillId::Armor);
	if (armorLv > 0 && rand() % 100 < armorLv * 8) {
		evaded_ = true;
		invincible_ = 30;
		return false;
	}
	invincible_ = 60;
	return --hp_ <= 0;
}

void Player::Update(Input* input, const Vector3* target) {
	firedThisFrame_ = false;
	burstThisFrame_ = false;
	// ---- 【移動】前後・左右の2軸方向に自由に移動（WASD）----
	// const float moveSpeed = 0.3f; // 旧：固定
	const float moveSpeed = 0.3f * GetMoveRate(); // 疾風の靴で速くなる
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
	// ボス戦中は闘技場の中から出られない
	if (hasMoveLimit_) {
		if (pos.x > limitMaxX_) {
			pos.x = limitMaxX_;
		}
		if (pos.x < limitMinX_) {
			pos.x = limitMinX_;
		}
		if (pos.z > limitMaxZ_) {
			pos.z = limitMaxZ_;
		}
		if (pos.z < limitMinZ_) {
			pos.z = limitMinZ_;
		}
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
	// （お助けモードOFFのときは target にマウスカーソルの位置が入っている）
	if (target) {
		aimAngle_ = std::atan2f(target->x - pos.x, target->z - pos.z);
	}
	worldTransform_.rotation_.y = aimAngle_;

	if (shotCooldown_ > 0) {
		shotCooldown_--;
	}
	// 今のレベルのスキル
	// const SkillStatus& skill = GetSkill(level_); // 旧：プレイヤーレベル1本で強さが決まっていた
	const ShotStatus& shot = IsEvolved(SkillId::Shot) ? kShotEvolved : kShot[GetSkillLevel(SkillId::Shot) - 1];
	const float cooldownRate = GetCooldownRate();
	if ((autoFire_ || input->PushKey(DIK_SPACE)) && shotCooldown_ == 0) {
		// Shoot3(); // 旧：最初から3方向・貫通（強すぎるのでレベル制に変更）
		// ShootSpread(skill.shotCount, skill.pierce);
		ShootSpread(shot.count, shot.pierce);
		firedThisFrame_ = true;
		// shotCooldown_ = 6; // 旧：固定の連射間隔
		// shotCooldown_ = skill.cooldown;
		shotCooldown_ = CooldownFrames(shot.cooldown, cooldownRate);
	}
	// 一定間隔で全方位バースト（無双感の演出）。Lv5から解放
	// → スキル選択で「全方位バースト」を取ると使えるように変更
	// if (--burstTimer_ <= 0) { // 旧：最初から使えた
	// if (skill.burstCount > 0 && --burstTimer_ <= 0) {
	const int burstLv = GetSkillLevel(SkillId::Burst);
	if (burstLv > 0 && --burstTimer_ <= 0) {
		// Burst(); // 旧：常に24発
		// Burst(skill.burstCount);
		// Burst(kBurstCount[burstLv - 1]);
		bool burstEx = IsEvolved(SkillId::Burst); // 進化：スーパーノヴァ
		Burst(burstEx ? kBurstCountEvolved : kBurstCount[burstLv - 1]);
		burstThisFrame_ = true;
		// burstTimer_ = 150; // 旧：固定の間隔
		// burstTimer_ = skill.burstInterval;
		// burstTimer_ = CooldownFrames(kBurstInterval[burstLv - 1], cooldownRate);
		burstTimer_ = CooldownFrames(burstEx ? kBurstIntervalEvolved : kBurstInterval[burstLv - 1], cooldownRate);
	}
	// 再生の泉：一定時間ごとにHPが1回復
	regenerated_ = false;
	const int regenLv = GetSkillLevel(SkillId::Regen);
	if (regenLv > 0 && hp_ < GetMaxHp()) {
		if (++regenTimer_ >= kRegenInterval[regenLv - 1]) {
			regenTimer_ = 0;
			Heal(1);
			regenerated_ = true;
		}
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
		if (hasTextures_) {
			// 体・帽子・杖それぞれの画像で描く
			TexturedCube::Draw(worldTransform_, camera, bodyTexture_);
			TexturedCube::Draw(hat_, camera, hatTexture_);
			TexturedCube::Draw(staff_, camera, staffTexture_);
		} else {
			model_->Draw(worldTransform_, camera);
			model_->Draw(hat_, camera);
			model_->Draw(staff_, camera);
		}
	}
	for (Bullet& b : bullets_) {
		b.Draw(camera);
	}
}
