#pragma once
#include "KamataEngine.h"

// ボス：一定時間ごとに出現。闘技場の中で「追いかける → 突進 / 全方位弾 / 雑魚召喚」をランダムに繰り返す
class Boss {
public:
	// Update の戻り値：GameScene にやってほしい行動
	enum class Action {
		None,
		Radial, // 全方位に弾を撃つ
		Summon, // 周りに雑魚を呼ぶ
		ChargeStart, // 突進を始めた（効果音用）
		Spiral,      // 回転弾幕：GetSpiralAngle() の向きに弾を撃つ
		Meteor,      // 隕石：プレイヤーの周りに落下地点（予告）を出す
		Shockwave,   // 跳んで着地：広がる衝撃波
		Enrage,      // HPが半分を切って怒った（1回だけ）
		WallBarrage, // 闘技場の壁ぐるりからプレイヤーへ一斉射撃
	};

	void Initialize(KamataEngine::Model* model, uint32_t texture, uint32_t flashTexture);
	void Spawn(const KamataEngine::Vector3& position, int hp);
	// ボスが動ける範囲（闘技場）
	void SetArena(float minX, float maxX, float minZ, float maxZ);
	Action Update(const KamataEngine::Vector3& playerPosition);
	void Draw(const KamataEngine::Camera& camera);

	// ダメージを与える。倒れたら true
	bool TakeDamage(int damage);
	void Kill() { alive_ = false; }
	bool IsAlive() const { return alive_; }
	int GetHp() const { return hp_; }
	int GetMaxHp() const { return maxHp_; }
	const KamataEngine::Vector3& GetPosition() const { return position_; }
	float GetRadius() const { return 1.8f; }
	bool IsCharging() const { return state_ == State::Charge; }
	// 跳んでいる最中（体当たり判定なし）
	// bool IsAirborne() const { return state_ == State::Jump; } // 旧
	bool IsAirborne() const { return state_ == State::Jump || state_ == State::Intro; }
	// 怒り状態（HP半分以下。攻撃が激しくなる）
	bool IsEnraged() const { return enraged_; }
	// 回転弾幕の今の角度
	float GetSpiralAngle() const { return spiralAngle_; }

private:
	enum class State {
		Chase,       // ゆっくり追いかける
		ChargeReady, // 突進の溜め（震える）
		Charge,      // 突進
		Radial,      // 全方位弾を数回
		Summon,      // 雑魚を呼ぶ
		Spiral,      // 回転しながら弾をばらまく
		Meteor,      // 隕石を降らせる（予告のあと落ちる）
		Jump,        // プレイヤーのところへ跳んで、着地で衝撃波
		Intro,       // 登場：空から落ちてきて着地
		WallCall,    // 壁に号令をかける（その間は止まって回る）
	};
	// 次の行動をランダムに決める
	void NextState();

	KamataEngine::Model* model_ = nullptr; // 所有しない
	uint32_t texture_ = 0;
	uint32_t flashTexture_ = 0;
	KamataEngine::WorldTransform body_;
	KamataEngine::WorldTransform crown_; // 頭の上の王冠（見た目だけ）
	KamataEngine::Vector3 position_{};   // 当たり判定に使う位置（震えの演出は body_ だけに乗せる）

	State state_ = State::Chase;
	int timer_ = 0;
	int count_ = 0;
	float dirX_ = 0.0f;
	float dirZ_ = 1.0f;
	float spin_ = 0.0f;
	int hp_ = 0;
	int maxHp_ = 1;
	int flashTimer_ = 0;
	bool alive_ = false;
	bool enraged_ = false;
	float spiralAngle_ = 0.0f;
	float jumpFromX_ = 0.0f; // 跳ぶ前の位置
	float jumpFromZ_ = 0.0f;
	float jumpToX_ = 0.0f;   // 着地する位置（跳んだときのプレイヤーの位置）
	float jumpToZ_ = 0.0f;
	float height_ = 0.0f;    // 跳んでいる高さ（見た目だけ）

	float minX_ = -100.0f;
	float maxX_ = 100.0f;
	float minZ_ = -100.0f;
	float maxZ_ = 100.0f;
};
