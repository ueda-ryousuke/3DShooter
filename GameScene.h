#pragma once
#include "Boss.h"
#include "Bullet.h"
#include "Effect.h"
#include "DamageText.h"
#include "Enemy.h"
#include "Item.h"
#include "KamataEngine.h"
#include "NumberDisplay.h"
#include "Player.h"
#include "SkillSelect.h"
#include "Weapons.h"
#include <array>
#include <vector>

// ゲーム全体の管理：カメラ・床・HP表示、敵の出現、当たり判定
class GameScene {
public:
	~GameScene();
	void Initialize();
	void Update();
	void Draw();

private:
	static constexpr int kEnemyMax = 160; // 大量の敵（無双用）
	// static constexpr int kEnemyBulletMax = 96; // 旧：ボスの回転弾幕で足りなくなる
	static constexpr int kEnemyBulletMax = 256;

	// ---- ステージの流れ（ダダサバ風）----
	static constexpr int kFps = 60;
	static constexpr int kBossFirstFrame = kFps * 60 * 3; // 最初のボスが出る時間（3分）
	static constexpr int kBossInterval = kFps * 60 * 3;   // ボスを倒してから次のボスまで（3分）
	static constexpr int kEliteInterval = kFps * 40;      // エリートが出る間隔（40秒）
	static constexpr float kArenaHalfX = 11.0f;           // ボス戦の闘技場の広さ（半分）
	static constexpr float kArenaHalfZ = 8.0f;
	static constexpr int kWaveInterval = kFps * 60;       // 包囲ウェーブの間隔（1分）
	static constexpr int kWaveFirstFrame = kFps * 50;     // 最初の包囲ウェーブ（50秒）
	// static constexpr int kBossHp = 100000;                // ボスのHP（弱すぎたので約12倍に。ここで調整できる）
	static constexpr int kBossHp = 400000;                // ボスのHP（ここで調整できる）
	static constexpr int kBossHpGrow = 60000;             // 2体目以降に増えるHP

	// 画面の流れ：タイトル → プレイ → 負け or 勝ち → リトライ
	enum class Phase {
		Title,   // タイトル
		Playing, // プレイ中
		Lose,    // 負け（HPが0）
		Win,     // 勝ち（ボスを倒した）
	};

	void Reset();
	void SpawnEnemy();
	void EnemyShoot(const Enemy& enemy);
	// 効果音を鳴らす（鳴らしすぎ防止のため間隔を空けるものがある）
	void PlaySE(uint32_t handle, float volume);

