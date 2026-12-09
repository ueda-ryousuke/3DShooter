#include "GameScene.h"
#include "Field.h"
#include "Screen.h"
#include "TexturedCube.h"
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
	// テクスチャごとに作ったキューブのモデルを解放
	TexturedCube::Finalize();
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
	// audio_->PlayWave(bgm_, true, 0.35f); // 旧：小さめ
	audio_->PlayWave(bgm_, true, 0.6f); // BGMの音量（0.0〜1.0）
	// floorTexture_ = TextureManager::Load("uvChecker.png"); // 旧：仮の床
	floorTexture_ = TextureManager::Load("floor.png"); // 魔法陣の石畳
	// 追加の効果音
	levelUpSE_ = audio_->LoadWave("levelup.wav");
	selectSE_ = audio_->LoadWave("select.wav");
	cursorSE_ = audio_->LoadWave("cursor.wav");
	thunderSE_ = audio_->LoadWave("thunder.wav");
	iceSE_ = audio_->LoadWave("ice.wav");
	boomerangSE_ = audio_->LoadWave("boomerang.wav");
	zoneSE_ = audio_->LoadWave("zone.wav");
	chestSE_ = audio_->LoadWave("chest.wav");
	healSE_ = audio_->LoadWave("heal.wav");
	bombSE_ = audio_->LoadWave("bomb.wav");
	explodeSE_ = audio_->LoadWave("explode.wav");
	bossAppearSE_ = audio_->LoadWave("boss_appear.wav");
	bossChargeSE_ = audio_->LoadWave("boss_charge.wav");
	bossDefeatSE_ = audio_->LoadWave("boss_defeat.wav");
	enemyShotSE_ = audio_->LoadWave("enemy_shot.wav");
	eliteSE_ = audio_->LoadWave("elite.wav");
	waveSE_ = audio_->LoadWave("wave.wav");
	dashSE_ = audio_->LoadWave("dash.wav");
	gameOverSE_ = audio_->LoadWave("gameover.wav");
	evadeSE_ = audio_->LoadWave("evade.wav");
	// 追加したテクスチャ（Resources の直下に置く）
	texWhite_ = TexturedCube::Load("white.png");
	texElite_ = TexturedCube::Load("elite.png");
	texBoss_ = TexturedCube::Load("boss.png");
	texExpBar_ = TexturedCube::Load("bar_exp.png");
	texBossBar_ = TexturedCube::Load("bar_boss.png");
	texBarBack_ = TexturedCube::Load("bar_back.png");
	texHpEmpty_ = TexturedCube::Load("hp_empty.png");
	texWall_ = TexturedCube::Load("wall.png");
	texAssistOn_ = TexturedCube::Load("assist_on.png");
	texAssistOff_ = TexturedCube::Load("assist_off.png");
	texLv_ = TexturedCube::Load("lv.png");
	texLevelNumber_ = TexturedCube::Load("hud_level.png");
	texCursor_ = TexturedCube::Load("cursor.png");
	// texFieldLine_ = TexturedCube::Load("field_line.png"); // 新しい画像は足さず、
	texFieldLine_ = TexturedCube::Load("wall.png");
	texHpBody_ = TexturedCube::Load("player_body.png");
	texHpHat_ = TexturedCube::Load("player_hat.png");
	texTitle_ = TexturedCube::Load("title.png");
	texLose_ = TexturedCube::Load("result_lose.png");
	texWin_ = TexturedCube::Load("result_win.png");
	overlayPanel_.Initialize();
	for (WorldTransform& c : resultColon_) {
		c.Initialize();
	}
	resultMinutes_.Initialize(model_);
	resultSeconds_.Initialize(model_);
	resultLevel_.Initialize(model_);
	resultKills_.Initialize(model_); // 闘技場の壁の画像を使い回す
	texPuff_ = TexturedCube::Load("puff.png");
	texExplosion_ = TexturedCube::Load("explosion.png");
	texLevelUp_ = TexturedCube::Load("levelup_ring.png");
	// 敵の種類ごとの見た目
	Enemy::SetTypeTexture(EnemyType::Normal, TexturedCube::Load("enemy_normal.png"));
	Enemy::SetTypeTexture(EnemyType::Shooter, TexturedCube::Load("enemy_shooter.png"));
	Enemy::SetTypeTexture(EnemyType::Fast, TexturedCube::Load("enemy_fast.png"));
	Enemy::SetTypeTexture(EnemyType::Tank, TexturedCube::Load("enemy_tank.png"));
	Enemy::SetTypeTexture(EnemyType::Dasher, TexturedCube::Load("enemy_dasher.png"));
	Enemy::SetTypeTexture(EnemyType::Bomber, TexturedCube::Load("enemy_bomber.png"));
	Enemy::SetTypeTexture(EnemyType::Splitter, TexturedCube::Load("enemy_splitter.png"));
	Enemy::SetTypeTexture(EnemyType::Spreader, TexturedCube::Load("enemy_spreader.png"));
	// 仮モデル(Resources/cube/cube.obj など、手持ちのモデル名に置き換えてOK)
	// model_ = Model::CreateFromOBJ("cube", true); // 旧：用意されていた cube.obj を読み込んでいた
	model_ = Model::Create(); // 立方体をプログラムで作る（モデルのファイルを使わない）
	// 用途ごとに別のモデルを作る（床だけテクスチャを変えても他に影響しない）
	// floorModel_ = Model::CreateFromOBJ("cube", true); // 旧：用意されていた cube.obj を読み込んでいた
	floorModel_ = Model::Create(); // 立方体をプログラムで作る（モデルのファイルを使わない）
	// playerModel_ = Model::CreateFromOBJ("cube", true); // 旧：用意されていた cube.obj を読み込んでいた
	playerModel_ = Model::Create(); // 立方体をプログラムで作る（モデルのファイルを使わない）
	// enemyModel_ = Model::CreateFromOBJ("cube", true); // 旧：用意されていた cube.obj を読み込んでいた
	enemyModel_ = Model::Create(); // 立方体をプログラムで作る（モデルのファイルを使わない）
	// enemyBulletModel_ = Model::CreateFromOBJ("cube", true); // 旧：用意されていた cube.obj を読み込んでいた
	enemyBulletModel_ = Model::Create(); // 立方体をプログラムで作る（モデルのファイルを使わない）
	// hpModel_ = Model::CreateFromOBJ("cube", true); // 旧：用意されていた cube.obj を読み込んでいた
	hpModel_ = Model::Create(); // 立方体をプログラムで作る（モデルのファイルを使わない）

	// 【視点】フィールド全体を上空から見下ろす視点（画面の上 = +Z、右 = +X）
	camera_.Initialize();
	camera_.translation_ = {0.0f, 40.0f, 0.0f};
	camera_.rotation_ = {1.5707963f, 0.0f, 0.0f};
	camera_.UpdateMatrix();
	cameraBase_ = camera_.translation_; // 画面の揺れはここからずらす

	// 動ける範囲を「画面に映っている範囲」に合わせる（プレイヤーが立つ高さ y=0 で計算）
	// 上下は HP・タイマー・経験値バーを置くぶん少し空ける
	{
		float viewHalfZ = camera_.translation_.y * std::tanf(camera_.fovAngleY * 0.5f);
		float viewHalfX = viewHalfZ * camera_.aspectRatio;
		Field::kHalfX = viewHalfX - 1.0f;
		Field::kHalfZ = viewHalfZ - 2.5f;
		// UI は「画面の端」を基準に置く（フィールドの外側に置くと画面からはみ出すことがあった）
		hudHalfX_ = viewHalfX;
		hudHalfZ_ = viewHalfZ;
	}
	const float hudTop = hudHalfZ_ - 1.2f;     // 上のUIの行
	const float hudBottom = -hudHalfZ_ + 0.8f; // 下のUI（経験値バー）の行

	// 床（薄く伸ばしたキューブ）
	floor_.Initialize();
	floor_.translation_ = {0.0f, -1.5f, 0.0f};
	// floor_.scale_ = {Field::kHalfX + 2.0f, 0.2f, Field::kHalfZ + 2.0f}; // 旧：フィールドより少し大きいだけ（周りに背景の青が見えていた）
	// 1280x720 の画面全体を床で埋める：カメラから床の上面までの距離と画角から、画面に映る範囲を計算する
	{
		float floorTop = floor_.translation_.y + 0.2f;
		float viewHalfZ = (camera_.translation_.y - floorTop) * std::tanf(camera_.fovAngleY * 0.5f);
		float viewHalfX = viewHalfZ * camera_.aspectRatio;
		floor_.scale_ = {viewHalfX + 1.0f, 0.2f, viewHalfZ + 1.0f}; // 1.0 は端が切れないための余白
	}
	// 動ける範囲の縁に細い線を置く（上・下・左・右）
	{
		const float lineY = floor_.translation_.y + 0.22f; // 床の上面のすぐ上
		const float w = 0.08f;                             // 線の太さ（半分）
		const float hx = Field::kHalfX + 0.5f;
		const float hz = Field::kHalfZ + 0.5f;
		for (WorldTransform& l : fieldLines_) {
			l.Initialize();
		}
		fieldLines_[0].translation_ = {0.0f, lineY, hz};
		fieldLines_[0].scale_ = {hx + w, 0.02f, w};
		fieldLines_[1].translation_ = {0.0f, lineY, -hz};
		fieldLines_[1].scale_ = {hx + w, 0.02f, w};
		fieldLines_[2].translation_ = {-hx, lineY, 0.0f};
		fieldLines_[2].scale_ = {w, 0.02f, hz + w};
		fieldLines_[3].translation_ = {hx, lineY, 0.0f};
		fieldLines_[3].scale_ = {w, 0.02f, hz + w};
		for (WorldTransform& l : fieldLines_) {
			WorldTransformUpdate(l);
		}
	}
	WorldTransformUpdate(floor_);

	// HP表示
	// for (int i = 0; i < Player::kHpMax; i++) { // 旧：最大HPは10で固定
	for (int i = 0; i < Player::kHpLimit; i++) {
		hpMarks_[i].Initialize();
		// hpMarks_[i].translation_ = {-Field::kHalfX + i * 1.5f, 0.0f, Field::kHalfZ + 1.5f}; // 旧：間隔1.5
		// hpMarks_[i].scale_ = {0.5f, 0.5f, 0.5f};
		// 最大20個まで並ぶので少し詰める
		// hpMarks_[i].translation_ = {-Field::kHalfX + static_cast<float>(i) * 1.0f, 0.0f, Field::kHalfZ + 1.5f};
		// hpMarks_[i].scale_ = {0.4f, 0.4f, 0.4f};
		// 左上（お助けの札の右）に、小さい魔法使い（体＋帽子）を並べる
		hpMarks_[i].translation_ = {-hudHalfX_ + 6.6f + static_cast<float>(i) * 1.05f, 0.0f, hudTop};
		hpMarks_[i].scale_ = {0.35f, 0.45f, 0.35f};
		WorldTransformUpdate(hpMarks_[i]);
		hpHats_[i].Initialize();
		hpHats_[i].translation_ = {hpMarks_[i].translation_.x, 0.7f, hudTop};
		hpHats_[i].scale_ = {0.24f, 0.4f, 0.24f};
		WorldTransformUpdate(hpHats_[i]);
	}

	// レベル表示（右上から左へ並べる）
	// ※今は数字（levelNumber_）で表示しているので、このキューブは描画していない
	for (int i = 0; i < Player::kLevelMax; i++) {
		levelMarks_[i].Initialize();
		levelMarks_[i].translation_ = {Field::kHalfX - i * 1.2f, 0.0f, Field::kHalfZ + 1.5f};
		levelMarks_[i].scale_ = {0.35f, 0.35f, 0.35f};
		WorldTransformUpdate(levelMarks_[i]);
	}
	// 経験値バー（画面下。中身は Update で毎フレーム伸び縮みさせる）
	expBar_.Initialize();
	// expBar_.translation_ = {-Field::kHalfX, 0.0f, -Field::kHalfZ - 1.5f}; // 旧：タスクバーに隠れることがあった
	expBar_.translation_ = {-Field::kHalfX, 0.0f, hudBottom};
	expBar_.scale_ = {0.0f, 0.2f, 0.3f};
	WorldTransformUpdate(expBar_);

	// ---- HUD（ダダサバ風の追加）----
	levelNumber_.Initialize(model_);
	timerMinutes_.Initialize(model_);
	timerSeconds_.Initialize(model_);
	lvLabel_.Initialize();
	// lvLabel_.translation_ = {Field::kHalfX - 3.2f, 0.5f, Field::kHalfZ + 1.5f}; // 旧
	lvLabel_.translation_ = {hudHalfX_ - 4.4f, 0.5f, hudTop};
	lvLabel_.scale_ = {0.9f, 0.1f, 0.55f};
	WorldTransformUpdate(lvLabel_);
	for (int i = 0; i < 2; i++) {
		timerColon_[i].Initialize();
		// timerColon_[i].translation_ = {0.0f, 0.5f, Field::kHalfZ + 1.5f + (i == 0 ? 0.25f : -0.25f)}; // 旧
		timerColon_[i].translation_ = {0.0f, 0.5f, hudTop + (i == 0 ? 0.25f : -0.25f)};
		timerColon_[i].scale_ = {0.1f, 0.1f, 0.1f};
		WorldTransformUpdate(timerColon_[i]);
	}
	assistMark_.Initialize();
	// assistMark_.translation_ = {-Field::kHalfX - 4.2f, 0.5f, Field::kHalfZ + 1.5f}; // 旧：画面の外にはみ出していた
	assistMark_.translation_ = {-hudHalfX_ + 3.0f, 0.5f, hudTop};
	assistMark_.scale_ = {2.4f, 0.1f, 0.6f};
	WorldTransformUpdate(assistMark_);
	bossBarBack_.Initialize();
	bossBar_.Initialize();
	for (WorldTransform& w : walls_) {
		w.Initialize();
	}
	cursorMark_.Initialize();
	cursorMark_.scale_ = {0.3f, 0.05f, 0.3f};
	cursorMark_.rotation_.y = 0.785f;

	damageText_.Initialize(model_);
	// ダメージ数字の画像（通常：白、クリティカル：赤オレンジ）
	damageText_.SetTextures(TexturedCube::Load("damage_normal.png"), TexturedCube::Load("damage_critical.png"));
	player_.Initialize(playerModel_);
	// 自機（魔法使い）の見た目
	player_.SetTextures(TexturedCube::Load("player_body.png"), TexturedCube::Load("player_hat.png"), TexturedCube::Load("player_staff.png"), TexturedCube::Load("player_bullet.png"));
	for (Enemy& e : enemies_) {
		e.Initialize(enemyModel_);
		e.SetTextures(texWhite_, texElite_); // 被弾の点滅とエリートの見た目
	}
	for (Bullet& b : enemyBullets_) {
		b.Initialize(enemyBulletModel_, 0.4f);
	}
	{
		uint32_t enemyBulletTexture = TexturedCube::Load("enemy_bullet.png");
		for (Bullet& b : enemyBullets_) {
			b.SetTexture(enemyBulletTexture);
		}
	}
	weapons_.Initialize(model_);
	boss_.Initialize(enemyModel_, texBoss_, texWhite_);
	items_.Initialize(model_);
	skillSelect_.Initialize(model_);
	pickedItems_.reserve(8);
	Reset();
	// 最初はタイトル画面から
	phase_ = Phase::Title;
	phaseTimer_ = 0;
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
	// ダダサバ風の追加分
	weapons_.Reset();
	items_.Reset();
	boss_.Kill();
	skillSelect_.Close();
	pendingChoices_ = 0;
	stageFrame_ = 0;
	nextBossFrame_ = kBossFirstFrame;
	bossCount_ = 0;
	eliteTimer_ = 0;
	bossBattle_ = false;
	effects_.Reset();
	for (Hazard& h : hazards_) {
		h.active = false;
	}
	for (WallShot& w : wallShots_) {
		w.active = false;
	}
	wallBarrageTimer_ = 0;
	shakeTimer_ = 0;
	camera_.translation_ = cameraBase_;
	camera_.UpdateMatrix();
	waveTimer_ = 0;
	waveCount_ = 0;
	UpdateHud();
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
		// bool shooter = (rand() % 12 == 0); // 旧：雑魚と射撃の2種類だけ
		// e.Spawn(x, z, shooter, shooter ? 45 : 10); // 旧：HPは固定
		// 時間がたつほど敵が硬くなる
		// int minutes = GetMinutes();
		// e.Spawn(x, z, shooter, shooter ? 45 + minutes * 20 : 10 + minutes * 6);
		// → 時間に合わせて色々な種類が出るように変更
		EnemyType type = PickEnemyType();
		e.SpawnType(type, x, z, HpForType(type, false));
		return;
	}
}

