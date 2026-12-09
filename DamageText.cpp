#include "DamageText.h"
#include "TexturedCube.h"
#include "worldTransformUpdate.h"
#include <cstdlib>

using namespace KamataEngine;

namespace {
// 7セグメントの点灯パターン（bit0:上 bit1:右上 bit2:右下 bit3:下 bit4:左下 bit5:左上 bit6:中央）
const int kDigitMask[10] = {63, 6, 91, 79, 102, 109, 125, 7, 127, 111};

// 各セグメントの位置とサイズ（数字の中心が原点、キューブは半径1なのでscaleは半分の長さ）
struct SegmentShape {
	float x, z, sx, sz;
};
const float kHalfW = 0.25f;
const float kHalfH = 0.5f;
const float kThick = 0.08f;
const SegmentShape kSegment[DamageText::kSegments] = {
    {0.0f, kHalfH, kHalfW, kThick},               // 上
    {kHalfW, kHalfH * 0.5f, kThick, kHalfH * 0.5f},   // 右上
    {kHalfW, -kHalfH * 0.5f, kThick, kHalfH * 0.5f},  // 右下
    {0.0f, -kHalfH, kHalfW, kThick},              // 下
    {-kHalfW, -kHalfH * 0.5f, kThick, kHalfH * 0.5f}, // 左下
    {-kHalfW, kHalfH * 0.5f, kThick, kHalfH * 0.5f},  // 左上
    {0.0f, 0.0f, kHalfW, kThick},                 // 中央
};
const float kDigitSpacing = 0.9f; // 数字どうしの間隔
const int kLifeFrames = 45;
} // namespace

void DamageText::Initialize(Model* model) {
	model_ = model;
	for (Text& t : texts_) {
		for (int d = 0; d < kMaxDigits; d++) {
			for (int s = 0; s < kSegments; s++) {
				t.segments[d][s].Initialize();
			}
		}
		t.active = false;
	}
}

void DamageText::SetTextures(uint32_t normal, uint32_t critical) {
	normalTexture_ = normal;
	criticalTexture_ = critical;
	hasTextures_ = true;
}

void DamageText::Reset() {
	for (Text& t : texts_) {
		t.active = false;
	}
}

void DamageText::Add(const Vector3& position, int value, bool critical) {
	for (Text& t : texts_) {
		if (t.active) {
			continue;
		}
		if (value < 0) {
			value = 0;
		}
		if (value > 999) {
			value = 999;
		}
		// 桁を分解（上の桁から並べる）
		int count = value >= 100 ? 3 : (value >= 10 ? 2 : 1);
		int v = value;
		for (int d = count - 1; d >= 0; d--) {
			t.digits[d] = v % 10;
			v /= 10;
		}
		t.digitCount = count;
		t.size = critical ? 1.7f : 1.0f;
		t.critical = critical;
		// 少し散らして、同じ場所に重なり続けないようにする
		t.position = {position.x + ((rand() % 100) / 100.0f - 0.5f) * 1.2f, 3.0f, position.z + 0.8f};
		t.life = kLifeFrames;
		t.age = 0;
		t.active = true;
		return;
	}
	// 空きがなければ今回は出さない（大量撃破時の負荷対策）
}

void DamageText::Update() {
	for (Text& t : texts_) {
		if (!t.active) {
			continue;
		}
		if (--t.life <= 0) {
			t.active = false;
			continue;
		}
		t.age++;
		t.position.z += 0.05f; // 画面の上方向へ浮かぶ

		// 出始めはポンと大きく、消える直前は縮む
		float s = t.size;
		if (t.age < 6) {
			s *= 1.0f + 0.6f * (1.0f - t.age / 6.0f);
		}
		if (t.life < 10) {
			s *= t.life / 10.0f;
		}

		for (int d = 0; d < t.digitCount; d++) {
			float cx = t.position.x + (d - (t.digitCount - 1) * 0.5f) * kDigitSpacing * s;
			int mask = kDigitMask[t.digits[d]];
			for (int i = 0; i < kSegments; i++) {
				if (!(mask & (1 << i))) {
					continue;
				}
				WorldTransform& wt = t.segments[d][i];
				wt.translation_ = {cx + kSegment[i].x * s, t.position.y, t.position.z + kSegment[i].z * s};
				wt.scale_ = {kSegment[i].sx * s, kThick * s, kSegment[i].sz * s};
				WorldTransformUpdate(wt);
			}
		}
	}
}

void DamageText::Draw(const Camera& camera) {
	for (Text& t : texts_) {
		if (!t.active) {
			continue;
		}
		for (int d = 0; d < t.digitCount; d++) {
			int mask = kDigitMask[t.digits[d]];
			for (int i = 0; i < kSegments; i++) {
				if (mask & (1 << i)) {
					// model_->Draw(t.segments[d][i], camera); // 旧：モデルのまま（木箱の模様だった）
					if (hasTextures_) {
						TexturedCube::Draw(t.segments[d][i], camera, t.critical ? criticalTexture_ : normalTexture_);
					} else {
						model_->Draw(t.segments[d][i], camera);
					}
				}
			}
		}
	}
}
