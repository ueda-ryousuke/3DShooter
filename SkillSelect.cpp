#include "SkillSelect.h"
#include "TexturedCube.h"
#include "worldTransformUpdate.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

namespace {
const float kCardHalfW = 3.2f;   // カードの横幅の半分
const float kCardHalfH = 4.2f;   // カードの縦幅の半分
const float kCardSpacing = 8.0f; // カードどうしの間隔
const float kCardZ = 0.6f;       // カードの中心（少し上に寄せて、下に星を並べる）
const int kInputWait = 15;       // 開いてすぐの誤操作を防ぐ待ち時間
} // namespace

void SkillSelect::Initialize(Model* model) {
	model_ = model;
	for (int i = 0; i < Skill::kCount; i++) {
		SkillId id = static_cast<SkillId>(i);
		cardTexture_[i] = TexturedCube::Load(Skill::CardTexture(id));
		const char* ex = Skill::EvolvedCardTexture(id);
		hasEvolveTexture_[i] = (ex != nullptr);
		if (ex) {
			evolveTexture_[i] = TexturedCube::Load(ex);
		}
	}
	healTexture_ = TexturedCube::Load("card_heal.png");
	panelTexture_ = TexturedCube::Load("panel.png");
	cursorTexture_ = TexturedCube::Load("cursor.png");
	starTexture_ = TexturedCube::Load("star.png");
	starEmptyTexture_ = TexturedCube::Load("star_empty.png");

	panel_.Initialize();
	cursorFrame_.Initialize();
	for (int c = 0; c < kChoiceMax; c++) {
		cards_[c].Initialize();
		for (int s = 0; s < Skill::kLevelMax; s++) {
			stars_[c][s].Initialize();
		}
	}
	open_ = false;
}

void SkillSelect::Open(const Player& player) {
	count_ = 0;
	// 進化できるものがあれば1枚目に必ず出す
	for (int i = 0; i < Skill::kCount && count_ < kChoiceMax; i++) {
		SkillId id = static_cast<SkillId>(i);
		if (player.CanEvolve(id) && hasEvolveTexture_[i]) {
			choices_[count_].id = id;
			choices_[count_].evolve = true;
			choices_[count_].heal = false;
			nextLevel_[count_] = Skill::kLevelMax;
			count_++;
			break;
		}
	}
	// 残りは「まだ最大レベルでないスキル」からランダム
	SkillId pool[Skill::kCount];
	int poolCount = 0;
	for (int i = 0; i < Skill::kCount; i++) {
		SkillId id = static_cast<SkillId>(i);
		if (player.GetSkillLevel(id) < Skill::kLevelMax && !player.IsEvolved(id)) {
			pool[poolCount++] = id;
		}
	}
	// シャッフル
	for (int i = poolCount - 1; i > 0; i--) {
		int j = rand() % (i + 1);
		SkillId t = pool[i];
		pool[i] = pool[j];
		pool[j] = t;
	}
	for (int i = 0; i < poolCount && count_ < kChoiceMax; i++) {
		choices_[count_].id = pool[i];
		choices_[count_].evolve = false;
		choices_[count_].heal = false;
		nextLevel_[count_] = player.GetSkillLevel(pool[i]) + 1;
		count_++;
	}
	// 全部最大なら回復だけ
	if (count_ == 0) {
		choices_[0].heal = true;
		choices_[0].evolve = false;
		nextLevel_[0] = 0;
		count_ = 1;
	}
	cursor_ = 0;
	age_ = 0;
	open_ = true;
	Layout();
}