// 指定の位置に敵を出す（フィールドの外に出ないようにする）
void GameScene::SpawnEnemyAt(float x, float z, bool shooter, int hp, bool elite) {
	if (x > Field::kHalfX) {
		x = Field::kHalfX;
	}
	if (x < -Field::kHalfX) {
		x = -Field::kHalfX;
	}
	if (z > Field::kHalfZ) {
		z = Field::kHalfZ;
	}
	if (z < -Field::kHalfZ) {
		z = -Field::kHalfZ;
	}
	for (Enemy& e : enemies_) {
		if (e.IsAlive()) {
			continue;
		}
		e.Spawn(x, z, shooter, hp, elite);
		return;
	}
}

// エリート：フィールドの縁に出る大きくて硬い敵。倒すと宝箱
void GameScene::SpawnElite() {
	float x, z;
	if (rand() % 2) {
		x = (rand() % 2 ? -1.0f : 1.0f) * Field::kHalfX;
		z = static_cast<float>(rand() % static_cast<int>(Field::kHalfZ * 2 + 1)) - Field::kHalfZ;
	} else {
		z = (rand() % 2 ? -1.0f : 1.0f) * Field::kHalfZ;
		x = static_cast<float>(rand() % static_cast<int>(Field::kHalfX * 2 + 1)) - Field::kHalfX;
	}
	// SpawnEnemyAt(x, z, false, 250 + GetMinutes() * 150, true); // 旧：エリートは雑魚だけ
	// エリートは雑魚・ゴーレム・突進のどれか
	EnemyType types[3] = {EnemyType::Normal, EnemyType::Tank, EnemyType::Dasher};
	EnemyType type = types[rand() % 3];
	SpawnTypeAt(type, x, z, HpForType(type, true), true, false);
	PlaySE(eliteSE_, 0.6f);
}