	// 敵にダメージを与える（数字・音・ノックバック、倒したら経験値とドロップ）
	void HitEnemy(Enemy& enemy, int damage, bool critical);
	void HitBoss(int damage, bool critical);
	// レベルが上がったときの演出（スキル選択の回数を増やす）
	void OnLevelUp(int levels);
	void ApplyChoice(const SkillChoice& choice);
	// 指定の位置に敵を出す（ボスの召喚、エリート用）
	void SpawnEnemyAt(float x, float z, bool shooter, int hp, bool elite);
	void SpawnElite();
	void StartBoss();
	void EndBoss();
	// 全方位に敵弾を撃つ（ボス用）
	void FireRing(const KamataEngine::Vector3& position, int count, float speed, float offset);
	void UseBomb();
	// 経過分数（敵の強さ・湧く数に使う）
	int GetMinutes() const { return stageFrame_ / (kFps * 60); }
	// マウスなどの画面座標を、高さ planeY の水平面上のワールド座標に変換（真上から見下ろすカメラ用）
	KamataEngine::Vector3 ScreenToWorld(const KamataEngine::Vector2& screen, float planeY) const;
	void UpdateHud();
	// 種類を指定して敵を出す
	void SpawnTypeAt(EnemyType type, float x, float z, int hp, bool elite, bool child);
	// 経過時間に合わせて出す敵の種類を決める（時間がたつほど種類が増える）
	EnemyType PickEnemyType() const;
	// 種類と経過時間からHPを決める
	int HpForType(EnemyType type, bool elite) const;
	// 倒したときの経験値
	int ExpForEnemy(const Enemy& enemy) const;
	// 包囲ウェーブ：プレイヤーを囲むように敵を一気に出す
	void SpawnWave();
	// 自爆した敵の爆発（戻り値 true ならプレイヤーが倒れた）
	bool Explode(const KamataEngine::Vector3& position);
	// HPが0になったとき（効果音を鳴らしてやり直し）
	void GameOver();
	// タイトル・結果画面の更新（戻り値なし。プレイ中以外はこっちだけ動く）
	void UpdateTitle();
	void UpdateResult();
	// 結果画面の数字（時間・レベル・撃破数）を並べる
	void LayoutResult();
	// タイトル・結果画面を一番手前に描く
	void DrawOverlay();
	// ボスの特殊攻撃：隕石（予告 → 落下）と衝撃波（広がる輪）
	void SpawnMeteor(const KamataEngine::Vector3& position);
	void SpawnShockwave(const KamataEngine::Vector3& position);
	// 隕石・衝撃波を動かす（戻り値 true ならプレイヤーが倒れた）
	bool UpdateHazards();
	// ボスの攻撃でプレイヤーにダメージ（戻り値 true なら倒れた）
	bool DamagePlayer();
	// ボス戦の闘技場の演出と、壁からの攻撃
	void UpdateBossArena();
	// 予告つきの弾を予約する（delay フレーム後に position から (vx, vz) で発射）
	void QueueWallShot(const KamataEngine::Vector3& position, float vx, float vz, int delay);
	// 壁から一列に弾を撃つ（すき間あり）。side: 0=上 1=下 2=左 3=右
	void WallCurtain(int side);
	// 闘技場のふち上の点（t は 0〜1 で一周）
	KamataEngine::Vector3 ArenaPerimeterPoint(float t) const;
	// 画面を揺らす
	void Shake(float power, int frames);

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
	// 追加の効果音
	uint32_t levelUpSE_ = 0;
	uint32_t selectSE_ = 0;
	uint32_t cursorSE_ = 0;
	uint32_t thunderSE_ = 0;
	uint32_t iceSE_ = 0;
	uint32_t boomerangSE_ = 0;
	uint32_t zoneSE_ = 0;
	uint32_t chestSE_ = 0;
	uint32_t healSE_ = 0;
	uint32_t bombSE_ = 0;
	uint32_t explodeSE_ = 0;
	uint32_t bossAppearSE_ = 0;
	uint32_t bossChargeSE_ = 0;
	uint32_t bossDefeatSE_ = 0;
	uint32_t enemyShotSE_ = 0;
	uint32_t eliteSE_ = 0;
	uint32_t waveSE_ = 0;
	uint32_t dashSE_ = 0;
	uint32_t gameOverSE_ = 0;
	uint32_t evadeSE_ = 0;
	int enemyShotSECooldown_ = 0;
	int dashSECooldown_ = 0;
	int explodeSECooldown_ = 0;

	DamageText damageText_;
	KamataEngine::Model* model_ = nullptr; // 全オブジェクトで共有する仮モデル（ダメージ数字用に残している）
	KamataEngine::Camera camera_;

	KamataEngine::WorldTransform floor_;
	// KamataEngine::WorldTransform hpMarks_[Player::kHpMax]; // 旧：最大HPは10で固定だった
	KamataEngine::WorldTransform hpMarks_[Player::kHpLimit];     // 画面上部のHP表示(キューブ)
	KamataEngine::WorldTransform hpHats_[Player::kHpLimit];      // HP表示の帽子（HPを小さい魔法使いで表示する）
	float hudHalfX_ = 29.0f; // 画面に映っている範囲（半分）。UIを画面の端に合わせて置くのに使う
	float hudHalfZ_ = 16.5f;
	KamataEngine::WorldTransform levelMarks_[Player::kLevelMax]; // 画面右上のレベル表示(キューブの数 = レベル) ※今は数字表示に変更
	KamataEngine::WorldTransform expBar_;                        // 画面下の経験値バー（たまるほど右へ伸びる）

	Player player_;
	std::array<Enemy, kEnemyMax> enemies_;
	std::array<Bullet, kEnemyBulletMax> enemyBullets_;

	int spawnTimer_ = 0;
	int score_ = 0;

	// ---- ダダサバ風の追加 ----
	Weapons weapons_;          // オーブ・落雷・魔法陣
	Boss boss_;                // ボス
	ItemManager items_;        // 宝箱・肉・爆弾
	SkillSelect skillSelect_;  // レベルアップ時の3択
	std::vector<ItemType> pickedItems_;
	EffectManager effects_;    // 撃破・爆発・レベルアップの演出
	int waveTimer_ = 0;
	int waveCount_ = 0;