void SkillSelect::Layout() {
	// 出始めはポンと大きくなる
	float pop = age_ < 10 ? static_cast<float>(age_) / 10.0f : 1.0f;
	float bob = std::sinf(static_cast<float>(age_) * 0.15f) * 0.15f;

	panel_.translation_ = {0.0f, kCardY - 0.5f, 0.0f};
	panel_.scale_ = {13.5f, 0.05f, 6.8f};
	WorldTransformUpdate(panel_);

	for (int c = 0; c < count_; c++) {
		float x = (static_cast<float>(c) - static_cast<float>(count_ - 1) * 0.5f) * kCardSpacing;
		bool selected = (c == cursor_);
		float s = pop * (selected ? 1.08f : 0.95f);
		WorldTransform& card = cards_[c];
		card.translation_ = {x, kCardY + (selected ? 0.3f : 0.0f), kCardZ + (selected ? bob : 0.0f)};
		card.scale_ = {kCardHalfW * s, 0.1f, kCardHalfH * s};
		card.rotation_.y = kCardRotateY;
		WorldTransformUpdate(card);

		if (selected) {
			// 選んでいるカードの後ろに少し大きい枠
			cursorFrame_.translation_ = {x, kCardY + 0.1f, card.translation_.z};
			cursorFrame_.scale_ = {kCardHalfW * s + 0.25f, 0.05f, kCardHalfH * s + 0.25f};
			WorldTransformUpdate(cursorFrame_);
		}

		// カードの下に星（選ぶと何レベルになるか）
		for (int st = 0; st < Skill::kLevelMax; st++) {
			WorldTransform& wt = stars_[c][st];
			wt.translation_ = {x + (static_cast<float>(st) - 2.0f) * 1.0f, kCardY, kCardZ - kCardHalfH - 0.9f};
			wt.scale_ = {0.35f * pop, 0.05f, 0.35f * pop};
			wt.rotation_.y = 0.785f; // ひし形に見せる
			WorldTransformUpdate(wt);
		}
	}
}

bool SkillSelect::Update(Input* input, const Vector3& mouse, bool click, SkillChoice& result) {
	if (!open_) {
		return false;
	}
	age_++;
	bool decide = false;
	const int prevCursor = cursor_;
	if (age_ > kInputWait) {
		// キーボード
		if (input->TriggerKey(DIK_A) || input->TriggerKey(DIK_LEFT)) {
			cursor_ = (cursor_ + count_ - 1) % count_;
		}
		if (input->TriggerKey(DIK_D) || input->TriggerKey(DIK_RIGHT)) {
			cursor_ = (cursor_ + 1) % count_;
		}
		if (input->TriggerKey(DIK_1) && count_ >= 1) {
			cursor_ = 0;
			decide = true;
		}
		if (input->TriggerKey(DIK_2) && count_ >= 2) {
			cursor_ = 1;
			decide = true;
		}
		if (input->TriggerKey(DIK_3) && count_ >= 3) {
			cursor_ = 2;
			decide = true;
		}
		if (input->TriggerKey(DIK_SPACE) || input->TriggerKey(DIK_RETURN)) {
			decide = true;
		}
		// マウス：カードの上にあればそれを選択、クリックで決定
		for (int c = 0; c < count_; c++) {
			float dx = std::fabsf(mouse.x - cards_[c].translation_.x);
			float dz = std::fabsf(mouse.z - cards_[c].translation_.z);
			if (dx < kCardHalfW && dz < kCardHalfH) {
				cursor_ = c;
				if (click) {
					decide = true;
				}
			}
		}
	}
	cursorMoved_ = (cursor_ != prevCursor);
	Layout();
	if (decide) {
		result = choices_[cursor_];
		open_ = false;
		return true;
	}
	return false;
}

void SkillSelect::Draw(const Camera& camera) {
	if (!open_) {
		return;
	}
	TexturedCube::Draw(panel_, camera, panelTexture_);
	TexturedCube::Draw(cursorFrame_, camera, cursorTexture_);
	for (int c = 0; c < count_; c++) {
		const SkillChoice& ch = choices_[c];
		int i = static_cast<int>(ch.id);
		uint32_t tex = cardTexture_[i];
		if (ch.heal) {
			tex = healTexture_;
		} else if (ch.evolve) {
			tex = evolveTexture_[i];
		}
		TexturedCube::Draw(cards_[c], camera, tex);
		if (ch.heal) {
			continue;
		}
		for (int st = 0; st < Skill::kLevelMax; st++) {
			TexturedCube::Draw(stars_[c][st], camera, st < nextLevel_[c] ? starTexture_ : starEmptyTexture_);
		}
	}
}