void GameScene::SpawnTypeAt(EnemyType type, float x, float z, int hp, bool elite, bool child) {
	if (x > Field::kHalfX) {
		x = Field::kHalfX;
	}
	if (x < -Field::kHalfX) {
		x = -Field::kHalfX;
	}
	if (z > Field::kHalfZ) {
		z = Field::kHalfZ;
	}
	if (z < -Field::kHalfZ) {
		z = -Field::kHalfZ;
	}
	for (Enemy& e : enemies_) {
		if (e.IsAlive()) {
			continue;
		}
		e.SpawnType(type, x, z, hp, elite, child);
		return;
	}
}

// 経過時間で出てくる種類が増える（重みつきのくじ引き）
EnemyType GameScene::PickEnemyType() const {
	const int sec = stageFrame_ / kFps;
	int weight[Enemy::kTypeCount] = {};
	int normal = 60 - GetMinutes() * 10;
	weight[static_cast<int>(EnemyType::Normal)] = normal < 25 ? 25 : normal;
	weight[static_cast<int>(EnemyType::Fast)] = sec >= 20 ? 25 : 0;     // 20秒〜 コウモリ
	weight[static_cast<int>(EnemyType::Splitter)] = sec >= 30 ? 12 : 0; // 30秒〜 スライム
	weight[static_cast<int>(EnemyType::Shooter)] = sec >= 45 ? 8 : 0;   // 45秒〜 射撃
	weight[static_cast<int>(EnemyType::Dasher)] = sec >= 60 ? 12 : 0;   // 1分〜 突進
	weight[static_cast<int>(EnemyType::Bomber)] = sec >= 75 ? 10 : 0;   // 1分15秒〜 自爆
	weight[static_cast<int>(EnemyType::Tank)] = sec >= 90 ? 8 : 0;      // 1分30秒〜 ゴーレム
	weight[static_cast<int>(EnemyType::Spreader)] = sec >= 120 ? 6 : 0; // 2分〜 3方向撃ち
	int total = 0;
	for (int w : weight) {
		total += w;
	}
	int r = rand() % total;
	for (int i = 0; i < Enemy::kTypeCount; i++) {
		if (r < weight[i]) {
			return static_cast<EnemyType>(i);
		}
		r -= weight[i];
	}
	return EnemyType::Normal;
}

int GameScene::HpForType(EnemyType type, bool elite) const {
	// 経過分数（小数）で少しずつ硬くする
	const float m = static_cast<float>(stageFrame_) / static_cast<float>(kFps * 60);
	float base = 12.0f;
	float grow = 8.0f;
	switch (type) {
	case EnemyType::Fast:
		base = 6.0f;
		grow = 4.0f;
		break;
	case EnemyType::Splitter:
		base = 30.0f;
		grow = 15.0f;
		break;
	case EnemyType::Shooter:
		base = 45.0f;
		grow = 20.0f;
		break;
	case EnemyType::Dasher:
		base = 25.0f;
		grow = 15.0f;
		break;
	case EnemyType::Bomber:
		base = 15.0f;
		grow = 8.0f;
		break;
	case EnemyType::Tank:
		base = 90.0f;
		grow = 60.0f;
		break;
	case EnemyType::Spreader:
		base = 70.0f;
		grow = 30.0f;
		break;
	default:
		break;
	}
	float hp = base + grow * m;
	if (elite) {
		hp = hp * 6.0f + 150.0f;
	}
	return static_cast<int>(hp);
}

int GameScene::ExpForEnemy(const Enemy& enemy) const {
	if (enemy.IsElite()) {
		return 20;
	}
	switch (enemy.GetType()) {
	case EnemyType::Shooter:
		return 5;
	case EnemyType::Dasher:
		return 3;
	case EnemyType::Bomber:
		return 2;
	case EnemyType::Splitter:
		return enemy.IsChild() ? 1 : 2;
	case EnemyType::Tank:
	case EnemyType::Spreader:
		return 6;
	default:
		return 1;
	}
}

// 包囲ウェーブ：プレイヤーの周りに円形に一気に出す
void GameScene::SpawnWave() {
	waveCount_++;
	EnemyType type = (waveCount_ % 2 == 1) ? EnemyType::Normal : EnemyType::Fast;
	const int count = 20 + waveCount_ * 4;
	const Vector3& p = player_.GetPosition();
	for (int i = 0; i < count; i++) {
		float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(count);
		SpawnTypeAt(type, p.x + std::sinf(a) * 13.0f, p.z + std::cosf(a) * 13.0f, HpForType(type, false), false, false);
	}
	PlaySE(waveSE_, 0.7f);
}

// 自爆した敵の爆発：近くのプレイヤーと敵にダメージ
bool GameScene::Explode(const Vector3& position) {
	const float r = 2.8f;
	effects_.Spawn(position, 0.5f, r, 20, texExplosion_, 1.5f);
	if (explodeSECooldown_ == 0) {
		PlaySE(explodeSE_, 0.7f);
		explodeSECooldown_ = 4;
	}
	// 巻き込まれた敵にもダメージ（敵を誘導して爆発に巻き込める）
	for (Enemy& other : enemies_) {
		if (!other.IsAlive()) {
			continue;
		}
		float dx = other.GetPosition().x - position.x;
		float dz = other.GetPosition().z - position.z;
		if (dx * dx + dz * dz < r * r) {
			HitEnemy(other, 40, false);
		}
	}
	float px = player_.GetPosition().x - position.x;
	float pz = player_.GetPosition().z - position.z;
	if (!player_.IsInvincible() && px * px + pz * pz < r * r) {
		PlaySE(damageSE_, 0.6f);
		if (player_.TakeDamage()) {
			return true;
		}
		if (player_.HasEvaded()) {
			PlaySE(evadeSE_, 0.6f);
		}
	}
	return false;
}

void GameScene::GameOver() {
	PlaySE(gameOverSE_, 0.8f);
	// Reset(); // 旧：すぐ最初からやり直し
	// 負け画面へ（リトライはそこから）
	phase_ = Phase::Lose;
	phaseTimer_ = 0;
	LayoutResult();
}

// ---- タイトル ----
void GameScene::UpdateTitle() {
	phaseTimer_++;
	effects_.Update();
	// 少し上下にゆれる
	overlayPanel_.translation_ = {0.0f, 10.0f, std::sinf(static_cast<float>(phaseTimer_) * 0.05f) * 0.2f};
	overlayPanel_.scale_ = {12.0f, 0.1f, 6.75f};
	WorldTransformUpdate(overlayPanel_);
	// SPACE / Enter / クリックでスタート
	if (phaseTimer_ > 20 && (input_->TriggerKey(DIK_SPACE) || input_->TriggerKey(DIK_RETURN) || input_->IsTriggerMouse(0))) {
		PlaySE(selectSE_, 0.8f);
		Reset();
		phase_ = Phase::Playing;
		phaseTimer_ = 0;
	}
}

// ---- 結果画面（負け・勝ち）----
void GameScene::UpdateResult() {
	phaseTimer_++;
	// ボスの爆発やダメージ数字は最後まで見せる
	effects_.Update();
	damageText_.Update();
	// 出てくるときにポンと大きくなる
	float pop = phaseTimer_ < 12 ? static_cast<float>(phaseTimer_) / 12.0f : 1.0f;
	overlayPanel_.translation_ = {0.0f, 10.0f, 0.0f};
	overlayPanel_.scale_ = {9.0f * pop, 0.1f, 5.06f * pop};
	WorldTransformUpdate(overlayPanel_);
	if (phaseTimer_ < 40) {
		return; // 出てすぐは押せない（連打で飛ばさないように）
	}
	// SPACE / Enter / クリック：リトライ
	if (input_->TriggerKey(DIK_SPACE) || input_->TriggerKey(DIK_RETURN) || input_->IsTriggerMouse(0)) {
		PlaySE(selectSE_, 0.8f);
		Reset();
		phase_ = Phase::Playing;
		phaseTimer_ = 0;
		return;
	}
	// T：タイトルへ
	if (input_->TriggerKey(DIK_T)) {
		PlaySE(cursorSE_, 0.6f);
		Reset();
		phase_ = Phase::Title;
		phaseTimer_ = 0;
	}
}

