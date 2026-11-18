#include "GameScene.h"
#include "Field.h"
#include "worldTransformUpdate.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

GameScene::~GameScene() { delete model_; }

void GameScene::Initialize() {
	input_ = Input::GetInstance();

	// 仮モデル(Resources/cube/cube.obj など、手持ちのモデル名に置き換えてOK)
	model_ = Model::CreateFromOBJ("cube", true);

	// 【視点】フィールド全体を上空から見下ろす視点（画面の上 = +Z、右 = +X）
	camera_.Initialize();
	camera_.translation_ = {0.0f, 40.0f, 0.0f};
	camera_.rotation_ = {1.5707963f, 0.0f, 0.0f};
	camera_.UpdateMatrix();

	// 床（薄く伸ばしたキューブ）
	floor_.Initialize();
	floor_.translation_ = {0.0f, -1.5f, 0.0f};
	floor_.scale_ = {Field::kHalfX + 2.0f, 0.2f, Field::kHalfZ + 2.0f};
	WorldTransformUpdate(floor_);

	// HP表示
	for (int i = 0; i < Player::kHpMax; i++) {
		hpMarks_[i].Initialize();
		hpMarks_[i].translation_ = {-Field::kHalfX + i * 1.5f, 0.0f, Field::kHalfZ + 1.5f};
		hpMarks_[i].scale_ = {0.5f, 0.5f, 0.5f};
		WorldTransformUpdate(hpMarks_[i]);
	}

	player_.Initialize(model_);
	for (Enemy& e : enemies_) {
		e.Initialize(model_);
	}
	for (Bullet& b : enemyBullets_) {
		b.Initialize(model_, 0.4f);
	}
	Reset();
}

void GameScene::Reset() {
	player_.Reset();
	spawnTimer_ = 0;
	score_ = 0;
	for (Enemy& e : enemies_) {
		e.Kill();
	}
	for (Bullet& b : enemyBullets_) {
		b.Deactivate();
	}
}

void GameScene::SpawnEnemy() {
	for (Enemy& e : enemies_) {
		if (e.IsAlive()) {
			continue;
		}
		// フィールドの縁のランダムな位置に出現
		float x, z;
		if (rand() % 2) {
			x = (rand() % 2 ? -1.0f : 1.0f) * Field::kHalfX;
			z = float(rand() % int(Field::kHalfZ * 2 + 1)) - Field::kHalfZ;
		} else {
			z = (rand() % 2 ? -1.0f : 1.0f) * Field::kHalfZ;
			x = float(rand() % int(Field::kHalfX * 2 + 1)) - Field::kHalfX;
		}
		e.Spawn(x, z);
		return;
	}
}

// 敵がプレイヤーの現在位置へ向けて撃つ（弾は自機の弾より遅いので避けられる）
void GameScene::EnemyShoot(const Enemy& enemy) {
	for (Bullet& b : enemyBullets_) {
		if (b.IsActive()) {
			continue;
		}
		float dx = player_.GetPosition().x - enemy.GetPosition().x;
		float dz = player_.GetPosition().z - enemy.GetPosition().z;
		float len = std::sqrtf(dx * dx + dz * dz);
		if (len < 0.001f) {
			return;
		}
		const float speed = 0.25f;
		b.Fire(enemy.GetPosition(), dx / len * speed, dz / len * speed, 300);
		return;
	}
}

void GameScene::Update() {
	// 【移動】【攻撃】は Player::Update の中
	player_.Update(input_);

	// ---- 【目的】敵の攻撃を避けながら、射撃して敵を倒す ----
	// 敵（出現 → 一定距離まで近づく → 撃つ。自機の弾に当たると倒れる）
	if (++spawnTimer_ >= 90) {
		spawnTimer_ = 0;
		SpawnEnemy();
	}
	for (Enemy& e : enemies_) {
		if (!e.IsAlive()) {
			continue;
		}
		if (e.Update(player_.GetPosition())) {
			EnemyShoot(e);
		}

		// 自機の弾との当たり判定
		for (Bullet& b : player_.GetBullets()) {
			if (!b.IsActive()) {
				continue;
			}
			float bx = b.GetPosition().x - e.GetPosition().x;
			float bz = b.GetPosition().z - e.GetPosition().z;
			if (bx * bx + bz * bz < 1.0f) {
				b.Deactivate();
				e.Kill();
				score_++;
				break;
			}
		}
	}

	// ---- 敵の弾（当たるとHP減少、HP0で最初からやり直し）----
	for (Bullet& b : enemyBullets_) {
		b.Update();
		if (!b.IsActive()) {
			continue;
		}
		float px = b.GetPosition().x - player_.GetPosition().x;
		float pz = b.GetPosition().z - player_.GetPosition().z;
		if (!player_.IsInvincible() && px * px + pz * pz < 0.8f) {
			b.Deactivate();
			if (player_.TakeDamage()) {
				Reset();
				return;
			}
		}
	}
}

void GameScene::Draw() {
	Model::PreDraw();

	model_->Draw(floor_, camera_);
	for (int i = 0; i < player_.GetHp(); i++) {
		model_->Draw(hpMarks_[i], camera_);
	}

	player_.Draw(camera_);
	for (Bullet& b : enemyBullets_) {
		b.Draw(camera_);
	}
	for (Enemy& e : enemies_) {
		e.Draw(camera_);
	}

	Model::PostDraw();
}