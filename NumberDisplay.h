#pragma once
#include "KamataEngine.h"

// HUD用の数字表示（タイマーやレベル）。DamageText と同じくキューブを7セグメント状に並べる
// こちらは消えずに表示し続ける
class NumberDisplay {
public:
	static constexpr int kMaxDigits = 4;
	static constexpr int kSegments = 7;

	void Initialize(KamataEngine::Model* model);
	// value を position（中心）に size の大きさで表示。minDigits 桁に満たないときは0で埋める（例：秒の "05"）
	void Set(int value, const KamataEngine::Vector3& position, float size, int minDigits = 1);
	void Draw(const KamataEngine::Camera& camera, uint32_t texture);

private:
	KamataEngine::Model* model_ = nullptr; // 所有しない
	int digits_[kMaxDigits] = {};
	int digitCount_ = 0;
	KamataEngine::WorldTransform segments_[kMaxDigits][kSegments];
};