// 結果画面のカードに数字を並べる（カードは y=10 に置いた 18 x 10.1 の板。画像の行に合わせた位置）
void GameScene::LayoutResult() {
	const float y = 10.3f;
	const int sec = stageFrame_ / kFps;
	resultMinutes_.Set(sec / 60, {1.7f, y, 0.9f}, 1.0f, 2);
	resultSeconds_.Set(sec % 60, {3.6f, y, 0.9f}, 1.0f, 2);
	for (int i = 0; i < 2; i++) {
		resultColon_[i].translation_ = {2.65f, y, 0.9f + (i == 0 ? 0.2f : -0.2f)};
		resultColon_[i].scale_ = {0.08f, 0.05f, 0.08f};
		WorldTransformUpdate(resultColon_[i]);
	}
	resultLevel_.Set(player_.GetLevel(), {2.65f, y, -0.6f}, 1.0f);
	resultKills_.Set(score_, {2.65f, y, -2.1f}, 1.0f);
}

// ---- ボスの特殊攻撃 ----
void GameScene::SpawnMeteor(const Vector3& position) {
	for (Hazard& h : hazards_) {
		if (h.active) {
			continue;
		}
		if (!h.initialized) {
			h.wt.Initialize();
			h.initialized = true;
		}
		h.active = true;
		h.ring = false;
		h.position = {position.x, 0.0f, position.z};
		h.radius = 2.2f;
		h.timer = 60; // 1秒後に落ちる
		h.hit = false;
		return;
	}
}

void GameScene::SpawnShockwave(const Vector3& position) {
	for (Hazard& h : hazards_) {
		if (h.active) {
			continue;
		}
		if (!h.initialized) {
			h.wt.Initialize();
			h.initialized = true;
		}
		h.active = true;
		h.ring = true;
		h.position = {position.x, 0.0f, position.z};
		h.radius = 1.0f;
		h.timer = 0;
		h.hit = false;
		return;
	}
}

bool GameScene::DamagePlayer() {
	if (player_.IsInvincible()) {
		return false;
	}
	PlaySE(damageSE_, 0.6f);
	if (player_.TakeDamage()) {
		return true;
	}
	if (player_.HasEvaded()) {
		PlaySE(evadeSE_, 0.6f);
	}
	return false;
}

bool GameScene::UpdateHazards() {
	const Vector3& p = player_.GetPosition();
	for (Hazard& h : hazards_) {
		if (!h.active) {
			continue;
		}
		float dx = p.x - h.position.x;
		float dz = p.z - h.position.z;
		float dist = std::sqrtf(dx * dx + dz * dz);
		if (!h.ring) {
			// 隕石：赤い予告がだんだん広がって、0になったら落ちる
			h.timer--;
			float t = 1.0f - static_cast<float>(h.timer) / 60.0f;
			float s = h.radius * (0.3f + 0.7f * t);
			h.wt.translation_ = {h.position.x, -1.15f, h.position.z};
			h.wt.scale_ = {s, 0.03f, s};
			h.wt.rotation_.y = 0.785f; // ひし形
			WorldTransformUpdate(h.wt);
			if (h.timer <= 0) {
				h.active = false;
				effects_.Spawn(h.position, 1.0f, h.radius * 1.6f, 18, texExplosion_, 1.5f);
				Shake(0.3f, 8);
				if (explodeSECooldown_ == 0) {
					PlaySE(explodeSE_, 0.7f);
					explodeSECooldown_ = 4;
				}
				if (dist < h.radius && DamagePlayer()) {
					return true;
				}
			}
		} else {
			// 衝撃波：輪が広がる。輪に重なったらダメージ（ボスの近く or 遠くに逃げればよけられる）
			h.radius += 0.28f;
			if (h.radius > 26.0f) {
				h.active = false;
				continue;
			}
			float s = h.radius / 0.8f; // 輪の画像は半径の8割のところに線がある
			h.wt.translation_ = {h.position.x, 0.3f, h.position.z};
			h.wt.scale_ = {s, 0.03f, s};
			WorldTransformUpdate(h.wt);
			if (!h.hit && std::fabsf(dist - h.radius) < 0.8f) {
				h.hit = true;
				if (DamagePlayer()) {
					return true;
				}
			}
		}
	}
	return false;
}

// ---- 闘技場：壁がせり上がる演出と、壁からの攻撃 ----
void GameScene::UpdateBossArena() {
	// 予約された弾：予告のあと発射（ボス戦が終わっても予約済みの分は処理する）
	bool fired = false;
	for (WallShot& w : wallShots_) {
		if (!w.active) {
			continue;
		}
		if (--w.timer <= 0) {
			w.active = false;
			for (Bullet& b : enemyBullets_) {
				if (b.IsActive()) {
					continue;
				}
				b.Fire(w.position, w.vx, w.vz, 300);
				fired = true;
				break;
			}
			continue;
		}
		// 予告：壁の上で赤く光る（だんだん大きく）
		float s = 0.25f + 0.35f * (1.0f - static_cast<float>(w.timer) / 45.0f);
		w.wt.translation_ = {w.position.x, 1.2f, w.position.z};
		w.wt.scale_ = {s, 0.05f, s};
		w.wt.rotation_.y += 0.2f;
		WorldTransformUpdate(w.wt);
	}
	if (fired && enemyShotSECooldown_ == 0) {
		PlaySE(enemyShotSE_, 0.3f);
		enemyShotSECooldown_ = 6;
	}

	if (!bossBattle_) {
		return;
	}
	// 壁が床からせり上がる
	if (wallRise_ < 40) {
		wallRise_++;
		float k = static_cast<float>(wallRise_) / 40.0f;
		const float height = 1.5f;
		for (WorldTransform& w : walls_) {
			w.scale_.y = height * k + 0.01f;
			w.translation_.y = -1.3f + height * k; // 下の端は床に合わせる
			WorldTransformUpdate(w);
		}
	}
	if (!boss_.IsAlive()) {
		return;
	}
	// 定期的に、壁から一列に弾が飛んでくる（すき間をくぐってよける）
	if (--wallTimer_ <= 0) {
		wallTimer_ = boss_.IsEnraged() ? 75 : 120;
		int side = rand() % 4;
		WallCurtain(side);
		if (boss_.IsEnraged()) {
			WallCurtain((side + 1 + rand() % 3) % 4); // 怒ると2方向から同時に
		}
		PlaySE(bossChargeSE_, 0.3f);
	}
	// 壁ぐるり一斉射撃（ボスの号令で発動）
	if (wallBarrageTimer_ > 0) {
		wallBarrageTimer_--;
		if (wallBarrageTimer_ % 4 == 0) {
			Vector3 from = ArenaPerimeterPoint(wallBarrageT_);
			float dx = player_.GetPosition().x - from.x;
			float dz = player_.GetPosition().z - from.z;
			float len = std::sqrtf(dx * dx + dz * dz);
			if (len > 0.001f) {
				QueueWallShot(from, dx / len * 0.24f, dz / len * 0.24f, 20);
			}
			wallBarrageT_ += 0.037f;
			if (wallBarrageT_ >= 1.0f) {
				wallBarrageT_ -= 1.0f;
			}
		}
	}
}

void GameScene::QueueWallShot(const Vector3& position, float vx, float vz, int delay) {
	for (WallShot& w : wallShots_) {
		if (w.active) {
			continue;
		}
		if (!w.initialized) {
			w.wt.Initialize();
			w.initialized = true;
		}
		w.active = true;
		w.timer = delay;
		w.position = {position.x, 0.0f, position.z};
		w.vx = vx;
		w.vz = vz;
		w.wt.translation_ = {position.x, 1.2f, position.z};
		w.wt.scale_ = {0.25f, 0.05f, 0.25f};
		WorldTransformUpdate(w.wt);
		return;
	}
}

void GameScene::WallCurtain(int side) {
	const int count = 10;
	const float speed = 0.2f;
	int gap = 1 + rand() % (count - 3); // 2つぶんのすき間
	for (int i = 0; i < count; i++) {
		if (i == gap || i == gap + 1) {
			continue;
		}
		float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(count);
		Vector3 p{};
		float vx = 0.0f;
		float vz = 0.0f;
		switch (side) {
		case 0: // 上の壁 → 下へ
			p = {arenaMinX_ + (arenaMaxX_ - arenaMinX_) * t, 0.0f, arenaMaxZ_};
			vz = -speed;
			break;
		case 1: // 下の壁 → 上へ
			p = {arenaMinX_ + (arenaMaxX_ - arenaMinX_) * t, 0.0f, arenaMinZ_};
			vz = speed;
			break;
		case 2: // 左の壁 → 右へ
			p = {arenaMinX_, 0.0f, arenaMinZ_ + (arenaMaxZ_ - arenaMinZ_) * t};
			vx = speed;
			break;
		default: // 右の壁 → 左へ
			p = {arenaMaxX_, 0.0f, arenaMinZ_ + (arenaMaxZ_ - arenaMinZ_) * t};
			vx = -speed;
			break;
		}
		QueueWallShot(p, vx, vz, 45);
	}
}

