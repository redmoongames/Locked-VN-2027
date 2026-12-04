#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vz {

enum class EnemyKind { Empty, Crawler, TwoHeaded, Wisp, HornedBeast, Blob, Lurker, Spider, Serpent, Bat, Antler, Braid, Sleeves };
enum class EnemyTier { Normal, Legendary };
enum class MemoryDropKind { None, Small, Medium, Large, Star };

struct EnemyLunge {
 float distance = 0.f, duration = 0.f;
};

struct EnemyProfile {
 const char* sprite;
 int health;
 float patrolSpeed, pursuitSpeed, sightRange;
 float attackStartRange, attackRadius, windup, recovery;
 int damage;
 std::array<int, 3> orbChances; // Percentages for small, medium and large.
 EnemyLunge lunge{};
 float fleeSpeedTiles = 0.f;
 float playerSpeedRatio = 0.f;
 int extraFrames = 0;
};

inline constexpr int serpentRiseFrames = 6;
inline constexpr std::array enemyProfiles{
 EnemyProfile{"monsters/crawler_corridor.png", 2, 25.f, 42.f, 60.f, 17.f, 22.f, .43f, .72f, 1, {18, 1, 0}, {}, 5.2f},
 EnemyProfile{"monsters/two_headed_corridor.png", 3, 20.f, 32.f, 64.f, 22.f, 25.f, .58f, 1.15f, 1, {21, 5, 0}},
 EnemyProfile{"monsters/wisp_corridor.png", 2, 22.f, 34.f, 76.f, 65.f, 13.f, .78f, 1.28f, 1, {12, 10, 1}, {}, 5.5f},
 EnemyProfile{"monsters/horned_beast_corridor.png", 4, 16.f, 24.f, 74.f, 53.f, 11.f, .72f, 1.34f, 2, {14, 10, 4}, {60.f, .34f}},
 EnemyProfile{"monsters/blob_corridor.png", 2, 0.f, 20.f, 54.f, 13.f, 16.f, .60f, .85f, 1, {}},
 EnemyProfile{"monsters/lurker_corridor.png", 1, 0.f, 28.f, 26.f, 24.f, 9.f, .42f, .70f, 1, {}, {24.f, .22f}, 0.f, 0.f, 2},
 EnemyProfile{"monsters/spider_corridor.png", 3, 26.f, 0.f, 80.f, 28.f, 13.f, .48f, .95f, 1, {19, 5, 0}, {28.f, .22f}, 0.f, 1.10f},
 EnemyProfile{"monsters/serpent_corridor.png", 3, 23.f, 0.f, 112.f, 0.f, 0.f, .48f, 1.20f, 1, {18, 6, 1}, {}, 0.f, 1.15f, serpentRiseFrames},
 EnemyProfile{"monsters/bat_corridor.png", 1, 0.f, 55.f, 80.f, 8.f, 8.f, 0.f, 0.f, 1, {8, 0, 0}},
 EnemyProfile{"monsters/antler_figure_corridor.png", 4, 17.f, 25.f, 80.f, 25.f, 32.f, .68f, 1.25f, 2, {16, 10, 4}},
 EnemyProfile{"monsters/braid_corridor.png", 5, 0.f, 33.f, 0.f, 26.f, 33.f, .62f, 1.40f, 1, {}, {}, 0.f, 0.f, 8},
 EnemyProfile{"monsters/sleeves_corridor.png", 6, 0.f, 21.f, 0.f, 52.f, 9.f, .68f, 1.60f, 1, {}, {}, 0.f, 0.f, 8},
};

inline constexpr bool charges(EnemyKind kind) {
 return kind == EnemyKind::HornedBeast;
}

inline constexpr int tier_multiplier(EnemyTier tier) { return tier == EnemyTier::Legendary ? 2 : 1; }
inline constexpr bool legendary_floor(std::uint64_t depth) { return depth > 0 && depth % 10 == 0; }
inline constexpr bool room_miniboss(EnemyKind kind) { return kind == EnemyKind::Braid || kind == EnemyKind::Sleeves; }

inline constexpr EnemyKind hall_enemy_kind(std::string_view kind) {
 if (kind == "crawler") return EnemyKind::Crawler;
 if (kind == "wisp") return EnemyKind::Wisp;
 if (kind == "lurker") return EnemyKind::Lurker;
 if (kind == "bat") return EnemyKind::Bat;
 if (kind == "blob") return EnemyKind::Blob;
 if (kind == "braid") return EnemyKind::Braid;
 if (kind == "sleeves") return EnemyKind::Sleeves;
 return EnemyKind::Empty;
}

inline constexpr const EnemyProfile& enemy_profile(EnemyKind kind) {
 return enemyProfiles[static_cast<std::size_t>(kind) - 1];
}

inline constexpr auto dungeon_roster(std::uint64_t depth) {
 using enum EnemyKind;
 if (legendary_floor(depth)) return std::array{HornedBeast, Empty, Empty, Empty};
 constexpr EnemyKind tiers[][4] = {
  {Crawler, TwoHeaded, Empty, Empty},
  {TwoHeaded, Wisp, Crawler, Empty},
  {HornedBeast, Crawler, Blob, Empty},
  {Crawler, Bat, Spider, Empty},
  {Serpent, TwoHeaded, Lurker, Wisp},
  {Antler, Blob, TwoHeaded, Spider},
  {Crawler, HornedBeast, Serpent, TwoHeaded},
  {Antler, Spider, Bat, Wisp},
  {HornedBeast, Serpent, Antler, Spider},
  {Crawler, Serpent, Spider, Blob},
  {Antler, Wisp, TwoHeaded, Lurker},
  {HornedBeast, Bat, Blob, Wisp},
 };
 if (depth == 0) return std::array{Empty, Empty, Empty, Empty};
 const auto& tier = tiers[depth < 7 ? depth - 1 : 6 + (depth - 7) % 6];
 return std::array{tier[0], tier[1], tier[2], tier[3]};
}

inline constexpr MemoryDropKind memory_drop(EnemyKind kind, int roll) {
 const auto& chances = enemy_profile(kind).orbChances;
 if (roll < chances[0]) return MemoryDropKind::Small;
 if (roll < chances[0] + chances[1]) return MemoryDropKind::Medium;
 if (roll < chances[0] + chances[1] + chances[2]) return MemoryDropKind::Large;
 return MemoryDropKind::None;
}

} // namespace vz
