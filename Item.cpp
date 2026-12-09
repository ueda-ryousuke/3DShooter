#include "Item.h"
#include "TexturedCube.h"
#include "worldTransformUpdate.h"
#include <cmath>

using namespace KamataEngine;

void ItemManager::Initialize(Model* model) {
	model_ = model;
	chestTexture_ = TexturedCube::Load("chest.png");
	meatTexture_ = TexturedCube::Load("meat.png");
	bombTexture_ = TexturedCube::Load("bomb.png");
	for (Item& item : items_) {
		item.wt.Initialize();
	}
	Reset();
}

void ItemManager::Reset() {
	for (Item& item : items_) {
		item.active = false;
	}
}

void ItemManager::Spawn(ItemType type, const Vector3& position) {
	for (Item& item : items_) {
		if (item.active) {
			continue;
		}
		item.active = true;
		item.type = type;
		item.position = {position.x, 0.0f, position.z};
		item.life = (type == ItemType::Chest) ? -1 : 60 * 20; // 肉と爆弾は20秒で消える
		item.age = 0;
		return;
	}
}

void ItemManager::Update(const Vector3& playerPosition, std::vector<ItemType>& picked) {
	picked.clear();
	for (Item& item : items_) {
		if (!item.active) {
			continue;
		}
		item.age++;
		if (item.life > 0 && --item.life <= 0) {
			item.active = false;
			continue;
		}
		// 拾う
		float dx = item.position.x - playerPosition.x;
		float dz = item.position.z - playerPosition.z;
		float r = (item.type == ItemType::Chest) ? 2.0f : 1.6f;
		if (dx * dx + dz * dz < r * r) {
			picked.push_back(item.type);
			item.active = false;
			continue;
		}
		// ふわふわ回る
		float s = 0.4f;
		if (item.type == ItemType::Chest) {
			s = 0.7f;
		}
		item.wt.translation_ = {item.position.x, 0.3f + std::sinf(static_cast<float>(item.age) * 0.1f) * 0.2f, item.position.z};
		item.wt.scale_ = {s, s * 0.8f, s};
		item.wt.rotation_.y = static_cast<float>(item.age) * 0.03f;
		WorldTransformUpdate(item.wt);
	}
}

void ItemManager::Draw(const Camera& camera) {
	for (Item& item : items_) {
		if (!item.active || item.age == 0) {
			continue;
		}
		// 消える直前の3秒は点滅
		if (item.life > 0 && item.life < 180 && (item.life / 8) % 2 == 0) {
			continue;
		}
		uint32_t tex = meatTexture_;
		if (item.type == ItemType::Chest) {
			tex = chestTexture_;
		} else if (item.type == ItemType::Bomb) {
			tex = bombTexture_;
		}
		TexturedCube::Draw(item.wt, camera, tex);
	}
}
