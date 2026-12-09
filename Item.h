#pragma once
#include "KamataEngine.h"
#include <vector>

// 落ちているアイテム
enum class ItemType {
	Chest, // 宝箱：スキルを1回選べる（エリート・ボスが落とす）
	Meat,  // 肉：HP回復
	Bomb,  // 爆弾：画面中の雑魚をまとめて倒す
};

class ItemManager {
public:
	static constexpr int kMax = 32;

	void Initialize(KamataEngine::Model* model);
	void Reset();
	void Spawn(ItemType type, const KamataEngine::Vector3& position);
	// プレイヤーが拾ったアイテムを picked に入れる
	void Update(const KamataEngine::Vector3& playerPosition, std::vector<ItemType>& picked);
	void Draw(const KamataEngine::Camera& camera);

private:
	struct Item {
		bool active = false;
		ItemType type = ItemType::Meat;
		KamataEngine::Vector3 position{};
		int life = 0; // -1 なら消えない（宝箱）
		int age = 0;
		KamataEngine::WorldTransform wt;
	};

	KamataEngine::Model* model_ = nullptr; // 所有しない
	uint32_t chestTexture_ = 0;
	uint32_t meatTexture_ = 0;
	uint32_t bombTexture_ = 0;
	Item items_[kMax];
};
