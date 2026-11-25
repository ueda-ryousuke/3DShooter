#include "GameScene.h"
#include "Field.h"
#include "worldTransformUpdate.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

GameScene::~GameScene() {
	delete model_;
	delete floorModel_;
	delete playerModel_;
	delete enemyModel_;
	delete enemyBulletModel_;
	delete hpModel_;
}

void GameScene::Initialize() {
	input_ = Input::GetInstance();

	// 効果音とBGM（Resources フォルダに wav を置く）
	audio_ = Audio::GetInstance();
	shotSE_ = audio_->LoadWave("shot.wav");
	burstSE_ = audio_->LoadWave("burst.wav");
	hitSE_ = audio_->LoadWave("hit.wav");
	killSE_ = audio_->LoadWave("kill.wav");
	damageSE_ = audio_->LoadWave("damage.wav");
	bgm_ = audio_->LoadWave("bgm.wav");
	audio_->PlayWave(bgm_, true, 0.35f);
	floorTexture_ = TextureManager::Load("uvChecker.png");
	// 仮モデル(Resources/cube/cube.obj など、手持ちのモデル名に置き換えてOK)
	model_ = Model::CreateFromOBJ("cube", true);
	// 用途ごとに別のモデルを作る（床だけテクスチャを変えても他に影響しない）
	floorModel_ = Model::CreateFromOBJ("cube", true);
	playerModel_ = Model::CreateFromOBJ("cube", true);
	enemyModel_ = Model::CreateFromOBJ("cube", true);
	enemyBulletModel_ = Model::CreateFromOBJ("cube", true);
	hpModel_ = Model::CreateFromOBJ("cube", true);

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

	damageText_.Initialize(model_);
	player_.Initialize(playerModel_);
	for (Enemy& e : enemies_) {
		e.Initialize(enemyModel_);
	}
	for (Bullet& b : enemyBullets_) {
		b.Initialize(enemyBulletModel_, 0.4f);
	}
	Reset();
}

void GameScene::Reset() {
	player_.Reset();
	spawnTimer_ = 0;
	score_ = 0;
	damageText_.Reset();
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
		// 12体に1体は従来どおり撃ってくる（HP高め）、残りは密着してくる雑魚
		bool shooter = (rand() % 12 == 0);
		e.Spawn(x, z, shooter, shooter ? 45 : 10);
		return;
	}
}

void GameScene::PlaySE(uint32_t handle, float volume) { audio_->PlayWave(handle, false, volume); }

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
	damageText_.Update();
	if (hitSECooldown_ > 0) {
		hitSECooldown_--;
	}
	if (killSECooldown_ > 0) {
		killSECooldown_--;
	}

	// オート射撃：いちばん近い敵を探して、その方向へ撃たせる
	const Vector3* target = nullptr;
	float nearest = 1.0e9f;
	for (Enemy& e : enemies_) {
		if (!e.IsAlive()) {
			continue;
		}
		float tx = e.GetPosition().x - player_.GetPosition().x;
		float tz = e.GetPosition().z - player_.GetPosition().z;
		float d2 = tx * tx + tz * tz;
		if (d2 < nearest) {
			nearest = d2;
			target = &e.GetPosition();
		}
	}

	// 【移動】【攻撃】は Player::Update の中
	player_.Update(input_, target);
	if (player_.HasFired() && (shotSECount_++ % 2) == 0) {
		PlaySE(shotSE_, 0.25f);
	}
	if (player_.HasBursted()) {
		PlaySE(burstSE_, 0.6f);
	}

	// ---- 【目的】敵の攻撃を避けながら、射撃して敵を倒す ----
	// 敵（出現 → 一定距離まで近づく → 撃つ。自機の弾に当たると倒れる）
	// 大量の敵：15フレームごとに3体ずつ湧く
	if (++spawnTimer_ >= 15) {
		spawnTimer_ = 0;
		for (int i = 0; i < 3; i++) {
			SpawnEnemy();
		}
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
				if (!e.CanBeHit()) {
					continue; // 直前に当たったばかりの敵は少しだけスルー（貫通弾の連続ヒット防止）
				}
				b.OnHit(); // 貫通が残っていれば弾は消えずに飛び続ける
				// ダメージ（10%でクリティカル3倍）と数字演出
				int damage = 10 + rand() % 10;
				bool critical = (rand() % 10 == 0);
				if (critical) {
					damage *= 3;
				}
				damageText_.Add(e.GetPosition(), damage, critical);
				if (e.TakeDamage(damage)) {
					score_++;
					if (killSECooldown_ == 0) {
						PlaySE(killSE_, 0.4f);
						killSECooldown_ = 3;
					}
					break;
				}
				if (hitSECooldown_ == 0) {
					PlaySE(hitSE_, 0.3f);
					hitSECooldown_ = 3;
				}
			}
		}

		// 雑魚との接触ダメージ（密着されるとHPが減る）
		if (e.IsAlive() && !e.IsShooter() && !player_.IsInvincible()) {
			float cx = e.GetPosition().x - player_.GetPosition().x;
			float cz = e.GetPosition().z - player_.GetPosition().z;
			if (cx * cx + cz * cz < 1.4f) {
				PlaySE(damageSE_, 0.6f);
				if (player_.TakeDamage()) {
					Reset();
					return;
				}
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
			PlaySE(damageSE_, 0.6f);
			if (player_.TakeDamage()) {
				Reset();
				return;
			}
		}
	}
}

void GameScene::Draw() {
	Model::PreDraw();

	// model_->Draw(floor_, camera_);
	floorModel_->Draw(floor_, camera_, floorTexture_);
	for (int i = 0; i < player_.GetHp(); i++) {
		hpModel_->Draw(hpMarks_[i], camera_);
	}

	player_.Draw(camera_);
	for (Bullet& b : enemyBullets_) {
		b.Draw(camera_);
	}
	for (Enemy& e : enemies_) {
		e.Draw(camera_);
	}
	// ダメージ数字は最後（手前）に描く
	damageText_.Draw(camera_);

	Model::PostDraw();
}