Vector3 GameScene::ArenaPerimeterPoint(float t) const {
	const float w = arenaMaxX_ - arenaMinX_;
	const float h = arenaMaxZ_ - arenaMinZ_;
	float d = t * 2.0f * (w + h);
	if (d < w) {
		return {arenaMinX_ + d, 0.0f, arenaMaxZ_}; // 上の壁（左→右）
	}
	d -= w;
	if (d < h) {
		return {arenaMaxX_, 0.0f, arenaMaxZ_ - d}; // 右の壁（上→下）
	}
	d -= h;
	if (d < w) {
		return {arenaMaxX_ - d, 0.0f, arenaMinZ_}; // 下の壁（右→左）
	}
	d -= w;
	return {arenaMinX_, 0.0f, arenaMinZ_ + d}; // 左の壁（下→上）
}

void GameScene::Shake(float power, int frames) {
	// 今の揺れより強いときだけ上書き
	if (shakeTimer_ == 0 || power >= shakePower_) {
		shakePower_ = power;
		shakeTimer_ = frames;
		shakeFrames_ = frames;
	}
}

void GameScene::DrawOverlay() {
	if (phase_ == Phase::Title) {
		TexturedCube::Draw(overlayPanel_, camera_, texTitle_);
		return;
	}
	if (phase_ == Phase::Lose || phase_ == Phase::Win) {
		TexturedCube::Draw(overlayPanel_, camera_, phase_ == Phase::Win ? texWin_ : texLose_);
		if (phaseTimer_ >= 12) {
			resultMinutes_.Draw(camera_, texWhite_);
			resultSeconds_.Draw(camera_, texWhite_);
			for (WorldTransform& c : resultColon_) {
				TexturedCube::Draw(c, camera_, texWhite_);
			}
			resultLevel_.Draw(camera_, texWhite_);
			resultKills_.Draw(camera_, texWhite_);
		}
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
		if (enemyShotSECooldown_ == 0) {
			PlaySE(enemyShotSE_, 0.3f);
			enemyShotSECooldown_ = 6;
		}
		// 3方向撃ち：真ん中＋左右に撃つ
		if (enemy.GetType() == EnemyType::Spreader) {
			float base = std::atan2f(dx, dz);
			for (int k = -1; k <= 1; k++) {
				for (Bullet& sb : enemyBullets_) {
					if (sb.IsActive()) {
						continue;
					}
					float a = base + 0.3f * static_cast<float>(k);
					sb.Fire(enemy.GetPosition(), std::sinf(a) * speed, std::cosf(a) * speed, 300);
					break;
				}
			}
			return;
		}
		b.Fire(enemy.GetPosition(), dx / len * speed, dz / len * speed, 300);
		return;
	}
}

// 全方位に敵弾を撃つ（ボスの攻撃）
void GameScene::FireRing(const Vector3& position, int count, float speed, float offset) {
	for (int k = 0; k < count; k++) {
		for (Bullet& b : enemyBullets_) {
			if (b.IsActive()) {
				continue;
			}
			float a = offset + 6.2831853f * static_cast<float>(k) / static_cast<float>(count);
			b.Fire(position, std::sinf(a) * speed, std::cosf(a) * speed, 240);
			break;
		}
	}
}

// 敵にダメージ（弾・オーブ・雷・魔法陣・爆弾すべてここを通る）
void GameScene::HitEnemy(Enemy& enemy, int damage, bool critical) {
	if (!enemy.IsAlive()) {
		return;
	}
	damageText_.Add(enemy.GetPosition(), damage, critical);
	// プレイヤーから離れる向きに少し押し戻す
	float kx = enemy.GetPosition().x - player_.GetPosition().x;
	float kz = enemy.GetPosition().z - player_.GetPosition().z;
	float len = std::sqrtf(kx * kx + kz * kz);
	if (len > 0.001f) {
		enemy.Knockback(kx / len * 0.25f, kz / len * 0.25f);
	}
	if (enemy.TakeDamage(damage)) {
		score_++;
		// 経験値（撃ってくる敵は硬いので多めにもらえる。エリートはさらに多い）
		// int exp = enemy.IsShooter() ? 5 : 1; // 旧：2種類だけ
		// if (enemy.IsElite()) {
		// 	exp = 20;
		// }
		int exp = ExpForEnemy(enemy); // 種類ごとに決める
		// 撃破の煙
		effects_.Spawn(enemy.GetPosition(), enemy.GetRadius() * 1.5f, enemy.GetRadius() * 3.0f, 14, texPuff_);
		// スライムは小さいスライム3匹に分かれる
		if (enemy.GetType() == EnemyType::Splitter && !enemy.IsChild()) {
			int childHp = HpForType(EnemyType::Splitter, false) / 3;
			for (int i = 0; i < 3; i++) {
				float a = 6.2831853f * static_cast<float>(i) / 3.0f;
				SpawnTypeAt(EnemyType::Splitter, enemy.GetPosition().x + std::sinf(a) * 0.8f, enemy.GetPosition().z + std::cosf(a) * 0.8f, childHp, false, true);
			}
		}
		// ドロップ：エリートは必ず宝箱、雑魚はまれに肉や爆弾
		if (enemy.IsElite()) {
			items_.Spawn(ItemType::Chest, enemy.GetPosition());
		} else if (rand() % 200 == 0) {
			items_.Spawn(ItemType::Meat, enemy.GetPosition());
		} else if (rand() % 400 == 0) {
			items_.Spawn(ItemType::Bomb, enemy.GetPosition());
		}
		int levels = player_.AddExp(exp);
		if (levels > 0) {
			OnLevelUp(levels);
		}
		if (killSECooldown_ == 0) {
			PlaySE(killSE_, 0.4f);
			killSECooldown_ = 3;
		}
		return;
	}
	if (hitSECooldown_ == 0) {
		PlaySE(hitSE_, 0.3f);
		hitSECooldown_ = 3;
	}
}

void GameScene::HitBoss(int damage, bool critical) {
	if (!boss_.IsAlive()) {
		return;
	}
	damageText_.Add(boss_.GetPosition(), damage, critical);
	if (boss_.TakeDamage(damage)) {
		score_ += 100;
		// PlaySE(killSE_, 0.8f); // 旧
		PlaySE(bossDefeatSE_, 0.9f);
		effects_.Spawn(boss_.GetPosition(), 1.0f, 9.0f, 40, texExplosion_, 2.0f);
		effects_.Spawn(boss_.GetPosition(), 0.5f, 6.0f, 30, texLevelUp_, 2.2f);
		int levels = player_.AddExp(50);
		if (levels > 0) {
			OnLevelUp(levels);
		}
		EndBoss();
		return;
	}
	if (hitSECooldown_ == 0) {
		PlaySE(hitSE_, 0.3f);
		hitSECooldown_ = 3;
	}
}

void GameScene::OnLevelUp(int levels) {
	// レベルアップ演出：音と、自機の上に新しいレベルの数字を大きく出す
	// PlaySE(burstSE_, 0.6f); // 旧：バーストの音を使い回していた
	PlaySE(levelUpSE_, 0.7f);
	effects_.Spawn(player_.GetPosition(), 0.5f, 4.0f, 25, texLevelUp_, 1.2f);
	damageText_.Add(player_.GetPosition(), player_.GetLevel(), true);
	// 上がった回数ぶんスキルを選べる（次のフレームから選択画面になる）
	pendingChoices_ += levels;
}

void GameScene::ApplyChoice(const SkillChoice& choice) {
	if (choice.heal) {
		player_.Heal(5);
	} else {
		player_.UpgradeSkill(choice.id);
	}
	// PlaySE(burstSE_, 0.5f); // 旧
	PlaySE(choice.heal ? healSE_ : selectSE_, 0.7f);
}

