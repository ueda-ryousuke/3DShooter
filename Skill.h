#pragma once

// ダダサバ風のスキル定義（武器とパッシブ）
// レベルアップのたびに3択から1つ選んで強化する。武器が最大レベル＋対応するパッシブを持っていると「進化」できる
// ※武器は Power より前に並べる（IsWeapon で判定しているため）
enum class SkillId {
	Shot,      // 魔法弾（最初から持っている。狙った方向へ扇状に撃つ）
	Burst,     // 全方位バースト（周囲360度に貫通弾）
	Orbit,     // 守護オーブ（自分の周りを回る魔法球）
	Thunder,   // 落雷（近くの敵にランダムで雷）
	Zone,      // 炎の魔法陣（足元にダメージ床を置く）
	IceLance,  // 氷の槍（敵に向かって貫通する槍。当たった敵は遅くなる）
	Boomerang, // ブーメラン（向いている方向へ飛んで戻ってくる刃）
	Power,     // 魔力増幅（パッシブ：全攻撃のダメージUP）
	Rapid,     // 高速詠唱（パッシブ：全スキルのクールタイム短縮）
	Speed,     // 疾風の靴（パッシブ：移動速度UP）
	Vitality,  // 生命の加護（パッシブ：最大HP+2）
	Wisdom,    // 知恵の書（パッシブ：経験値UP）
	Regen,     // 再生の泉（パッシブ：時間でHP回復）
	Armor,     // 守りの指輪（パッシブ：一定確率で被弾を無効）
	Count,
};

namespace Skill {
constexpr int kCount = static_cast<int>(SkillId::Count);
constexpr int kLevelMax = 5; // 各スキルの最大レベル

// inline bool IsWeapon(SkillId id) { return static_cast<int>(id) <= static_cast<int>(SkillId::Zone); } // 旧：武器5種
inline bool IsWeapon(SkillId id) { return static_cast<int>(id) <= static_cast<int>(SkillId::Boomerang); }

// 進化に必要なパッシブ（進化のない武器は Count）
inline SkillId EvolvePartner(SkillId weapon) {
	switch (weapon) {
	case SkillId::Shot:
		return SkillId::Power; // 魔法弾 + 魔力増幅 → アークミサイル
	case SkillId::Burst:
		return SkillId::Regen; // 全方位バースト + 再生の泉 → スーパーノヴァ
	case SkillId::Orbit:
		return SkillId::Speed; // 守護オーブ + 疾風の靴 → 星環
	case SkillId::Thunder:
		return SkillId::Rapid; // 落雷 + 高速詠唱 → 天雷
	case SkillId::Zone:
		return SkillId::Vitality; // 炎の魔法陣 + 生命の加護 → 煉獄の衣
	case SkillId::IceLance:
		return SkillId::Armor; // 氷の槍 + 守りの指輪 → 氷河の槍
	case SkillId::Boomerang:
		return SkillId::Wisdom; // ブーメラン + 知恵の書 → 双月輪
	default:
		return SkillId::Count;
	}
}

// スキル選択カードの画像（Resources の直下に置く。ファイル名は card_〇〇.png）
inline const char* CardTexture(SkillId id) {
	switch (id) {
	case SkillId::Shot:
		return "card_shot.png";
	case SkillId::Burst:
		return "card_burst.png";
	case SkillId::Orbit:
		return "card_orbit.png";
	case SkillId::Thunder:
		return "card_thunder.png";
	case SkillId::Zone:
		return "card_zone.png";
	case SkillId::IceLance:
		return "card_ice.png";
	case SkillId::Boomerang:
		return "card_boomerang.png";
	case SkillId::Power:
		return "card_power.png";
	case SkillId::Rapid:
		return "card_rapid.png";
	case SkillId::Speed:
		return "card_speed.png";
	case SkillId::Vitality:
		return "card_vitality.png";
	case SkillId::Wisdom:
		return "card_wisdom.png";
	case SkillId::Regen:
		return "card_regen.png";
	case SkillId::Armor:
		return "card_armor.png";
	default:
		return "card_heal.png";
	}
}

// 進化カードの画像（進化のない武器は nullptr）
inline const char* EvolvedCardTexture(SkillId id) {
	switch (id) {
	case SkillId::Shot:
		return "card_shot_ex.png";
	case SkillId::Burst:
		return "card_burst_ex.png";
	case SkillId::Orbit:
		return "card_orbit_ex.png";
	case SkillId::Thunder:
		return "card_thunder_ex.png";
	case SkillId::Zone:
		return "card_zone_ex.png";
	case SkillId::IceLance:
		return "card_ice_ex.png";
	case SkillId::Boomerang:
		return "card_boomerang_ex.png";
	default:
		return nullptr;
	}
}
} // namespace Skill
