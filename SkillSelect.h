#pragma once
#include "KamataEngine.h"
#include "Player.h"
#include "Skill.h"

// 選ばれた結果
struct SkillChoice {
	SkillId id = SkillId::Shot;
	bool evolve = false; // 進化
	bool heal = false;   // 取れるスキルが残っていないときの「回復」
};

// レベルアップ時のスキル3択（ダダサバ風）
// カードは画面の手前（カメラに近い高さ）に置いた薄いキューブに、スキルの画像を貼って表示する
// 操作：1/2/3キー、A/D(←/→)で選んで SPACE/Enter、またはマウスでクリック
class SkillSelect {
public:
	static constexpr int kChoiceMax = 3;
	static constexpr float kCardY = 10.0f; // カードを置く高さ（カメラは y=40）
	// カードの画像が逆さま・横向きに見えたら、ここを 3.1415927f（180度）や 1.5707963f（90度）に変える
	static constexpr float kCardRotateY = 0.0f;

	void Initialize(KamataEngine::Model* model);
	// 候補を作って表示を開始
	void Open(const Player& player);
	void Close() { open_ = false; }
	// 選ばれたら true を返して result に入れる
	// mouse: カードの高さでのマウスのワールド座標 / click: 左クリックしたか
	bool Update(KamataEngine::Input* input, const KamataEngine::Vector3& mouse, bool click, SkillChoice& result);
	void Draw(const KamataEngine::Camera& camera);
	bool IsOpen() const { return open_; }
	// このフレームにカーソルが動いたか（効果音用）
	bool HasCursorMoved() const { return cursorMoved_; }

private:
	void Layout();

	KamataEngine::Model* model_ = nullptr; // 所有しない
	uint32_t cardTexture_[Skill::kCount] = {};
	uint32_t evolveTexture_[Skill::kCount] = {};
	bool hasEvolveTexture_[Skill::kCount] = {};
	uint32_t healTexture_ = 0;
	uint32_t panelTexture_ = 0;
	uint32_t cursorTexture_ = 0;
	uint32_t starTexture_ = 0;
	uint32_t starEmptyTexture_ = 0;

	KamataEngine::WorldTransform panel_;
	KamataEngine::WorldTransform cursorFrame_;
	KamataEngine::WorldTransform cards_[kChoiceMax];
	KamataEngine::WorldTransform stars_[kChoiceMax][Skill::kLevelMax];

	SkillChoice choices_[kChoiceMax];
	int nextLevel_[kChoiceMax] = {}; // 選ぶと何レベルになるか（星の数）
	int count_ = 0;
	int cursor_ = 0;
	int age_ = 0;
	bool open_ = false;
	bool cursorMoved_ = false;
};