// ---- ボス戦 ----
void GameScene::StartBoss() {
	bossBattle_ = true;
	// プレイヤーを中心に闘技場を作る（フィールドからはみ出さないようにずらす）
	float cx = player_.GetPosition().x;
	float cz = player_.GetPosition().z;
	const float limitX = Field::kHalfX - kArenaHalfX;
	const float limitZ = Field::kHalfZ - kArenaHalfZ;
	if (cx > limitX) {
		cx = limitX;
	}
	if (cx < -limitX) {
		cx = -limitX;
	}
	if (cz > limitZ) {
		cz = limitZ;
	}
	if (cz < -limitZ) {
		cz = -limitZ;
	}
	const float minX = cx - kArenaHalfX;
	const float maxX = cx + kArenaHalfX;
	const float minZ = cz - kArenaHalfZ;
	const float maxZ = cz + kArenaHalfZ;
	player_.SetMoveLimit(minX + 0.6f, maxX - 0.6f, minZ + 0.6f, maxZ - 0.6f);
	arenaMinX_ = minX;
	arenaMaxX_ = maxX;
	arenaMinZ_ = minZ;
	arenaMaxZ_ = maxZ;
	wallRise_ = 0;    // 壁は床からせり上がってくる
	wallTimer_ = 150; // 登場演出が終わってから壁の攻撃が始まる
	wallBarrageTimer_ = 0;
	Shake(0.4f, 60); // 地響き
	boss_.SetArena(minX, maxX, minZ, maxZ);
	// boss_.Spawn({cx, 0.0f, cz + 5.0f}, 8000 + bossCount_ * 6000); // 旧：弱すぎた
	boss_.Spawn({cx, 0.0f, cz + 5.0f}, kBossHp + bossCount_ * kBossHpGrow);

	// 闘技場の外にいる雑魚は消す
	for (Enemy& e : enemies_) {
		if (!e.IsAlive()) {
			continue;
		}
		const Vector3& p = e.GetPosition();
		if (p.x < minX || p.x > maxX || p.z < minZ || p.z > maxZ) {
			e.Kill();
		}
	}

	// 壁（上・下・左・右）
	walls_[0].translation_ = {cx, 0.0f, maxZ};
	walls_[0].scale_ = {kArenaHalfX + 0.3f, 1.0f, 0.3f};
	walls_[1].translation_ = {cx, 0.0f, minZ};
	walls_[1].scale_ = {kArenaHalfX + 0.3f, 1.0f, 0.3f};
	walls_[2].translation_ = {minX, 0.0f, cz};
	walls_[2].scale_ = {0.3f, 1.0f, kArenaHalfZ + 0.3f};
	walls_[3].translation_ = {maxX, 0.0f, cz};
	walls_[3].scale_ = {0.3f, 1.0f, kArenaHalfZ + 0.3f};
	for (WorldTransform& w : walls_) {
		WorldTransformUpdate(w);
	}
	// PlaySE(burstSE_, 0.9f); // 旧
	PlaySE(bossAppearSE_, 0.9f);
}

void GameScene::EndBoss() {
	bossBattle_ = false;
	player_.ClearMoveLimit();
	// 宝箱を2つ落とす
	Vector3 p = boss_.GetPosition();
	items_.Spawn(ItemType::Chest, {p.x - 1.5f, 0.0f, p.z});
	items_.Spawn(ItemType::Chest, {p.x + 1.5f, 0.0f, p.z});
	bossCount_++;
	nextBossFrame_ = stageFrame_ + kBossInterval;
	spawnTimer_ = 0;
	eliteTimer_ = 0;
	// 残っている隕石・衝撃波・壁の弾の予告は消す
	for (Hazard& h : hazards_) {
		h.active = false;
	}
	for (WallShot& w : wallShots_) {
		w.active = false;
	}
	wallBarrageTimer_ = 0;
	Shake(1.2f, 45);
	// ボスを倒したら勝ち
	phase_ = Phase::Win;
	phaseTimer_ = 0;
	LayoutResult();
}

// 爆弾：画面中の雑魚をまとめて倒す（エリートには大ダメージ、ボスには効かない）
void GameScene::UseBomb() {
	// PlaySE(burstSE_, 0.9f); // 旧
	PlaySE(bombSE_, 0.9f);
	effects_.Spawn(player_.GetPosition(), 1.0f, 25.0f, 30, texExplosion_, 2.0f);
	for (Enemy& e : enemies_) {
		if (e.IsAlive()) {
			HitEnemy(e, e.IsElite() ? 300 : 999, false);
		}
	}
}

// 画面座標 → ワールド座標（カメラが真上から見下ろしているので、画面の横がX・縦がZにそのまま対応する）
Vector3 GameScene::ScreenToWorld(const Vector2& screen, float planeY) const {
	// float ndcX = screen.x / static_cast<float>(WinApp::kWindowWidth) * 2.0f - 1.0f; // 旧：1280x720 前提
	// float ndcY = 1.0f - screen.y / static_cast<float>(WinApp::kWindowHeight) * 2.0f;
	float ndcX = screen.x / static_cast<float>(Screen::kWidth) * 2.0f - 1.0f;
	float ndcY = 1.0f - screen.y / static_cast<float>(Screen::kHeight) * 2.0f;
	float height = camera_.translation_.y - planeY; // カメラから面までの距離
	float tanHalf = std::tanf(camera_.fovAngleY * 0.5f);
	return {camera_.translation_.x + ndcX * tanHalf * camera_.aspectRatio * height, planeY, camera_.translation_.z + ndcY * tanHalf * height};
}

void GameScene::UpdateHud() {
	// レベル（右上）
	// levelNumber_.Set(player_.GetLevel(), {Field::kHalfX - 0.8f, 0.5f, Field::kHalfZ + 1.5f}, 1.2f); // 旧
	const float hudTop = hudHalfZ_ - 1.2f;
	levelNumber_.Set(player_.GetLevel(), {hudHalfX_ - 2.0f, 0.5f, hudTop}, 1.2f);
	// 経過時間（上の真ん中、分:秒）
	int sec = stageFrame_ / kFps;
	// timerMinutes_.Set(sec / 60, {-1.3f, 0.5f, Field::kHalfZ + 1.5f}, 1.2f, 2); // 旧
	// timerSeconds_.Set(sec % 60, {1.3f, 0.5f, Field::kHalfZ + 1.5f}, 1.2f, 2);
	timerMinutes_.Set(sec / 60, {-1.3f, 0.5f, hudTop}, 1.2f, 2);
	timerSeconds_.Set(sec % 60, {1.3f, 0.5f, hudTop}, 1.2f, 2);
	// ボスのHPバー（左端を固定して減っていく）
	if (bossBattle_ && boss_.IsAlive()) {
		const float half = 12.0f;
		float ratio = static_cast<float>(boss_.GetHp()) / static_cast<float>(boss_.GetMaxHp());
		bossBarBack_.translation_ = {0.0f, 3.0f, Field::kHalfZ - 0.3f};
		bossBarBack_.scale_ = {half + 0.15f, 0.1f, 0.4f};
		WorldTransformUpdate(bossBarBack_);
		bossBar_.translation_ = {-half + half * ratio, 3.1f, Field::kHalfZ - 0.3f};
		bossBar_.scale_ = {half * ratio, 0.1f, 0.3f};
		WorldTransformUpdate(bossBar_);
	}
}

