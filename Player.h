#pragma once
#include "Bullet.h"
#include "KamataEngine.h"
#include "Skill.h"
#include <array>

// プレイヤー：移動(WASD)・360度射撃(←→で向き回転 / SPACEで発射)・HPを担当
class Player {
public:
	static constexpr int kBulletMax = 256; // 3方向の連射＋全方位バーストで弾が増えるので多めに
	static constexpr int kHpMax = 10;      // 大量の敵に囲まれるのでHPを増やした
	static constexpr int kLevelMax = 10;   // 最大レベル（Lv10で従来の強い攻撃と同じくらいになる）
	// ※ kLevelMax は旧方式（レベル1本で強化）の名残。今はスキル選択制なのでプレイヤーレベルの上限は kPlayerLevelMax
	static constexpr int kPlayerLevelMax = 99; // プレイヤーレベルの上限
	static constexpr int kHpLimit = 20;        // 最大HPの上限（生命の加護で増える。HP表示の数もこれ）

	void Initialize(KamataEngine::Model* model);
	void Reset();
	// target: いちばん近い敵の位置（いなければ nullptr）。オート射撃はこの方向を狙う
	// （お助けモードOFFのときは GameScene からマウスカーソルの位置が渡される）
	void Update(KamataEngine::Input* input, const KamataEngine::Vector3* target = nullptr);
	void Draw(const KamataEngine::Camera& camera);

	// 被弾処理。HPが0になったら true を返す
	bool TakeDamage();
	bool IsInvincible() const { return invincible_ > 0; }
	int GetHp() const { return hp_; }
	const KamataEngine::Vector3& GetPosition() const { return worldTransform_.translation_; }
	std::array<Bullet, kBulletMax>& GetBullets() { return bullets_; }
	// このフレームに撃ったか（効果音用）
	bool HasFired() const { return firedThisFrame_; }
	bool HasBursted() const { return burstThisFrame_; }

	// ---- レベル・経験値 ----
	// 経験値を加える。レベルが上がったら true
	// bool AddExp(int exp); // 旧：上がったかどうかだけ
	// 戻り値：上がったレベルの数（0なら上がっていない。if で使えば従来どおり true/false として使える）
	int AddExp(int exp);
	int GetLevel() const { return level_; }
	int GetExp() const { return exp_; }
	// 次のレベルまでに必要な経験値（最大レベルなら0）
	int GetExpToNext() const;
	// レベルによるダメージの上乗せ
	// （今は「魔法弾」のスキルレベルによる上乗せ）
	int GetDamageBonus() const;

	// ---- スキル（ダダサバ風：レベルアップごとに3択から選んで強化）----
	int GetSkillLevel(SkillId id) const { return skillLevel_[static_cast<int>(id)]; }
	bool IsEvolved(SkillId id) const { return evolved_[static_cast<int>(id)]; }
	// 進化できる状態か（武器が最大レベル＋対応するパッシブを持っていて、まだ進化していない）
	bool CanEvolve(SkillId id) const;
	// 強化できるか（最大レベル未満、または進化できる）
	bool CanUpgrade(SkillId id) const;
	// スキルを1段階強化する（進化できる状態なら進化）
	void UpgradeSkill(SkillId id);

	int GetMaxHp() const;
	void Heal(int amount);
	float GetDamageRate() const;   // 魔力増幅によるダメージ倍率
	float GetCooldownRate() const; // 高速詠唱によるクールタイム倍率（小さいほど速い）
	float GetMoveRate() const;     // 疾風の靴による移動速度倍率

	// ボス戦の闘技場など、移動できる範囲をさらに狭める（解除は ClearMoveLimit）
	void SetMoveLimit(float minX, float maxX, float minZ, float maxZ);
	void ClearMoveLimit() { hasMoveLimit_ = false; }

	// 向いている方向（ブーメランを投げる向き）
	float GetAimAngle() const { return aimAngle_; }
	// 見た目のテクスチャ（体・帽子・杖・自機の弾）
	void SetTextures(uint32_t body, uint32_t hat, uint32_t staff, uint32_t bullet);
	// 直前の TakeDamage を守りの指輪で防いだか（効果音用）
	bool HasEvaded() const { return evaded_; }
	// このフレームに再生の泉で回復したか（効果音用）
	bool HasRegenerated() const { return regenerated_; }

private:
	void Shoot();
	// 魔法の3方向ショット（貫通あり）
	void Shoot3();
	// レベルに応じた本数・貫通回数で扇状に撃つ（Shoot3 をレベル制用に一般化したもの）
	void ShootSpread(int count, int pierce);
	// 魔法使いの全方位バースト（周囲360度に貫通弾を放つ）
	// count: 弾の数（レベルで増える。省略時は従来どおり24発）
	void Burst(int count = 24);

	// 魔法使いの見た目（帽子と杖。モデルはキューブのままなので組み合わせで表現）
	KamataEngine::WorldTransform hat_;
	KamataEngine::WorldTransform staff_;
	bool autoFire_ = true;       // true: SPACEを押さなくても自動で撃つ
	int burstTimer_ = 0;         // 次のバーストまでのフレーム
	bool firedThisFrame_ = false;
	bool burstThisFrame_ = false;

	KamataEngine::Model* model_ = nullptr; // 所有しない
	KamataEngine::WorldTransform worldTransform_;
	float aimAngle_ = 0.0f; // 0 = +Z方向、ラジアン
	int shotCooldown_ = 0;
	int invincible_ = 0; // 被弾後の無敵フレーム
	int hp_ = kHpMax;
	int level_ = 1; // 現在のレベル（1〜kLevelMax）
	int exp_ = 0;   // 今のレベルでたまっている経験値
	std::array<Bullet, kBulletMax> bullets_;

	// スキルごとのレベル（0なら未所持）と、進化済みかどうか
	int skillLevel_[Skill::kCount] = {};
	bool evolved_[Skill::kCount] = {};

	// 追加の移動制限（ボス戦の闘技場）
	bool hasMoveLimit_ = false;
	float limitMinX_ = 0.0f;
	float limitMaxX_ = 0.0f;
	float limitMinZ_ = 0.0f;
	float limitMaxZ_ = 0.0f;

	float expFraction_ = 0.0f; // 知恵の書で増えた経験値の端数
	int regenTimer_ = 0;       // 再生の泉の回復までのフレーム
	bool evaded_ = false;
	bool regenerated_ = false;
	bool hasTextures_ = false;
	uint32_t bodyTexture_ = 0;
	uint32_t hatTexture_ = 0;
	uint32_t staffTexture_ = 0;
};
