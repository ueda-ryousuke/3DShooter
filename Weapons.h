#pragma once
#include "Enemy.h"
#include "KamataEngine.h"
#include "Player.h"
#include <vector>

class Boss;

// 弾以外の魔法スキル：守護オーブ・落雷・炎の魔法陣
// 当たった敵は hits_ に入れるだけで、ダメージ処理（数字・経験値など）は GameScene がまとめて行う
class Weapons {
public:
	struct Hit {
		Enemy* enemy = nullptr; // 敵に当たったとき
		Boss* boss = nullptr;   // ボスに当たったとき
		int damage = 0;
		bool critical = false;
		int slow = 0; // 当たった敵を遅くするフレーム数（氷の槍）
	};

	void Initialize(KamataEngine::Model* model);
	void Reset();
	void Update(const Player& player, Enemy* enemies, int enemyCount, Boss* boss);
	// 床に置く魔法陣（キャラより先に描く）
	void DrawGround(const KamataEngine::Camera& camera);
	// オーブと雷
	void Draw(const KamataEngine::Camera& camera);

	const std::vector<Hit>& GetHits() const { return hits_; }
	// このフレームに雷が落ちたか（効果音用）
	bool HasThundered() const { return thundered_; }
	bool HasFiredLance() const { return lanceFired_; }        // 氷の槍を撃った
	bool HasThrownBoomerang() const { return boomerangThrown_; } // ブーメランを投げた
	bool HasPlacedZone() const { return zonePlaced_; }        // 魔法陣を置いた

private:
	static constexpr int kOrbMax = 8;
	static constexpr int kBoltMax = 16;
	static constexpr int kZoneMax = 8;
	static constexpr int kLanceMax = 16;
	static constexpr int kLanceHitMax = 24;
	static constexpr int kBoomerangMax = 6;

	struct Bolt {
		KamataEngine::WorldTransform flash; // 落ちた場所の光
		KamataEngine::WorldTransform beam;  // 画面の上から落ちてくる線
		KamataEngine::Vector3 position{};
		int life = 0;
		bool big = false;
	};
	// 氷の槍
	struct Lance {
		KamataEngine::WorldTransform wt;
		KamataEngine::Vector3 position{};
		float vx = 0.0f;
		float vz = 0.0f;
		int life = 0;
		int damage = 0;
		int slow = 0;
		bool big = false;
		Enemy* hitList[kLanceHitMax] = {}; // 1本の槍は同じ敵に1回だけ当たる
		int hitCount = 0;
		bool hitBoss = false;
	};
	// ブーメラン
	struct Boomerang {
		KamataEngine::WorldTransform wt;
		float angle = 0.0f; // 飛んでいく向き
		float range = 10.0f;
		float size = 0.5f;
		int damage = 0;
		int age = 0;
		int duration = 70;
		int tick = 0;
		bool active = false;
	};
	struct Zone {
		KamataEngine::WorldTransform wt;
		KamataEngine::Vector3 position{};
		float radius = 2.0f;
		int damage = 0;
		int life = 0;
		int tick = 0;
	};

	// void AddHit(Enemy* enemy, Boss* boss, int baseDamage, float damageRate); // 旧
	void AddHit(Enemy* enemy, Boss* boss, int baseDamage, float damageRate, int slow = 0);
	void UpdateIceLance(const Player& player, Enemy* enemies, int enemyCount, Boss* boss);
	void UpdateBoomerang(const Player& player, Enemy* enemies, int enemyCount, Boss* boss);
	void UpdateOrbit(const Player& player, Enemy* enemies, int enemyCount, Boss* boss);
	void UpdateThunder(const Player& player, Enemy* enemies, int enemyCount, Boss* boss);
	void UpdateZone(const Player& player, Enemy* enemies, int enemyCount, Boss* boss);
	// 四角い範囲（中心 center、半分の幅 half）に入っている敵・ボスにダメージ
	void HitArea(const KamataEngine::Vector3& center, float half, int damage, float damageRate, Enemy* enemies, int enemyCount, Boss* boss);
	void SpawnBolt(const KamataEngine::Vector3& position, bool big);
	void AnimateBolts();

	KamataEngine::Model* model_ = nullptr; // 所有しない
	uint32_t orbTexture_ = 0;
	uint32_t thunderTexture_ = 0;
	uint32_t zoneTexture_ = 0;
	uint32_t iceTexture_ = 0;
	uint32_t boomerangTexture_ = 0;

	std::vector<Hit> hits_;
	std::vector<int> candidates_; // 雷の対象候補（作業用）
	bool thundered_ = false;
	bool lanceFired_ = false;
	bool boomerangThrown_ = false;
	bool zonePlaced_ = false;

	// 氷の槍
	Lance lances_[kLanceMax];
	int lanceTimer_ = 60;
	// ブーメラン
	Boomerang boomerangs_[kBoomerangMax];
	int boomerangTimer_ = 60;

	// 守護オーブ
	KamataEngine::WorldTransform orbs_[kOrbMax];
	int orbCount_ = 0;
	float orbitAngle_ = 0.0f;
	int orbitTick_ = 0;

	// 落雷
	Bolt bolts_[kBoltMax];
	int thunderTimer_ = 60;

	// 炎の魔法陣（進化前は置く、進化後は自分の周りに常に出る）
	Zone zones_[kZoneMax];
	int zoneTimer_ = 60;
	KamataEngine::WorldTransform aura_;
	bool auraActive_ = false;
	int auraTick_ = 0;
};