	int pendingChoices_ = 0;   // まだ選んでいないスキル選択の回数
	int stageFrame_ = 0;       // 経過フレーム
	int nextBossFrame_ = kBossFirstFrame;
	int bossCount_ = 0;        // 倒したボスの数（次のボスが強くなる）
	int eliteTimer_ = 0;
	bool bossBattle_ = false;
	float bossRingAngle_ = 0.0f;
	bool assist_ = false;      // お助けモード（TABで切り替え。ONなら一番近い敵を自動で狙う）
	Phase phase_ = Phase::Title;
	bool debugMode_ = false;   // デバッグモード（Shift+F3 で切り替え。ONにするたびにスキルを10回選べる）
	static constexpr int kDebugChoices = 10;
	int phaseTimer_ = 0;       // 画面が切り替わってからのフレーム（すぐ押して飛ばさないように）

	// タイトル・結果画面
	KamataEngine::WorldTransform overlayPanel_;
	KamataEngine::WorldTransform resultColon_[2];
	NumberDisplay resultMinutes_;
	NumberDisplay resultSeconds_;
	NumberDisplay resultLevel_;
	NumberDisplay resultKills_;
	// ボスの特殊攻撃
	struct Hazard {
		bool active = false;
		bool ring = false; // false: 隕石 / true: 衝撃波
		KamataEngine::Vector3 position{};
		float radius = 0.0f;
		int timer = 0;
		bool hit = false; // 衝撃波は1回だけ当たる
		KamataEngine::WorldTransform wt;
		bool initialized = false;
	};
	static constexpr int kHazardMax = 24;
	// 闘技場
	float arenaMinX_ = 0.0f;
	float arenaMaxX_ = 0.0f;
	float arenaMinZ_ = 0.0f;
	float arenaMaxZ_ = 0.0f;
	int wallRise_ = 0;           // 壁がせり上がる演出のフレーム
	int wallTimer_ = 0;          // 壁からの定期攻撃
	int wallBarrageTimer_ = 0;   // 壁ぐるり一斉射撃の残りフレーム
	float wallBarrageT_ = 0.0f;  // 一斉射撃で今撃っている場所（ふちを一周）
	struct WallShot {
		bool active = false;
		int timer = 0; // 発射までのフレーム（この間は赤い予告が光る）
		KamataEngine::Vector3 position{};
		float vx = 0.0f;
		float vz = 0.0f;
		KamataEngine::WorldTransform wt;
		bool initialized = false;
	};
	static constexpr int kWallShotMax = 96;
	WallShot wallShots_[kWallShotMax];
	// 画面の揺れ
	KamataEngine::Vector3 cameraBase_{};
	int shakeTimer_ = 0;
	int shakeFrames_ = 1;
	float shakePower_ = 0.0f;
	Hazard hazards_[kHazardMax];
	uint32_t texTitle_ = 0;
	uint32_t texLose_ = 0;
	uint32_t texWin_ = 0;

	// HUD
	NumberDisplay levelNumber_;
	NumberDisplay timerMinutes_;
	NumberDisplay timerSeconds_;
	KamataEngine::WorldTransform lvLabel_;      // 「Lv」の札
	KamataEngine::WorldTransform timerColon_[2];
	KamataEngine::WorldTransform assistMark_;   // お助けモード ON/OFF の札
	KamataEngine::WorldTransform bossBarBack_;  // ボスHPバー（背景）
	KamataEngine::WorldTransform bossBar_;      // ボスHPバー（中身）
	KamataEngine::WorldTransform walls_[4];     // ボス戦の闘技場の壁
	KamataEngine::WorldTransform cursorMark_;   // マウスカーソルの位置（照準）
	KamataEngine::WorldTransform fieldLines_[4]; // 動ける範囲の縁の線（床の上に置く）

	uint32_t texWhite_ = 0;      // 被弾の点滅・数字
	uint32_t texElite_ = 0;
	uint32_t texBoss_ = 0;
	uint32_t texExpBar_ = 0;
	uint32_t texBossBar_ = 0;
	uint32_t texBarBack_ = 0;
	uint32_t texHpEmpty_ = 0;
	uint32_t texWall_ = 0;
	uint32_t texAssistOn_ = 0;
	uint32_t texAssistOff_ = 0;
	uint32_t texLv_ = 0;
	uint32_t texLevelNumber_ = 0; // 右上のレベルの数字（金色）
	uint32_t texCursor_ = 0;
	uint32_t texFieldLine_ = 0;
	uint32_t texHpBody_ = 0; // HP表示：プレイヤーの体の画像を使い回す
	uint32_t texHpHat_ = 0;  // HP表示：プレイヤーの帽子の画像を使い回す
	uint32_t texPuff_ = 0;      // 撃破の煙
	uint32_t texExplosion_ = 0; // 爆発
	uint32_t texLevelUp_ = 0;   // レベルアップの光
};
