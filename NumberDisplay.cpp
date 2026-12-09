#include "NumberDisplay.h"
#include "TexturedCube.h"
#include "worldTransformUpdate.h"

using namespace KamataEngine;

namespace {
// 7セグメントの点灯パターン（DamageText と同じ並び）
const int kDigitMask[10] = {63, 6, 91, 79, 102, 109, 125, 7, 127, 111};
struct SegmentShape {
	float x, z, sx, sz;
};
const float kHalfW = 0.25f;
const float kHalfH = 0.5f;
const float kThick = 0.08f;
const SegmentShape kSegment[NumberDisplay::kSegments] = {
    {0.0f, kHalfH, kHalfW, kThick},                   // 上
    {kHalfW, kHalfH * 0.5f, kThick, kHalfH * 0.5f},   // 右上
    {kHalfW, -kHalfH * 0.5f, kThick, kHalfH * 0.5f},  // 右下
    {0.0f, -kHalfH, kHalfW, kThick},                  // 下
    {-kHalfW, -kHalfH * 0.5f, kThick, kHalfH * 0.5f}, // 左下
    {-kHalfW, kHalfH * 0.5f, kThick, kHalfH * 0.5f},  // 左上
    {0.0f, 0.0f, kHalfW, kThick},                     // 中央
};
const float kDigitSpacing = 0.8f;
} // namespace

void NumberDisplay::Initialize(Model* model) {
	model_ = model;
	for (int d = 0; d < kMaxDigits; d++) {
		for (int s = 0; s < kSegments; s++) {
			segments_[d][s].Initialize();
		}
	}
}

void NumberDisplay::Set(int value, const Vector3& position, float size, int minDigits) {
	if (value < 0) {
		value = 0;
	}
	if (value > 9999) {
		value = 9999;
	}
	// 桁数を数える
	int count = 1;
	for (int v = value / 10; v > 0; v /= 10) {
		count++;
	}
	if (count < minDigits) {
		count = minDigits;
	}
	if (count > kMaxDigits) {
		count = kMaxDigits;
	}
	int v = value;
	for (int d = count - 1; d >= 0; d--) {
		digits_[d] = v % 10;
		v /= 10;
	}
	digitCount_ = count;

	for (int d = 0; d < digitCount_; d++) {
		float cx = position.x + (static_cast<float>(d) - static_cast<float>(digitCount_ - 1) * 0.5f) * kDigitSpacing * size;
		for (int i = 0; i < kSegments; i++) {
			WorldTransform& wt = segments_[d][i];
			wt.translation_ = {cx + kSegment[i].x * size, position.y, position.z + kSegment[i].z * size};
			wt.scale_ = {kSegment[i].sx * size, kThick * size, kSegment[i].sz * size};
			WorldTransformUpdate(wt);
		}
	}
}

void NumberDisplay::Draw(const Camera& camera, uint32_t texture) {
	for (int d = 0; d < digitCount_; d++) {
		int mask = kDigitMask[digits_[d]];
		for (int i = 0; i < kSegments; i++) {
			if (mask & (1 << i)) {
				TexturedCube::Draw(segments_[d][i], camera, texture);
			}
		}
	}
}