void GameScene::Update() {
	// ---- 画面の揺れ（だんだん弱くなる）----
	if (shakeTimer_ > 0) {
		shakeTimer_--;
		float k = shakePower_ * static_cast<float>(shakeTimer_) / static_cast<float>(shakeFrames_);
		camera_.translation_ = {cameraBase_.x + (static_cast<float>(rand() % 200) / 100.0f - 1.0f) * k, cameraBase_.y, cameraBase_.z + (static_cast<float>(rand() % 200) / 100.0f - 1.0f) * k};
	} else {
		camera_.translation_ = cameraBase_;
	}
	camera_.UpdateMatrix();

	// ---- タイトル・結果画面のときはゲームを止める ----
	if (phase_ == Phase::Title) {
		UpdateTitle();
		return;
	}
	if (phase_ == Phase::Lose || phase_ == Phase::Win) {
		UpdateResult();
		return;
	}
	// ---- デバッグモード：Shift+F3 で切り替え。ONにするとスキルを10回続けて選べる ----
	if (!skillSelect_.IsOpen() && (input_->PushKey(DIK_LSHIFT) || input_->PushKey(DIK_RSHIFT)) && input_->TriggerKey(DIK_F3)) {
		debugMode_ = !debugMode_;
		if (debugMode_) {
			pendingChoices_ += kDebugChoices;
			PlaySE(chestSE_, 0.7f);
		} else {
			PlaySE(cursorSE_, 0.6f);
		}
	}
	// ---- スキル選択中はゲームを止める ----
	if (skillSelect_.IsOpen()) {
		Vector3 mouseOnCards = ScreenToWorld(input_->GetMousePosition(), SkillSelect::kCardY);
		SkillChoice choice;
		if (skillSelect_.Update(input_, mouseOnCards, input_->IsTriggerMouse(0), choice)) {
			ApplyChoice(choice);
		} else if (skillSelect_.HasCursorMoved()) {
			PlaySE(cursorSE_, 0.4f);
		}
		return;
	}
	if (pendingChoices_ > 0) {
		pendingChoices_--;
		skillSelect_.Open(player_);
		return;
	}
	// お助けモードの切り替え（TAB）
	if (input_->TriggerKey(DIK_TAB)) {
		assist_ = !assist_;
	}
	stageFrame_++;

	damageText_.Update();
	effects_.Update();
	if (enemyShotSECooldown_ > 0) {
		enemyShotSECooldown_--;
	}
	if (dashSECooldown_ > 0) {
		dashSECooldown_--;
	}
	if (explodeSECooldown_ > 0) {
		explodeSECooldown_--;
	}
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
	// ボスも狙う対象に入れる
	if (boss_.IsAlive()) {
		float tx = boss_.GetPosition().x - player_.GetPosition().x;
		float tz = boss_.GetPosition().z - player_.GetPosition().z;
		if (tx * tx + tz * tz < nearest) {
			target = &boss_.GetPosition();
		}
	}
	// ↑の自動照準は「お助けモード」のときだけ使う。通常はマウスカーソルの方向へ撃つ
	Vector3 mouseWorld = ScreenToWorld(input_->GetMousePosition(), 0.0f);
	if (!assist_) {
		target = &mouseWorld;
	}
	cursorMark_.translation_ = {mouseWorld.x, 0.2f, mouseWorld.z};
	WorldTransformUpdate(cursorMark_);

	// 【移動】【攻撃】は Player::Update の中
	player_.Update(input_, target);
	if (player_.HasFired() && (shotSECount_++ % 2) == 0) {
		PlaySE(shotSE_, 0.25f);
	}
	if (player_.HasBursted()) {
		PlaySE(burstSE_, 0.6f);
	}

	// 経験値バーの長さを更新（左端を固定して右へ伸ばす。最大レベルなら満タン）
	{
		float ratio = 1.0f;
		if (player_.GetExpToNext() > 0) {
			ratio = float(player_.GetExp()) / float(player_.GetExpToNext());
		}
		expBar_.scale_.x = Field::kHalfX * ratio;
		expBar_.translation_.x = -Field::kHalfX + Field::kHalfX * ratio;
		WorldTransformUpdate(expBar_);
	}

	// ---- 【目的】敵の攻撃を避けながら、射撃して敵を倒す ----
	// 敵（出現 → 一定距離まで近づく → 撃つ。自機の弾に当たると倒れる）
	// 大量の敵：15フレームごとに3体ずつ湧く
	// if (++spawnTimer_ >= 15) { // 旧：ボス戦がなかった
	if (!bossBattle_ && ++spawnTimer_ >= 15) { // ボス戦中は湧かない（ボスが呼ぶ雑魚だけ）
		spawnTimer_ = 0;
		// for (int i = 0; i < 3; i++) { // 旧：最初から3体ずつ
		// 序盤は攻撃が弱いので、レベルに合わせて湧く数を増やす（Lv1〜3:1体 / Lv4〜6:2体 / Lv7〜:3体）
		// int spawnCount = 1 + (player_.GetLevel() - 1) / 3;
		// if (spawnCount > 3) {
		// 	spawnCount = 3;
		// }
		// → ダダサバ風に「時間経過」で増やす（0分:1体 / 1分:2体 / 2分:3体 / 3分〜:4体）
		// int spawnCount = 1 + GetMinutes();
		// if (spawnCount > 4) {
		// 	spawnCount = 4;
		// }
		// 敵が弱すぎたので最初から2体、最大5体に（30秒ごとに1体増える）
		int spawnCount = 2 + stageFrame_ / (kFps * 30);
		if (spawnCount > 5) {
			spawnCount = 5;
		}
		for (int i = 0; i < spawnCount; i++) {
			SpawnEnemy();
		}
	}
	// エリート（一定時間ごと）
	if (!bossBattle_ && ++eliteTimer_ >= kEliteInterval) {
		eliteTimer_ = 0;
		SpawnElite();
	}
	// 包囲ウェーブ（50秒、1分50秒、…）
	if (!bossBattle_ && ++waveTimer_ >= (waveCount_ == 0 ? kWaveFirstFrame : kWaveInterval)) {
		waveTimer_ = 0;
		SpawnWave();
	}
	// ボス出現
	if (!bossBattle_ && stageFrame_ >= nextBossFrame_) {
		StartBoss();
	}

	for (Enemy& e : enemies_) {
		if (!e.IsAlive()) {
			continue;
		}
		if (e.Update(player_.GetPosition())) {
			EnemyShoot(e);
		}
		if (e.HasDashed() && dashSECooldown_ == 0) {
			PlaySE(dashSE_, 0.4f);
			dashSECooldown_ = 10;
		}
		// 自爆
		if (e.HasExploded()) {
			if (Explode(e.GetPosition())) {
				GameOver();
				return;
			}
			continue;
		}
		if (!e.IsAlive()) {
			continue;
		}

		// 自機の弾との当たり判定
		for (Bullet& b : player_.GetBullets()) {
			if (!b.IsActive()) {
				continue;
			}
			float bx = b.GetPosition().x - e.GetPosition().x;
			float bz = b.GetPosition().z - e.GetPosition().z;
			// if (bx * bx + bz * bz < 1.0f) { // 旧：敵の大きさは1種類
			float hitR = e.GetRadius() + 0.5f; // 通常の敵は従来どおり 1.0（エリートは大きい）
			if (bx * bx + bz * bz < hitR * hitR) {
				if (!e.CanBeHit()) {
					continue; // 直前に当たったばかりの敵は少しだけスルー（貫通弾の連続ヒット防止）
				}
				b.OnHit(); // 貫通が残っていれば弾は消えずに飛び続ける
				// ダメージ（10%でクリティカル3倍）と数字演出
				// int damage = 10 + rand() % 10; // 旧：レベルに関係なく一定
				// int damage = 10 + rand() % 10 + player_.GetDamageBonus(); // レベルが上がるほど強くなる
				int damage = static_cast<int>(static_cast<float>(10 + rand() % 10 + player_.GetDamageBonus()) * player_.GetDamageRate()); // 魔力増幅も反映
				bool critical = (rand() % 10 == 0);
				if (critical) {
					damage *= 3;
				}
				// ↓ 数字・音・経験値は HitEnemy にまとめた（オーブや雷でも同じ処理を使うため）
				/* 旧：
				damageText_.Add(e.GetPosition(), damage, critical);
				if (e.TakeDamage(damage)) {
				    score_++;
				    // 経験値（撃ってくる敵は硬いので多めにもらえる）
				    int exp = e.IsShooter() ? 5 : 1;
				    if (player_.AddExp(exp)) {
				        // レベルアップ演出：音と、自機の上に新しいレベルの数字を大きく出す
				        PlaySE(burstSE_, 0.6f);
				        damageText_.Add(player_.GetPosition(), player_.GetLevel(), true);
				    }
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
				*/
				HitEnemy(e, damage, critical);
				if (!e.IsAlive()) {
					break;
				}
			}
		}

		// 雑魚との接触ダメージ（密着されるとHPが減る）
		if (e.IsAlive() && !e.IsShooter() && !player_.IsInvincible()) {
			float cx = e.GetPosition().x - player_.GetPosition().x;
			float cz = e.GetPosition().z - player_.GetPosition().z;
			// if (cx * cx + cz * cz < 1.4f) { // 旧：敵の大きさは1種類
			// float contact = e.IsElite() ? 2.6f : 1.4f;
			float cr = e.GetRadius() + 0.68f; // 大きさに合わせる（通常の敵は従来どおり約1.4）
			float contact = cr * cr;
			if (e.GetType() != EnemyType::Bomber && cx * cx + cz * cz < contact) { // 自爆は爆発でダメージ
				PlaySE(damageSE_, 0.6f);
				if (player_.TakeDamage()) {
					// Reset(); // 旧
					GameOver();
					return;
				}
				if (player_.HasEvaded()) {
					PlaySE(evadeSE_, 0.6f);
				}
			}
		}
	}

	// ---- 弾以外の魔法（オーブ・落雷・魔法陣）----
	weapons_.Update(player_, enemies_.data(), kEnemyMax, &boss_);
	for (const Weapons::Hit& hit : weapons_.GetHits()) {
		if (hit.enemy) {
			if (hit.slow > 0 && hit.enemy->IsAlive()) {
				hit.enemy->Slow(hit.slow); // 氷の槍
			}
			HitEnemy(*hit.enemy, hit.damage, hit.critical);
		} else if (hit.boss) {
			HitBoss(hit.damage, hit.critical);
		}
	}
	if (weapons_.HasThundered()) {
		// PlaySE(hitSE_, 0.45f); // 旧
		PlaySE(thunderSE_, 0.5f);
	}
	if (weapons_.HasFiredLance()) {
		PlaySE(iceSE_, 0.45f);
	}
	if (weapons_.HasThrownBoomerang()) {
		PlaySE(boomerangSE_, 0.4f);
	}
	if (weapons_.HasPlacedZone()) {
		PlaySE(zoneSE_, 0.4f);
	}
	if (player_.HasRegenerated()) {
		PlaySE(healSE_, 0.4f);
	}

	// ---- ボス ----
	if (boss_.IsAlive()) {
		Boss::Action action = boss_.Update(player_.GetPosition());
		if (action == Boss::Action::Radial) {
			FireRing(boss_.GetPosition(), 16, 0.2f, bossRingAngle_);
			bossRingAngle_ += 0.2f; // 毎回少しずらして、すき間を変える
		} else if (action == Boss::Action::Summon) {
			for (int i = 0; i < 6; i++) {
				float a = 6.2831853f * static_cast<float>(i) / 6.0f;
				SpawnEnemyAt(boss_.GetPosition().x + std::sinf(a) * 3.5f, boss_.GetPosition().z + std::cosf(a) * 3.5f, false, 10 + GetMinutes() * 6, false);
			}
		} else if (action == Boss::Action::ChargeStart) {
			PlaySE(bossChargeSE_, 0.7f);
			Shake(0.25f, 12);
		} else if (action == Boss::Action::Spiral) {
			// 回転弾幕：3方向（怒ると4方向）に少しずつ角度を変えて撃つ
			FireRing(boss_.GetPosition(), boss_.IsEnraged() ? 4 : 3, 0.2f, boss_.GetSpiralAngle());
			if (enemyShotSECooldown_ == 0) {
				PlaySE(enemyShotSE_, 0.25f);
				enemyShotSECooldown_ = 6;
			}
		} else if (action == Boss::Action::Meteor) {
			// 隕石：プレイヤーの足元＋周りに落下地点を出す
			const Vector3& pp = player_.GetPosition();
			SpawnMeteor(pp);
			int extra = boss_.IsEnraged() ? 3 : 1;
			for (int i = 0; i < extra; i++) {
				float ox = (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 10.0f;
				float oz = (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 10.0f;
				SpawnMeteor({pp.x + ox, 0.0f, pp.z + oz});
			}
			PlaySE(bossChargeSE_, 0.4f);
		} else if (action == Boss::Action::Shockwave) {
			// 着地：衝撃波（怒っていると全方位弾も）
			SpawnShockwave(boss_.GetPosition());
			effects_.Spawn(boss_.GetPosition(), 1.0f, 5.0f, 20, texExplosion_, 1.5f);
			PlaySE(bombSE_, 0.7f);
			Shake(0.9f, 25);
			if (boss_.IsEnraged()) {
				FireRing(boss_.GetPosition(), 20, 0.18f, bossRingAngle_);
				bossRingAngle_ += 0.15f;
			}
		} else if (action == Boss::Action::WallBarrage) {
			// 壁ぐるり一斉射撃：闘技場のふちを一周しながらプレイヤーを狙い撃つ
			wallBarrageTimer_ = boss_.IsEnraged() ? 150 : 110;
			wallBarrageT_ = static_cast<float>(rand() % 100) / 100.0f;
			PlaySE(bossChargeSE_, 0.6f);
		} else if (action == Boss::Action::Enrage) {
			// 怒り：雄たけび＋雑魚をたくさん呼ぶ
			PlaySE(bossAppearSE_, 0.9f);
			effects_.Spawn(boss_.GetPosition(), 1.0f, 10.0f, 40, texExplosion_, 2.0f);
			Shake(0.8f, 40);
			wallTimer_ = 30; // 怒ったらすぐ壁も撃ってくる
			for (int i = 0; i < 10; i++) {
				float a = 6.2831853f * static_cast<float>(i) / 10.0f;
				SpawnTypeAt(EnemyType::Fast, boss_.GetPosition().x + std::sinf(a) * 4.0f, boss_.GetPosition().z + std::cosf(a) * 4.0f, HpForType(EnemyType::Fast, false), false, false);
			}
		}
		// 自機の弾との当たり判定
		for (Bullet& b : player_.GetBullets()) {
			if (!b.IsActive() || !boss_.IsAlive()) {
				continue;
			}
			float bx = b.GetPosition().x - boss_.GetPosition().x;
			float bz = b.GetPosition().z - boss_.GetPosition().z;
			float r = boss_.GetRadius() + 0.5f;
			if (bx * bx + bz * bz < r * r) {
				b.OnHit();
				int damage = static_cast<int>(static_cast<float>(10 + rand() % 10 + player_.GetDamageBonus()) * player_.GetDamageRate());
				bool critical = (rand() % 10 == 0);
				if (critical) {
					damage *= 3;
				}
				HitBoss(damage, critical);
			}
		}
		// 体当たり
		// if (boss_.IsAlive() && !player_.IsInvincible()) { // 旧
		if (boss_.IsAlive() && !boss_.IsAirborne() && !player_.IsInvincible()) { // 跳んでいる間は当たらない
			float cx = boss_.GetPosition().x - player_.GetPosition().x;
			float cz = boss_.GetPosition().z - player_.GetPosition().z;
			float r = boss_.GetRadius() + 0.5f;
			if (cx * cx + cz * cz < r * r) {
				PlaySE(damageSE_, 0.6f);
				if (player_.TakeDamage()) {
					// Reset(); // 旧
					GameOver();
					return;
				}
			}
		}
	}

	// ---- 闘技場の壁からの攻撃 ----
	UpdateBossArena();
	// ---- ボスの特殊攻撃（隕石・衝撃波）----
	if (UpdateHazards()) {
		GameOver();
		return;
	}

	// ---- アイテム ----
	items_.Update(player_.GetPosition(), pickedItems_);
	for (ItemType type : pickedItems_) {
		if (type == ItemType::Chest) {
			pendingChoices_++; // 宝箱：スキルを1回選べる
			// PlaySE(burstSE_, 0.6f); // 旧
			PlaySE(chestSE_, 0.7f);
		} else if (type == ItemType::Meat) {
			player_.Heal(3);
			// PlaySE(killSE_, 0.5f); // 旧
			PlaySE(healSE_, 0.6f);
		} else if (type == ItemType::Bomb) {
			UseBomb();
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
				// Reset(); // 旧
				GameOver();
				return;
			}
			if (player_.HasEvaded()) {
				PlaySE(evadeSE_, 0.6f);
			}
		}
	}

	UpdateHud();
}

void GameScene::Draw() {
	Model::PreDraw();

	// model_->Draw(floor_, camera_);
	floorModel_->Draw(floor_, camera_, floorTexture_);
	for (WorldTransform& l : fieldLines_) {
		TexturedCube::Draw(l, camera_, texFieldLine_); // 動ける範囲の縁
	}
	weapons_.DrawGround(camera_); // 床の魔法陣
	for (int i = 0; i < player_.GetHp(); i++) {
		// hpModel_->Draw(hpMarks_[i], camera_); // 旧：木箱のキューブ
		TexturedCube::Draw(hpMarks_[i], camera_, texHpBody_); // プレイヤーの画像を使い回した小さい魔法使い
		TexturedCube::Draw(hpHats_[i], camera_, texHpHat_);
	}
	// 減っているHP（最大HPまでの空き）
	for (int i = player_.GetHp(); i < player_.GetMaxHp(); i++) {
		TexturedCube::Draw(hpMarks_[i], camera_, texHpEmpty_);
	}
	// レベル表示と経験値バー
	// for (int i = 0; i < player_.GetLevel(); i++) { // 旧：レベルの数だけキューブを並べていた（数字表示に変更）
	// 	model_->Draw(levelMarks_[i], camera_);
	// }
	if (expBar_.scale_.x > 0.01f) {
		// model_->Draw(expBar_, camera_); // 旧：テクスチャなし
		TexturedCube::Draw(expBar_, camera_, texExpBar_);
	}
	TexturedCube::Draw(lvLabel_, camera_, texLv_);
	// levelNumber_.Draw(camera_, texWhite_); // 旧：白一色の画像（被弾の点滅と同じもの）
	levelNumber_.Draw(camera_, texLevelNumber_);
	timerMinutes_.Draw(camera_, texWhite_);
	timerSeconds_.Draw(camera_, texWhite_);
	for (WorldTransform& c : timerColon_) {
		TexturedCube::Draw(c, camera_, texWhite_);
	}
	TexturedCube::Draw(assistMark_, camera_, assist_ ? texAssistOn_ : texAssistOff_);

	items_.Draw(camera_);
	player_.Draw(camera_);
	for (Bullet& b : enemyBullets_) {
		b.Draw(camera_);
	}
	for (Enemy& e : enemies_) {
		e.Draw(camera_);
	}
	boss_.Draw(camera_);
	weapons_.Draw(camera_);
	if (bossBattle_) {
		for (WorldTransform& w : walls_) {
			TexturedCube::Draw(w, camera_, texWall_);
		}
		if (boss_.IsAlive()) {
			TexturedCube::Draw(bossBarBack_, camera_, texBarBack_);
			TexturedCube::Draw(bossBar_, camera_, texBossBar_);
		}
	}
	// 壁から飛んでくる弾の予告（赤く光る。発射直前は点滅）
	for (WallShot& w : wallShots_) {
		if (w.active && (w.timer > 12 || (w.timer / 2) % 2 == 0)) {
			TexturedCube::Draw(w.wt, camera_, texBossBar_);
		}
	}
	// ボスの特殊攻撃（隕石の予告・衝撃波の輪）
	for (Hazard& h : hazards_) {
		if (!h.active) {
			continue;
		}
		if (h.ring) {
			TexturedCube::Draw(h.wt, camera_, texLevelUp_);
		} else if (h.timer > 20 || (h.timer / 3) % 2 == 0) { // 落ちる直前は点滅
			TexturedCube::Draw(h.wt, camera_, texBossBar_);
		}
	}
	// 照準（お助けモードOFFのとき、マウスの位置に出す）
	if (!assist_) {
		TexturedCube::Draw(cursorMark_, camera_, texCursor_);
	}
	effects_.Draw(camera_);
	// ダメージ数字は最後（手前）に描く
	damageText_.Draw(camera_);
	// スキル選択はさらに手前
	skillSelect_.Draw(camera_);
	// タイトル・結果画面はさらに手前
	DrawOverlay();

	Model::PostDraw();
}