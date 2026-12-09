#pragma once
#include "KamataEngine.h"
#include"worldTransformUpdate.h"

// 敵の種類
enum class EnemyType {
	Normal,   // 雑魚：まっすぐ寄ってくる
	Shooter,  // 射撃：距離を取って撃つ（従来の撃つ敵）
	Fast,     // コウモリ：速くてジグザグに飛ぶ。HPは低い
	Tank,     // ゴーレム：遅いけどとても硬い。押されにくい
	Dasher,   // 突進：止まって溜めてから一気に突っ込んでくる
	Bomber,   // 自爆：近くまで来ると点滅して爆発する
	Splitter, // スライム：倒すと小さいスライム3匹に分かれる
	Spreader, // 3方向撃ち：遠くから3方向に弾を撃つ
	Count,
};

// 敵：フィールドの縁に出現 → 一定距離までプレイヤーに近づく → 一定間隔で撃つ
class Enemy {
public:
	static constexpr int kTypeCount = static_cast<int>(EnemyType::Count);

	void Initialize(KamataEngine::Model* model);
	// shooter=false: 雑魚（プレイヤーに密着して殴ってくる）/ true: 従来どおり距離を取って撃つ敵
	// void Spawn(float x, float z, bool shooter = false, int hp = 10); // 旧
	// elite=true: エリート（大きくて硬い。倒すと宝箱を落とす）
	void Spawn(float x, float z, bool shooter = false, int hp = 10, bool elite = false);
	// 種類を指定して出す（child=true は分裂後の小さいスライム）
	void SpawnType(EnemyType type, float x, float z, int hp, bool elite = false, bool child = false);
	// 戻り値が true のフレームで弾を撃つ
	bool Update(const KamataEngine::Vector3& playerPosition);
	void Draw(const KamataEngine::Camera& camera);

	bool IsAlive() const { return alive_; }
	void Kill() { alive_ = false; }
	// ダメージを与える。倒れたら true
	bool TakeDamage(int damage);
	// 貫通弾が連続フレームで同じ敵に当たり続けないための短い無敵
	bool CanBeHit() const { return hitCooldown_ == 0; }
	bool IsShooter() const { return shooter_; }
	const KamataEngine::Vector3& GetPosition() const { return worldTransform_.translation_; }

	bool IsElite() const { return elite_; }
	bool IsChild() const { return child_; }
	EnemyType GetType() const { return type_; }
	// 当たり判定の半径（通常0.5、エリートは大きい）
	// float GetRadius() const { return elite_ ? 1.0f : 0.5f; } // 旧：2種類だけ
	float GetRadius() const;
	// 被弾時に後ろへ押し戻す（エリートは押されにくい）
	void Knockback(float dx, float dz);
	// 氷の槍などで動きを遅くする
	void Slow(int frames);
	// 被弾時の白い点滅とエリート用のテクスチャ
	void SetTextures(uint32_t flashTexture, uint32_t eliteTexture);
	// 種類ごとの見た目（全部の敵で共通なので static）
	static void SetTypeTexture(EnemyType type, uint32_t texture);

	// このフレームに起きたこと（GameScene が効果音や爆発に使う）
	bool HasExploded() const { return exploded_; } // 自爆した
	bool HasDashed() const { return dashed_; }     // 突進を始めた

private:
	// 種類ごとの特殊な動き。動かしたら true（false なら従来の「寄ってくる」動き）
	bool UpdateTypeMove(float dx, float dz, float len);

	KamataEngine::Model* model_ = nullptr; // 所有しない
	KamataEngine::WorldTransform worldTransform_;
	int shotTimer_ = 0;
	int hp_ = 1;
	int hitCooldown_ = 0;
	float stopDist_ = 1.0f; // 雑魚がプレイヤーの手前で止まる距離（密集して重ならないようにばらす）
	float speed_ = 0.1f;
	bool shooter_ = false;
	bool alive_ = false;

	bool elite_ = false;
	int flashTimer_ = 0; // 被弾して白く光っている残りフレーム
	float knockX_ = 0.0f;
	float knockZ_ = 0.0f;
	bool hasTextures_ = false;
	uint32_t flashTexture_ = 0;
	uint32_t eliteTexture_ = 0;

	// 種類ごとの状態
	EnemyType type_ = EnemyType::Normal;
	bool child_ = false;
	int age_ = 0;
	int state_ = 0;      // 突進：0=近づく 1=溜め 2=突進 3=休み
	int stateTimer_ = 0;
	float dirX_ = 0.0f;  // 突進の向き
	float dirZ_ = 0.0f;
	int fuse_ = 0;       // 自爆までの残りフレーム
	int slowTimer_ = 0;  // 遅くなっている残りフレーム
	bool exploded_ = false;
	bool dashed_ = false;

	static uint32_t sTypeTexture_[kTypeCount];
	static bool sHasTypeTexture_[kTypeCount];
};
