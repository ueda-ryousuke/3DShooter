#pragma once
#include "Bullet.h"
#include "DamageText.h"
#include "Enemy.h"
#include "KamataEngine.h"
#include "Player.h"
#include <array>

// ゲーム全体の管理：カメラ・床・HP表示、敵の出現、当たり判定
class GameScene {
public:
	~GameScene();
	void Initialize();
	void Update();
	void Draw();

private:
	static constexpr int kEnemyMax = 160; // 大量の敵（無双用）
	static constexpr int kEnemyBulletMax = 96;

	void Reset();
	void SpawnEnemy();
	void EnemyShoot(const Enemy& enemy);
	// 効果音を鳴らす（鳴らしすぎ防止のため間隔を空けるものがある）
	void PlaySE(uint32_t handle, float volume);

	KamataEngine::Input* input_ = nullptr;
	KamataEngine::Audio* audio_ = nullptr;

	// モデルは用途ごとに分ける（テクスチャをそれぞれ別に設定できる）
	KamataEngine::Model* floorModel_ = nullptr;       // 床
	KamataEngine::Model* playerModel_ = nullptr;      // 自機（帽子・杖・自機の弾も）
	KamataEngine::Model* enemyModel_ = nullptr;       // 敵
	KamataEngine::Model* enemyBulletModel_ = nullptr; // 敵の弾
	KamataEngine::Model* hpModel_ = nullptr;          // HP表示

	uint32_t floorTexture_ = 0; // 床のテクスチャ

	uint32_t shotSE_ = 0;
	uint32_t burstSE_ = 0;
	uint32_t hitSE_ = 0;
	uint32_t killSE_ = 0;
	uint32_t damageSE_ = 0;
	uint32_t bgm_ = 0;
	int shotSECount_ = 0;
	int hitSECooldown_ = 0;
	int killSECooldown_ = 0;

	DamageText damageText_;
	KamataEngine::Model* model_ = nullptr; // 全オブジェクトで共有する仮モデル（ダメージ数字用に残している）
	KamataEngine::Camera camera_;

	KamataEngine::WorldTransform floor_;
	KamataEngine::WorldTransform hpMarks_[Player::kHpMax]; // 画面上部のHP表示(キューブ)

	Player player_;
	std::array<Enemy, kEnemyMax> enemies_;
	std::array<Bullet, kEnemyBulletMax> enemyBullets_;

	int spawnTimer_ = 0;
	int score_ = 0;
};