#pragma once
#include "Bullet.h"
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
	static constexpr int kEnemyMax = 8;
	static constexpr int kEnemyBulletMax = 48;

	void Reset();
	void SpawnEnemy();
	void EnemyShoot(const Enemy& enemy);

	KamataEngine::Input* input_ = nullptr;
	KamataEngine::Model* model_ = nullptr; // 全オブジェクトで共有する仮モデル
	KamataEngine::Camera camera_;

	KamataEngine::WorldTransform floor_;
	KamataEngine::WorldTransform hpMarks_[Player::kHpMax]; // 画面上部のHP表示(キューブ)

	Player player_;
	std::array<Enemy, kEnemyMax> enemies_;
	std::array<Bullet, kEnemyBulletMax> enemyBullets_;

	int spawnTimer_ = 0;
	int score_ = 0;
};
