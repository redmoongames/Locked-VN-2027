#include "Exploration/exploration.h"
#include "Exploration/story_dialogue.h"
#include "Engine/audio.h"
#include "Engine/localization.h"
#include "Engine/preferences.h"
#include "Engine/location_paths.h"
#include "Exploration/camera.h"
#include "Exploration/courtyard_progress.h"
#include "Exploration/dungeon_enemies.h"
#include "Exploration/hoshi_farewell.h"
#include "Exploration/hoshi_repairs.h"
#include "Exploration/inventory_panel.h"
#include "Exploration/mana_animation.h"
#include "Exploration/pixel_ui.h"
#include "Exploration/proximity_fade.h"
#include "Exploration/scene_lighting.h"
#include "json.hpp"
#include "stb_image_write.h"
#include "Engine/ui.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <span>
#include <string_view>
#include <iterator>
#include <map>
#include <numbers>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <vector>
using json=nlohmann::json;
namespace fs=std::filesystem;
namespace vz {
namespace {
struct SpriteLayer { SDL_Texture* texture=nullptr; int crop=64; };
enum MonsterReaction { Contact, Recoil, Settle, Down, Rising, ReactionCount };
enum class AttackPhase { Ready, Windup, FollowUp, Charge, Recover, Flee, Spawn, Return, Bounce, SlowFlight, Sidestep };
enum class SerpentPose { Crawl, Rise, Shoot, Lower };
struct MonsterCombat {
 int health,maxHealth;
 EnemyKind kind=EnemyKind::Crawler;
 EnemyTier tier=EnemyTier::Normal;
 float hitTime=-1.f,patrolDelay=0.f;
 SDL_FPoint knock{};
 AttackPhase phase=AttackPhase::Ready;
 float attackTime=0.f;
 SDL_FPoint attackOrigin{}, attackTarget{};
 bool alerted=false;
 bool crawlerVertical=false;
 SerpentPose serpentPose=SerpentPose::Crawl;
 float serpentRise=0.f;
 SDL_FPoint facing{1.f,0.f};
 std::optional<SDL_FPoint> batHome{};
 float batLostTime=0.f;
 float lightFade=-1.f;

 float duration() const { return health==0?2.10f:0.29f; }
};
int enemyDamage(const MonsterCombat& combat) { return enemy_profile(combat.kind).damage * tier_multiplier(combat.tier); }
struct EnemyShot { SDL_FPoint point, velocity; float lifetime; int damage; };
struct BlobPuddle { SDL_FPoint point; float expiresAt; };
struct CharacterArt { SDL_Texture* body=nullptr; SDL_Texture* eyes=nullptr; };
struct MemoryDrop {
 MemoryDropKind kind;
 SDL_FPoint feet;
 float pickupAt;
 float attractionTime=0.f;
};
struct CharacterFlight {
 float rangeTiles, fps, speedTiles;
 float elapsed = -1.f;
 SDL_FPoint direction{};
};
struct CampaignHaunt {
 bool hoshi;
 float warningTime = -1.f;
 bool pursuing = false;
};
struct DoorLock {
 SDL_Texture* texture;
 int frames;
 bool opened = false;
 float breakTime = 0.f;

 static constexpr float frameSeconds = .075f;

 int frame() const {
  if (!opened) return 0;
  return std::min(frames, 1 + int(breakTime / frameSeconds));
 }
};
struct Object {
 std::string name,type;
 float x=0,y=0,w=0,h=0;
 unsigned gid=0;
 bool visible=true,patrolReverse=false;
 RepairProp repair=RepairProp::None;
 std::map<std::string,json> props;
 std::vector<SpriteLayer> manaLayers;
 CharacterArt art;
 std::optional<MonsterCombat> combat;
 std::optional<CharacterFlight> flight;
 std::optional<CampaignHaunt> haunt;
 std::optional<DoorLock> lock;
 std::vector<SDL_FRect> minibossAreas;
 std::optional<SDL_FRect> encounter;
 SDL_FPoint encounterHome{};
 std::string ghostSpawnRoom;
 bool packGhost = false;
};
struct Layer { std::string name,type; bool visible=true; std::vector<unsigned> data; std::vector<Object> objects; };
struct Tileset { unsigned first=0,count=0,columns=0; int tw=0,th=0,margin=0,spacing=0; std::string image,palette; SDL_Texture* texture=nullptr; };

std::string dialogueAssetPath(std::string path) {
 // Older Tiled maps and campaign scripts may use the previous root or crop folders.
 if (path.starts_with("art/characters/") || path.starts_with("art/Legacy/"))
  path.replace(0, std::string_view("art/").size(), "Visual-Novel/");
 if (path.starts_with("Visual-Novel/characters/")) {
  const auto separator = path.rfind('/');
  const auto directory = std::string_view(path).substr(0, separator + 1);
  if (directory.ends_with("/poses/thigh-up/") || directory.ends_with("/poses/full-body/"))
   path[separator] = '-';
 }
 return path;
}

struct DialogueChoice {
 std::string_view variant = "dialogue";
 std::string_view opening;
 std::string_view followup;
 std::string_view closing;
 std::vector<std::string_view> receipts;
};
struct RadioScript { std::string speaker, text, portrait, sound; float seconds; bool once; std::vector<std::string> followup{}; };
struct RadioPlayback { std::string id; float remaining = 6.f; std::size_t line = 0; };
struct CampaignDialogue {
 std::string node;
 std::vector<std::pair<std::string, std::string>> options;
 std::size_t selected = 0;
 bool choosing = false;
 bool radio = false;
};
constexpr char hoshiFarewellComplete[] = "hoshi_farewell_complete";
enum class FarewellPhase { Opening, Rise, Question, Cover, Silhouette, Fall, Empty, Finale, Save };
struct HoshiFarewell {
 FarewellPhase phase = FarewellPhase::Opening;
 float tick = 0.f;
 bool artReady = false;
 bool admitted = false;
};
enum class ShopVendor { Mari, Hoshi };
struct ShopItem {
 const char* name;
 const char* effect;
 int price;
 const char* upgrade = nullptr;
 std::optional<Provision> provision{};
};
struct ShopVisit {
 ShopVendor vendor;
 std::size_t selected = 0;
 std::string note;
};
constexpr float speedDrinkSeconds = 12.f;
constexpr std::array mariShop{
 ShopItem{source_text("Extra heart"), source_text("+1 max health"), 3, "heart"},
 ShopItem{source_text("Heavy strike"), source_text("+1 melee damage"), 4, "strike_power"},
 ShopItem{source_text("Light boots"), source_text("+10% walking speed"), 3, "walking_speed"},
};
constexpr std::array hoshiShop{
 ShopItem{source_text("Hot meal"), source_text("Restores 2 hearts [H]"), 1, nullptr, Provision::Meal},
 ShopItem{source_text("Ginger punch"), source_text("+25% speed for 12 sec. [R]"), 1, nullptr, Provision::SpeedDrink},
};
std::span<const ShopItem> shopItems(ShopVendor vendor) {
 if (vendor == ShopVendor::Mari) return mariShop;
 return hoshiShop;
}
std::optional<ShopVendor> shopVendor(std::string_view name) {
 if (name == "mari") return ShopVendor::Mari;
 if (name == "hoshi") return ShopVendor::Hoshi;
 return std::nullopt;
}
struct StairFlight {
 int steps, stepHeight;
 float landing, width;

 float pitch() const { return (width - 2.f * landing) / steps; }
 float offset(float position, bool ascending) const {
  const float step = std::clamp((position - landing) / pitch(), 0.f, float(steps));
  const float base = std::floor(step);
  // Move through each riser over a short part of the stride and plant on the tread.
  const float crossing = std::clamp((step - base - .32f) / .36f, 0.f, 1.f);
  return (base + crossing * crossing * (3.f - 2.f * crossing) - (ascending ? steps : 0)) * stepHeight;
 }
};
struct StairWalk {
 int direction;
 float fromX, toX;
};
struct StairTransition {
 std::string room, spawn;
 float elapsed = 0.f;
 bool arriving = false;
 bool deeper = false, defeated = false;
 std::optional<StairWalk> walk{};
 std::uint64_t resumeDepth = 0;
};
struct CameraFocus { SDL_FRect area; float anchorY; };
struct HallGhostPack {
 std::string name;
 SDL_FRect bounds;
 int capacity;
 bool ambush;
 std::size_t firstGhost = 0;
 std::optional<SDL_FPoint> anchor{};
};
struct GhostRetreat {
 float approachTiles, fadeTiles, escapeTiles, speedTiles;
 bool operator==(const GhostRetreat&) const = default;
};
struct GhostPackProfile {
 std::string condition;
 std::array<EnemyKind, 3> roster;
 EnemyKind ambushRear;
 std::optional<GhostRetreat> retreat;
 bool operator==(const GhostPackProfile&) const = default;
};
struct RoomGhostSpawn {
 std::string room;
 int maxCount, chance;
 std::vector<SDL_FRect> areas;
};
struct CombatArea {
 SDL_FRect bounds;
 std::string title, retreatSpawn;
 std::vector<HallGhostPack> packs{};
 std::map<EnemyKind, Object> ghostTypes{};
 bool weakRoster = false;
 std::vector<GhostPackProfile> profiles{};
 std::size_t activeProfile = 0;
 const GhostPackProfile* profile() const {
  return profiles.empty() ? nullptr : &profiles[activeProfile];
 }
};
struct RestorationSection {
 std::string id, room, requirement;
 SDL_FRect bounds;
 int cost;
};
struct DarknessCorridor {
 SDL_FRect bounds;
 float entryEnd, escapeX;
 std::string retrySpawn;
 SDL_Texture* tendrils;
};
struct DarknessPursuit {
 float elapsed, pulsePhase, furthestX;
};
struct TendrilLane {
 float height, reach, phase, arrival;
};
struct TendrilPose {
 SDL_FPoint tip;
 float emergence;
 int frame;
};
constexpr int tendrilWidth = 96, tendrilHeight = 24, tendrilFrames = 8;
constexpr std::array<TendrilLane, 5> tendrilLanes{{
 { .39f, .74f, .2f, 0.f },
 { .60f, 1.f, 2.4f, 0.f },
 { .81f, .88f, 4.1f, 0.f },
 { .49f, .83f, 3.2f, .33f },
 { .73f, .94f, 5.3f, .57f },
}};
constexpr float turn = 2.f * std::numbers::pi_v<float>;
struct Vignette { float opacity, pulseAmplitude; };
constexpr Vignette weakVignette{.50f, 0.f};
constexpr Vignette mediumVignette{.78f, 0.f};
constexpr Vignette heavyVignette{.90f, .024f};
constexpr float vignettePulsePeriod = 6.f;
constexpr float playerLightRadiusTiles = 5.5f;
constexpr float playerLightPulseTiles = .3f;
constexpr float playerLightPulsePeriod = 4.f;
constexpr int wallLightCourses = 3;

SDL_Texture* createPlayerLightMask(SDL_Renderer* renderer) {
 constexpr int halfSize = 64;
 constexpr int size = 2 * halfSize + 1;
 constexpr float brightCore = .55f;
 std::array<Uint8, size * size * 4> pixels{};
 for (int row = 0; row < size; ++row) {
  for (int col = 0; col < size; ++col) {
   const float distance = std::hypot(float(col - halfSize), float(row - halfSize)) / halfSize;
   const float edge = std::clamp((distance - brightCore) / (1.f - brightCore), 0.f, 1.f);
   const float darkness = edge * edge * (3.f - 2.f * edge);
   pixels[4 * (row * size + col) + 3] = Uint8(std::lround(255.f * darkness));
  }
 }
 auto* mask = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, size, size);
 if (mask && SDL_UpdateTexture(mask, nullptr, pixels.data(), size * 4) &&
     SDL_SetTextureBlendMode(mask, SDL_BLENDMODE_BLEND) &&
     SDL_SetTextureScaleMode(mask, SDL_SCALEMODE_LINEAR)) return mask;
 if (mask) SDL_DestroyTexture(mask);
 return nullptr;
}

struct Map { int w=0,h=0,tile=32,playerW=32,playerH=48,footW=14,footH=8,walkFrames=3,idleFrames=1,rows[4]={0,1,2,3}; float speed=0,walkFps=7,idleFps=2,manaWalkCycle=0; bool playerMana=false; std::string playerSprite,playerIdle,playerPalette,playerManaSpec; std::string name; std::vector<int> manaWalk[3]={{48,49,50,48,49,50},{52,53,54,52,53,54},{64,65,66,67,68,69}}; std::vector<SpriteLayer> playerManaLayers; std::vector<Layer> layers; std::vector<Tileset> tiles; std::optional<SDL_FRect> windowRepair; std::vector<CameraFocus> cameraFoci; std::optional<CombatArea> combatArea; std::map<std::string, SDL_FRect, std::less<>> encounters; std::optional<DarknessCorridor> darkness; std::vector<RoomGhostSpawn> roomGhostSpawns; std::vector<SDL_FRect> hoshiRoom; };
constexpr float stairFadeOut = .16f, stairFadeIn = .24f;
constexpr float stairWalkingFactor = .82f;
constexpr int dungeonMaxHealth = 5;
constexpr float dungeonHitGrace = .75f;
constexpr float arenaTop = 91.f, arenaBottom = 198.f;
constexpr float followUpWindup = .40f, followUpRadius = 30.f;
constexpr float wispRetreatRange = 34.f;
constexpr float serpentDeployTiles = 4.f, serpentLeaveTiles = 10.f;
constexpr float serpentFirstShotDelay = .30f, serpentShotSpeedTiles = 8.5f;
constexpr float blobSpawnTime = .28f;
constexpr float blobPuddleTime = 2.f, blobPuddleRadius = 12.f;
constexpr float batBounceTime = .20f, batBounceDistance = 14.f, batSlowTime = .65f, batSlowSpeed = 18.f;
constexpr float sleevesFollowUpWindup = .55f, braidSidestepTime = .38f;
constexpr float hallGhostRangeTiles = 5.f, hallGhostFadeTiles = 1.f;
constexpr float hallGhostEscapeTiles = 7.f, defaultCharacterFlightSpeed = 5.5f;
constexpr float characterFlightDelay = .45f;
constexpr float characterFlightTime = characterFlightDelay + .8f;
constexpr float characterFlightFadeStart = characterFlightDelay + .2f;
constexpr float ghostVignetteApproachTiles = 3.f;
constexpr float hallGhostSpawnBufferTiles = 7.f, hallGhostRespawnTiles = 20.f, hallSpawnCheckInterval = .25f;
constexpr float memoryMagnetRadius = 40.f, memoryPickupRadius = 8.f;
constexpr float memoryDropDelay = .5f;
constexpr float memoryStarPickupDelay = 1.f;
constexpr float movementSubstep = 3.f;
constexpr auto starRequired = source_text("You need a memory star. The legendary Horned Beast drops one on every tenth level.");
constexpr int strikeCell = 64;
constexpr std::array strikeFrameEnds = {0.06f, 0.14f, 0.19f, 0.26f, 0.33f, 0.41f};
constexpr float strikeContactTime=strikeFrameEnds[1];
constexpr std::array<SDL_FPoint,4> strikeDirections={{{0,1},{0,-1},{-1,0},{1,0}}};
json read(const fs::path& p) { std::ifstream f(p); if(!f) throw std::runtime_error("cannot open "+location_paths::utf8(p)); json j; f>>j; return j; }
template<class T> T property(const Object& o,const std::string& k,T fallback) { auto it=o.props.find(k); if(it==o.props.end()) return fallback; try { return it->second.get<T>(); } catch(...) { return fallback; } }
bool overlap(float x,float y,float w,float h,const Object& o) {return x<o.x+o.w&&x+w>o.x&&y<o.y+o.h&&y+h>o.y;}
SDL_FPoint center(SDL_FRect bounds) { return {bounds.x + bounds.w / 2.f, bounds.y + bounds.h / 2.f}; }
bool inMinibossRoom(const Object& actor, SDL_FPoint point) {
 return std::any_of(actor.minibossAreas.begin(), actor.minibossAreas.end(),
                    [&](const SDL_FRect& bounds) { return SDL_PointInRectFloat(&point,&bounds); });
}
SDL_FPoint unitDirection(SDL_FPoint from, SDL_FPoint to, SDL_FPoint fallback = {1.f,0.f}) {
 const float dx = to.x - from.x, dy = to.y - from.y;
 const float length = std::hypot(dx, dy);
 return length > .01f ? SDL_FPoint{dx / length, dy / length} : fallback;
}
float dot(SDL_FPoint a, SDL_FPoint b) { return a.x*b.x + a.y*b.y; }
bool frontalSweep(EnemyKind kind) { return kind == EnemyKind::Antler || kind == EnemyKind::Braid; }
float sweepCone(EnemyKind kind) { return kind == EnemyKind::Antler ? .35f : .52f; }
SDL_FPoint nearestOnSegment(SDL_FPoint from, SDL_FPoint to, SDL_FPoint target) {
 const float dx = to.x - from.x, dy = to.y - from.y;
 const float lengthSquared = dx * dx + dy * dy;
 const float progress = lengthSquared > 0.f ?
     std::clamp(((target.x - from.x) * dx + (target.y - from.y) * dy) / lengthSquared, 0.f, 1.f) : 0.f;
 return {from.x + dx * progress, from.y + dy * progress};
}
std::string splitBlobName(const Object& parent, int index) { return parent.name + "_blob_" + std::to_string(index); }
constexpr char mansionRoom[] = "mansion_mari_320";
constexpr char courtyardRoom[] = "mansion_courtyard_320";
constexpr char payphoneCall[] = "operating_payphone_call";
constexpr char spriteRoom[] = "sprite_room";
constexpr char courtyardUpstairs[] = "mansion_courtyard_attic_320";
constexpr char alpinaDepthRoom[] = "mansion_alpina_depth_320";
constexpr std::uint64_t finalDepth = 100;
constexpr float cabinetSlideTime = 1.3f;
constexpr float cabinetWindup = .12f, cabinetSettle = .18f;
constexpr float powerLeverDuration = .42f;
constexpr float lightFadeTime = .45f;

}  // namespace

fs::path Exploration::save_path(MansionLayout layout, int slot) {
 const bool courtyard = layout == MansionLayout::Courtyard;
 const char* setting = courtyard ? "VZ_COURTYARD_REPAIR_SAVE" : "VZ_HOSHI_REPAIR_SAVE";
 const char* overridePath = SDL_getenv(setting);
 auto path = location_paths::from_utf8(overridePath && *overridePath ? overridePath :
     preferences::path(courtyard ? "courtyard-repairs.json" : "mari-wing-repairs.json"));
 if (!path.empty() && slot > 0) path += ".slot" + std::to_string(slot + 1);
 return path;
}
struct Exploration::Impl {
 App& app; Assets& assets; TextRenderer& text; Localization& locale; std::string_view windowTitle; Map map; ExplorationCamera camera; float x=0,y=0,anim=0,idleTime=0; int dir=0,scale=1,canvasW,canvasH; SDL_Texture* canvas=nullptr; bool moving=false,grid=false,coll=false,debug=false,lighting=true,stats=false; bool keys[SDL_SCANCODE_COUNT]{}; std::string message; float messageTime=0; std::set<std::string> picked; std::map<std::string,bool> doors; float fps=0;
 SDL_Texture* strikeEffect=nullptr;
 SDL_Texture* strikePoses=nullptr;
 float strikeTime=-1.f;
 bool rgbLighting = true;
 bool darknessEnabled = true;
 SDL_Point playerLightDirection{0, 1};
 std::optional<InventoryPanel> inventoryPanel;
 SceneLighting sceneLighting;
 std::vector<WallLightReceiver> wallLightReceivers;
 std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> playerLightMask{nullptr, SDL_DestroyTexture};
 Vignette vignette = mediumVignette;
 float ghostVignetteStrength = 0.f;
 std::optional<StairTransition> stairTransition;
 std::string floorName;
 float floorNotice = 0.f;
 std::uint64_t dungeonDepth = 0;
 int dungeonHealth = dungeonMaxHealth;
 float dungeonGrace = 0.f;
 std::mt19937 orbRandom{std::random_device{}()};
 std::mt19937 hallRandom{std::random_device{}()};
 std::mt19937 roomGhostRandom{std::random_device{}()};
 float nextHallSpawnCheck = 0.f;
 std::vector<MemoryDrop> memoryDrops;
 std::vector<EnemyShot> enemyShots;
 std::vector<BlobPuddle> blobPuddles;
 bool selfTestHallShadows();
 std::vector<DialogueLine> dialogue; size_t dialogueIndex=0; std::string dialogueSpeaker, dialogueActor, dialogueEvent;
 std::string dialogueFullPortrait;
 std::vector<std::string_view> dialogueReceipts;
 json campaignScript;
 json novelScenes;
 std::optional<CampaignDialogue> campaignDialogue;
 HoshiFarewellArt hoshiFarewellArt;
 std::optional<HoshiFarewell> hoshiFarewell;
 float hoshiReveal = 0.f;
 bool campaignJournal = false, campaignExit = false;
 std::size_t campaignJournalPage = 0;
 float endingElapsed = 0.f;
 bool dialogueBottomPortrait=false;
 std::optional<ShopVisit> shop;
 struct ArtworkView {
  SDL_Texture* image;
  std::string title, caption;
  bool fullscreen;
 };
 std::optional<ArtworkView> artwork;
 float speedBoost = 0.f;
 Audio& audio;
 HoshiRepairs repairs;
 bool repairsLoaded=false;
 std::string groundRoom = mansionRoom;
 std::string loadedMapFile;
 SDL_PathInfo observedMap{};
 Uint64 nextMapCheck = 0;
 std::map<std::string, std::vector<RestorationSection>, std::less<>> restoration;
 float cabinetSlide = 0.f;
 std::array<float, 2> powerLeverPosition{};
 float progressResetDelay = 0.f;
 std::optional<DarknessPursuit> darknessChase;
 float darknessVignetteStrength = 0.f;
 SDL_FPoint cameraShake{};
 std::map<std::string, RadioScript, std::less<>> radioScripts;
 std::deque<std::string> pendingRadio;
 std::optional<RadioPlayback> radio;
 std::string spriteRoomRadioZone;
 bool spriteRoomComparison = false;
 std::optional<SDL_FPoint> libraryRadioAt;
 std::set<std::string, std::less<>> deliveredRadioCalls;
 bool noticedLibraryDoor = false;
 bool kitchenCallFinished = false;
 std::uint64_t courtyardClearedDepth = 0;
 std::optional<int> languageMenu;
 bool hoshiFullBody = false;
 Impl(App& a, Assets& b, TextRenderer& c, Audio& sound, Localization& strings,
      std::string_view title, int w, int h, bool fullBody)
     : app(a), assets(b), text(c), locale(strings), windowTitle(title), canvasW(w), canvasH(h),
       canvas(a.canvas()), audio(sound), hoshiFullBody(fullBody) {}
 std::string_view localized(std::string_view source) const { return locale.get(source); }
 std::string localizedFormat(std::string_view source, std::initializer_list<std::string_view> args) const {
   return locale.format(source, args);
 }
 bool edge(const bool* k, SDL_Scancode s){return k[s]&&!keys[s];}
 std::string key(const Object& o){return map.name+":"+o.name;}
 bool courtyardMode() const { return groundRoom == courtyardRoom; }
 bool spriteRoomMode() const { return groundRoom == spriteRoom; }
 bool combatMap() const { return dungeonDepth || map.combatArea.has_value() || !map.encounters.empty(); }
 bool playerUpgrade(std::string_view id) const { return courtyardMode() && repairs.courtyard_unlocked(id); }
 int maxDungeonHealth() const { return dungeonMaxHealth + int(playerUpgrade("heart")); }
 const std::vector<RestorationSection>& restorationOn(std::string_view mapId) const {
  static const std::vector<RestorationSection> empty;
  const auto entries = restoration.find(mapId);
  return entries == restoration.end() ? empty : entries->second;
 }
 bool roomRestoredIn(std::string_view room, const std::vector<RestorationSection>& sections) const {
  bool found = false;
  for (const auto& section : sections) {
   if (section.room != room) continue;
   found = true;
   if (!courtyard().litSections.contains(section.id)) return false;
  }
  return found;
 }
 bool roomRestored(std::string_view room, std::string_view mapId = {}) const {
  return roomRestoredIn(room, restorationOn(mapId.empty() ? std::string_view(map.name) : mapId));
 }
 bool pointLit(SDL_FPoint feet) const {
  if (campaignWingDark(feet)) return false;
  const auto& sections = restorationOn(map.name);
  return std::any_of(sections.begin(), sections.end(), [&](const auto& section) {
   return SDL_PointInRectFloat(&feet, &section.bounds) && courtyard().litSections.contains(section.id);
  });
 }
 bool hoshiUpstairs() const {
  return courtyard().litSections.contains("upper_west_stairs_landing");
 }
 bool storyCondition(std::string_view condition) const {
  if (condition.empty()) return true;
  if (!courtyardMode()) return false;
  const auto& progress = courtyard();
  if (condition == "first_power") return progress.power != MansionPower::Off;
  if (condition == "before_first_power") return progress.power == MansionPower::Off;
  if (condition == "entrance_power") return progress.power == MansionPower::BothPanels;
  if (condition == "radio_in_dock") return !progress.tookLibraryRadio;
  if (condition == "carrying_radio") return progress.tookLibraryRadio;
  if (condition == "library_call_pending") return !progress.tookLibraryRadio;
  if (condition == "payphone_answered") return progress.completedScenes.contains(payphoneCall);
  if (condition == "payphone_call_pending")
   return !progress.completedScenes.contains(payphoneCall) &&
          (dialogue.empty() || dialogueActor != "operating_payphone");
  if (condition == "before_full_power") return progress.power != MansionPower::BothPanels;
  if (condition == "met_hoshi") return progress.metHoshi;
  if (condition == "heard_radio") return progress.heardRadio;
  if (condition == "kitchen_restored") return roomRestored("kitchen", courtyardRoom);
  if (condition == "cabinet_moved") return progress.cabinetMoved && cabinetSlide <= 0.f;
  if (condition == "hoshi_dining") return !plot("offered_hoshi") &&
      (campaignMode() || progress.power == MansionPower::BothPanels) && !roomRestored("kitchen", courtyardRoom);
  if (condition == "hoshi_kitchen") return !plot("offered_hoshi") && roomRestored("kitchen", courtyardRoom) && !hoshiUpstairs();
  if (condition == "hoshi_upstairs" || condition == "hoshi_at_shop") return !plot("offered_hoshi") && hoshiUpstairs();
  if (condition == "mari_upstairs") return !plot("offered_mari") && !progress.hasMariKey;
  if (condition == "mari_at_bar") return !plot("offered_mari") && progress.hasMariKey;
  if (condition == "redmoon_beach_poster") return progress.storyFlags.contains(condition);
  if (condition == "west_stairs_restored") return roomRestored("west_stairs", courtyardRoom);
  if (condition == "alpina_home") return campaignMode() || progress.alpinaQuest != AlpinaQuest::MovedIn;
  if (condition == "alpina_upstairs") return !campaignMode() && progress.alpinaQuest == AlpinaQuest::MovedIn;
  return false;
 }
 bool objectActive(const Object& object) const {
  if (!object.visible || vacated(object) || (object.encounter && !courtyard().metHoshi &&
                          !property(object, "active_before_hoshi", false))) return false;
  if (object.type == "campaign_action") return campaignActionVisible(object.name);
  if (const auto flag = property(object, "campaign_flag", std::string()); !flag.empty() && !plot(flag)) return false;
  if (object.type == "courtyard_action" && courtyardMode()) {
   const auto vendor = property(object, "shop_vendor", std::string());
   if ((plot("offered_hoshi") && vendor == "hoshi") || (plot("offered_mari") && vendor == "mari")) return false;
  }
  if (object.props.contains("before_restoration") &&
      courtyard().litSections.contains(property(object, "before_restoration", std::string()))) return false;
  if (object.type == "door" || !object.props.contains("story_condition")) return true;
  return storyCondition(property(object, "story_condition", std::string()));
 }
 bool vacated(const Object& object) const {
  const auto flag = property(object, "vacated_after", std::string());
  return !flag.empty() && plot(flag);
 }
 bool doorOpen(const Object& door) {
  if (door.props.contains("story_condition"))
   return storyCondition(property(door, "story_condition", std::string()));
  if (door.props.contains("courtyard_unlock_after") &&
      storyCondition(property(door, "courtyard_unlock_after", std::string()))) return true;
  const auto id = property(door, "courtyard_gate", std::string());
  if (!id.empty()) return id == "intro" ? courtyard().introduced : repairs.courtyard_unlocked(id);
  const auto state = doors.find(key(door));
  return state != doors.end() ? state->second : property(door, "starts_open", false);
 }
 int requiredDoorKey(const Object& door) const {
  if (door.props.contains("lock_level")) return property(door, "lock_level", 0);
  const auto tier = property(door, "courtyard_tier", std::string());
  return tier == "medium" ? 1 : tier == "large" ? 2 : 0;
 }
 void updateDoorLocks(float dt) {
  if (auto* entities = layer("entities")) for (auto& door : entities->objects) {
   if (!door.lock) continue;
   auto& lock = *door.lock;
   const bool opened = doorOpen(door);
   if (opened != lock.opened) {
    lock.opened = opened;
    lock.breakTime = 0.f;
   } else if (opened && lock.frame() < lock.frames) {
    lock.breakTime += dt;
   }
  }
 }
 bool playerInDoorway(const Object& door) const {
  return overlap(x-map.footW/2.f, y-map.footH, float(map.footW), float(map.footH), door);
 }
 const CourtyardProgress& courtyard() const { return repairs.courtyard_progress(); }
 void advancePowerLevers(float dt) {
  if (!courtyardMode()) return;
  const float step = std::max(0.f, dt) / powerLeverDuration;
  for (std::size_t i = 0; i < powerLeverPosition.size(); ++i) {
   const bool active = static_cast<int>(courtyard().power) >= static_cast<int>(i + 1);
   auto& position = powerLeverPosition[i];
   position = std::clamp(position + (active ? step : -step), 0.f, 1.f);
  }
 }
 bool commitCourtyard(CourtyardProgress next, int orbCost = 0) {
  if (repairs.commit_courtyard(std::move(next), orbCost)) return true;
  message = source_text("Couldn’t save courtyard progress.");
  messageTime = 3.f;
  return false;
 }
 std::vector<SpriteLayer> loadManaLayers(const std::string& spec) {
  auto j=json::parse(spec);if(!j.is_array()||j.empty()||j.size()>12)throw std::runtime_error("invalid Mana Seed layers");
  std::vector<SpriteLayer> result;
  for(auto& v:j){auto path=v.at("sprite").get<std::string>(),palette=v.at("palette").get<std::string>();int crop=v.value("crop",64);if(path.empty()||path.find("..")!=std::string::npos||fs::path(path).is_absolute()||palette.empty()||palette.find("..")!=std::string::npos||fs::path(palette).is_absolute()||crop<1||crop>64)throw std::runtime_error("invalid Mana Seed layer");auto tex=assets.texture_remapped("Mansion/"+path,"Mansion/"+palette);float w=0,h=0;if(!tex||!SDL_GetTextureSize(tex,&w,&h)||w<1024||h<320)throw std::runtime_error("missing or malformed Mana Seed layer: "+path);SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);result.push_back({tex,crop});}return result;
 }
 SDL_Texture* loadStrikeAtlas(const char* path) {
  auto texture=assets.texture(path);
  float w=0,h=0;
  if(!texture||!SDL_GetTextureSize(texture,&w,&h)||w!=strikeCell*strikeFrameEnds.size()||h!=strikeCell*4)
   throw std::runtime_error(std::string("invalid strike spritesheet: ")+path);
  SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
  return texture;
 }
 std::vector<GhostPackProfile> readGhostPackProfiles(const Object& zone) const {
  if (!zone.props.contains("ghost_profiles")) return {};
  const auto entries = json::parse(zone.props.at("ghost_profiles").get<std::string>());
  if (!entries.is_array() || entries.empty())
   throw std::runtime_error("expected ghost profiles in " + zone.name);
  const auto readKind = [](const json& value) {
   const auto kind = hall_enemy_kind(value.get<std::string>());
   if (kind == EnemyKind::Empty || room_miniboss(kind))
    throw std::runtime_error("invalid ghost pack enemy: " + value.dump());
   return kind;
  };
  std::vector<GhostPackProfile> profiles;
  for (const auto& entry : entries) {
   const auto& roster = entry.at("roster");
   if (!roster.is_array() || roster.size() != 3)
    throw std::runtime_error("ghost profiles need three roster entries in " + zone.name);
   const auto condition = entry.value("condition", std::string());
   if (condition.empty() != (profiles.size() + 1 == entries.size()) ||
       std::any_of(profiles.begin(), profiles.end(), [&](const auto& profile) {
        return profile.condition == condition;
       }))
    throw std::runtime_error("ghost profiles need distinct conditions and one unconditional profile last in " + zone.name);
   GhostPackProfile profile{condition, {readKind(roster[0]), readKind(roster[1]), readKind(roster[2])},
                            readKind(entry.at("ambush_rear")), {}};
   if (entry.contains("retreat")) {
    const auto& values = entry.at("retreat");
    const GhostRetreat retreat{values.at("approach_tiles").get<float>(), values.at("fade_tiles").get<float>(),
                               values.at("escape_tiles").get<float>(), values.at("speed_tiles").get<float>()};
    if (!std::isfinite(retreat.approachTiles) || !std::isfinite(retreat.fadeTiles) ||
        !std::isfinite(retreat.escapeTiles) || !std::isfinite(retreat.speedTiles) ||
        retreat.approachTiles <= 0.f || retreat.fadeTiles <= retreat.approachTiles ||
        retreat.escapeTiles <= retreat.fadeTiles || retreat.speedTiles <= 0.f)
     throw std::runtime_error("invalid ghost retreat distances or speed in " + zone.name);
    profile.retreat = retreat;
   }
   profiles.push_back(std::move(profile));
  }
  return profiles;
 }
 std::size_t selectGhostPackProfile(const CombatArea& area) const {
  const auto match = std::find_if(area.profiles.begin(), area.profiles.end(), [&](const auto& profile) {
   return storyCondition(profile.condition);
  });
  return std::size_t(match - area.profiles.begin());
 }
 void prepareHallGhostPacks(Map& incoming) {
  auto& area = *incoming.combatArea;
  auto& actors = std::find_if(incoming.layers.begin(), incoming.layers.end(),
                            [](const Layer& layer) { return layer.name == "entities"; })->objects;
  for (const auto& actor : actors) {
   if (!actor.combat || actor.encounter || !actor.props.contains("enemy_kind") || room_miniboss(actor.combat->kind)) continue;
   area.ghostTypes.insert_or_assign(actor.combat->kind, actor);
  }
  const bool hasAmbush = std::any_of(area.packs.begin(), area.packs.end(), [](const auto& pack) { return pack.ambush; });
  const auto requireTemplate = [&](EnemyKind kind) {
   if (!area.ghostTypes.contains(kind))
    throw std::runtime_error(std::string("missing ghost pack template: ") + enemy_profile(kind).sprite);
  };
  if (area.profiles.empty()) {
   requireTemplate(EnemyKind::Crawler);
   requireTemplate(area.weakRoster ? EnemyKind::Bat : EnemyKind::Wisp);
   if (area.weakRoster) requireTemplate(EnemyKind::Blob);
   if (hasAmbush) requireTemplate(EnemyKind::Lurker);
  } else {
   for (const auto& profile : area.profiles) {
    for (const auto kind : profile.roster) requireTemplate(kind);
    if (hasAmbush) requireTemplate(profile.ambushRear);
   }
   area.activeProfile = selectGhostPackProfile(area);
  }
  std::erase_if(actors, [](const Object& actor) {
   return actor.combat && !actor.encounter && actor.props.contains("enemy_kind") && !room_miniboss(actor.combat->kind);
  });
  const bool sameFloor = map.name == incoming.name && map.combatArea &&
      map.combatArea->profiles == area.profiles && map.combatArea->activeProfile == area.activeProfile &&
      map.combatArea->weakRoster == area.weakRoster;
  for (auto& pack : area.packs) {
   pack.firstGhost = actors.size();
   if (sameFloor) {
    const auto& oldPacks = map.combatArea->packs;
    const auto old = std::find_if(oldPacks.begin(), oldPacks.end(),
                                 [&](const HallGhostPack& other) { return other.name == pack.name; });
    if (old != oldPacks.end()) {
     pack.anchor = old->anchor;
     const auto& oldActors = layer("entities")->objects;
     for (int i = 0; i < std::min(pack.capacity, old->capacity); ++i)
      actors.push_back(oldActors[old->firstGhost + i]);
    } else {
     // New sectors from a live edit follow the distance rule on the current visit.
     pack.anchor = center(pack.bounds);
    }
   }
   while (actors.size() < pack.firstGhost + pack.capacity) {
     Object ghost = area.ghostTypes.at(area.profile() ? area.profile()->roster.front() : EnemyKind::Crawler);
    ghost.visible = false;
    ghost.name = "ghost_" + pack.name + "_" + std::to_string(actors.size() - pack.firstGhost);
    actors.push_back(std::move(ghost));
   }
  }
 }
 CharacterArt loadCharacterArt(const std::string& sprite, const std::string& palette, int minWidth, int minHeight) {
  const std::string base = "Mansion/" + sprite;
  const auto texture = [&](const std::string& path) {
   return palette.empty() ? assets.texture(path) : assets.texture_remapped(path, palette);
  };
  CharacterArt art;
  if (sprite.starts_with("Monsters/") && sprite.ends_with(".png")) {
   const auto stem = base.substr(0, base.size() - 4);
   const std::string body = sprite.ends_with("_corridor.png") ? base : stem + "_body.png";
   const auto eyes = stem + "_eyes.png";
   if (assets.exists(body) && assets.exists(eyes)) {
    art.body = texture(body);
    art.eyes = texture(eyes);
    float width = 0.f, height = 0.f, eyeWidth = 0.f, eyeHeight = 0.f;
    if (!art.body || !art.eyes || !SDL_GetTextureSize(art.body, &width, &height) ||
        !SDL_GetTextureSize(art.eyes, &eyeWidth, &eyeHeight) || width != eyeWidth || height != eyeHeight)
     throw std::runtime_error("invalid monster eye layer: " + sprite);
    SDL_SetTextureScaleMode(art.eyes, SDL_SCALEMODE_NEAREST);
   }
  }
  if (!art.body) art.body = texture(base);
  float width = 0.f, height = 0.f;
  if (!art.body || !SDL_GetTextureSize(art.body, &width, &height) || width < minWidth || height < minHeight)
   throw std::runtime_error("invalid character sprite: " + sprite);
  SDL_SetTextureScaleMode(art.body, SDL_SCALEMODE_NEAREST);
  return art;
 }
 void prepareSplitBlobs(std::vector<Object>& actors, const Layer* previous) {
  const auto parentCount = actors.size();
  const auto& profile = enemy_profile(EnemyKind::Blob);
  for (std::size_t i = 0; i < parentCount; ++i) {
   const auto& parent = actors[i];
   if (!parent.combat || parent.combat->kind != EnemyKind::TwoHeaded) continue;
   auto blob = parent;
   blob.props.erase("dungeon_slot");
   blob.props.erase("patrol_min_x");
   blob.props.erase("patrol_max_x");
   blob.props.erase("patrol_speed");
   blob.props.erase("patrol_phase");
   blob.props["sprite"] = profile.sprite;
   blob.props["frame_width"] = 64;
   blob.props["frame_height"] = 64;
   blob.props["frames"] = 8;
   blob.art = loadCharacterArt(profile.sprite, {}, 64 * (8 + ReactionCount), 64);
   blob.combat = MonsterCombat{profile.health, profile.health, EnemyKind::Blob};
   blob.visible = false;
   auto firstName = splitBlobName(parent, 0), secondName = splitBlobName(parent, 1);
   for (const auto& name : {firstName, secondName}) {
    if (previous) {
     const auto old = std::find_if(previous->objects.begin(), previous->objects.end(), [&](const Object& actor) {
      return actor.name == name && actor.combat && actor.combat->kind == EnemyKind::Blob;
     });
     if (old != previous->objects.end()) {
      actors.push_back(*old);
      continue;
     }
    }
    blob.name = name;
    actors.push_back(blob);
   }
  }
 }
 bool load(const std::string& requestedName,const std::string& spawn,bool preserve=false,bool deeper=false,
           std::uint64_t resumeDepth=0) {
  try {
   const auto name = campaignMode() && (resumeDepth == finalDepth || (deeper && dungeonDepth + 1 == finalDepth))
       ? std::string(alpinaDepthRoom) : requestedName;
   if(name.empty() || name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=std::string::npos) throw std::runtime_error("invalid room id");
   const auto path = location_paths::from_utf8(assets.path("Mansion/Maps/" + name + ".tmj"));
   const auto filename = location_paths::utf8(path);
   SDL_PathInfo stamp{};
   SDL_GetPathInfo(filename.c_str(), &stamp);
   auto j = read(path);
   Map m;
   m.name = name;
   m.tile=j.value("tilewidth",0);
   if(j.value("orientation","")!="orthogonal"||j.value("infinite",false)||(m.tile!=16&&m.tile!=24&&m.tile!=32)||j.value("tileheight",0)!=m.tile) throw std::runtime_error("expected finite orthogonal 16x16, 24x24 or 32x32 map");
   m.w=j.at("width");m.h=j.at("height");if(m.w<=0||m.h<=0)throw std::runtime_error("invalid map dimensions");
   m.playerW=m.tile==16?24:32;m.playerH=m.tile==16?32:48;
   m.playerSprite=m.tile==16?"Characters/max_480_v2_walk.png":"Characters/max_composition_walk.png";
   if(j.contains("properties"))for(auto& v:j["properties"]) {auto key=v.value("name",std::string());if(key=="player_sprite")m.playerSprite=v.at("value").get<std::string>();else if(key=="player_idle_sprite")m.playerIdle=v.at("value").get<std::string>();else if(key=="player_palette")m.playerPalette=v.at("value").get<std::string>();else if(key=="player_frame_width")m.playerW=v.at("value").get<int>();else if(key=="player_frame_height")m.playerH=v.at("value").get<int>();else if(key=="player_foot_width")m.footW=v.at("value").get<int>();else if(key=="player_foot_height")m.footH=v.at("value").get<int>();else if(key=="player_walk_frames")m.walkFrames=v.at("value").get<int>();else if(key=="player_idle_frames")m.idleFrames=v.at("value").get<int>();else if(key=="player_speed")m.speed=v.at("value").get<float>();else if(key=="player_walk_fps")m.walkFps=v.at("value").get<float>();else if(key=="player_idle_fps")m.idleFps=v.at("value").get<float>();else if(key=="player_row_down")m.rows[0]=v.at("value").get<int>();else if(key=="player_row_up")m.rows[1]=v.at("value").get<int>();else if(key=="player_row_left")m.rows[2]=v.at("value").get<int>();else if(key=="player_row_right")m.rows[3]=v.at("value").get<int>();else if(key=="player_mana")m.playerMana=v.at("value").get<bool>();else if(key=="player_mana_layers")m.playerManaSpec=v.at("value").get<std::string>();}
   if(j.contains("properties"))for(auto& v:j["properties"]){auto key=v.value("name",std::string());if(key=="player_mana_walk_cycle")m.manaWalkCycle=v.at("value").get<float>();else for(int i=0;i<3;i++){static const char* names[]={"player_mana_walk_down","player_mana_walk_up","player_mana_walk_side"};if(key==names[i])m.manaWalk[i]=json::parse(v.at("value").get<std::string>()).get<std::vector<int>>();}}
   if(m.playerSprite.empty()||m.playerSprite.find("..")!=std::string::npos||fs::path(m.playerSprite).is_absolute()||m.playerW<=0||m.playerH<=0||m.footW<=0||m.footH<=0)throw std::runtime_error("invalid player sprite properties");
   if(m.walkFrames<=0||m.idleFrames<=0||m.walkFps<=0||m.idleFps<=0||m.playerPalette.find("..")!=std::string::npos||fs::path(m.playerPalette).is_absolute()||m.playerIdle.find("..")!=std::string::npos||fs::path(m.playerIdle).is_absolute())throw std::runtime_error("invalid player animation properties");
   if(m.playerMana){if(m.manaWalkCycle==0)m.manaWalkCycle=float(m.walkFrames)/m.walkFps;if(!std::isfinite(m.manaWalkCycle)||m.manaWalkCycle<=0)throw std::runtime_error("invalid Mana walk cycle");for(auto& seq:m.manaWalk){if(seq.empty()||seq.size()>64||std::any_of(seq.begin(),seq.end(),[](int cell){return cell<0||cell>=80;}))throw std::runtime_error("invalid Mana walk sequence");}}
   for(int row:m.rows)if(row<0||row>3)throw std::runtime_error("invalid player direction row");
   auto loadPlayer=[&](const std::string& path,int frames){auto tex=m.playerPalette.empty()?assets.texture("Mansion/"+path):assets.texture_remapped("Mansion/"+path,"Mansion/"+m.playerPalette);float w=0,h=0;if(!tex||!SDL_GetTextureSize(tex,&w,&h)||w<m.playerW*frames||h<m.playerH*4)throw std::runtime_error("invalid player spritesheet: "+path);SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);};
   loadPlayer(m.playerSprite,m.walkFrames);if(!m.playerIdle.empty())loadPlayer(m.playerIdle,m.idleFrames);if(m.playerMana)m.playerManaLayers=loadManaLayers(m.playerManaSpec);

   for(auto& ts:j.at("tilesets")) { if(!ts.contains("source")) throw std::runtime_error("embedded tilesets unsupported"); fs::path tp=(path.parent_path()/location_paths::from_utf8(ts.at("source").get<std::string>())).lexically_normal(); auto t=read(tp); Tileset s; s.first=ts.at("firstgid");s.count=t.at("tilecount");s.columns=t.at("columns");s.tw=t.at("tilewidth");s.th=t.at("tileheight");s.margin=t.value("margin",0);s.spacing=t.value("spacing",0); if(s.tw!=m.tile||s.th!=m.tile||!s.columns||!s.count)throw std::runtime_error("invalid tileset dimensions"); fs::path image=(tp.parent_path()/location_paths::from_utf8(t.at("image").get<std::string>())).lexically_normal(); s.image=location_paths::utf8(fs::relative(image,location_paths::from_utf8(assets.root()))); if(t.contains("properties"))for(auto& p:t["properties"])if(p.value("name",std::string())=="palette_map")s.palette=p.at("value").get<std::string>(); if(s.palette.find("..")!=std::string::npos||fs::path(s.palette).is_absolute())throw std::runtime_error("invalid tileset palette path"); s.texture=s.palette.empty()?assets.texture(s.image):assets.texture_remapped(s.image,"Mansion/"+s.palette); if(!s.texture)throw std::runtime_error("missing texture "+image.string()); SDL_SetTextureScaleMode(s.texture,SDL_SCALEMODE_NEAREST);m.tiles.push_back(s); }
   std::sort(m.tiles.begin(),m.tiles.end(),[](auto&a,auto&b){return a.first<b.first;});
   auto checkgid=[&](unsigned g){ if(g&0xf0000000u)throw std::runtime_error("tile transform flags unsupported"); if(!g)return; auto it=std::upper_bound(m.tiles.begin(),m.tiles.end(),g,[](unsigned v,const Tileset&s){return v<s.first;}); if(it==m.tiles.begin() || g-(--it)->first>=it->count)throw std::runtime_error("invalid GID "+std::to_string(g)); };
   for(auto& l:j.at("layers")) { Layer a;a.name=l.value("name","");a.type=l.value("type","");a.visible=l.value("visible",true); if(a.type=="tilelayer") { if(!l.contains("data")||!l["data"].is_array()||l["data"].size()!=size_t(m.w*m.h))throw std::runtime_error("unsupported tile layer "+a.name); for(auto& v:l["data"]) {unsigned g=v.get<unsigned>();checkgid(g);a.data.push_back(g);} } else if(a.type=="objectgroup") { for(auto& v:l.at("objects")) { Object o;o.name=v.value("name","");o.type=v.value("type",v.value("class",""));o.x=v.value("x",0.f);o.y=v.value("y",0.f);o.w=v.value("width",0.f);o.h=v.value("height",0.f);o.gid=v.value("gid",0u);o.visible=v.value("visible",true);if(v.value("rotation",0.f)!=0)throw std::runtime_error("rotated object unsupported: "+o.name);checkgid(o.gid); if(v.contains("properties")) for(auto& p:v["properties"])o.props[p.at("name").get<std::string>()]=p.at("value");o.repair=repair_prop(property(o,"repair_prop",std::string()));if(o.type=="repair"&&o.repair==RepairProp::Window)m.windowRepair=SDL_FRect{o.x,o.y,o.w,o.h};if(o.type=="camera_focus")m.cameraFoci.push_back({{o.x,o.y,o.w,o.h},property(o,"anchor_y",o.y)});a.objects.push_back(o); } } else throw std::runtime_error("unsupported layer: "+a.name);m.layers.push_back(a); }
   for(const char* required : {"floor","walls","props_back","props_depth","props_front","overhead","collision","entities","triggers","spawns","lights"}) {
    if(std::none_of(m.layers.begin(),m.layers.end(),[&](const Layer& l){return l.name==required;})) throw std::runtime_error(std::string("missing layer ")+required);
   }
   for (const auto& layer : m.layers) if (layer.name == "triggers") for (const auto& o : layer.objects) {
    if (const auto flight = stairFlight(&o)) {
     const int direction = property(o, "direction", 0);
     if (o.type != "stairs" || !horizontalStair(o) || (direction != -1 && direction != 1) || flight->steps < 1 ||
         flight->stepHeight < 1 || flight->landing < 10.f || 2.f * flight->landing >= o.w)
      throw std::runtime_error("invalid stair flight: " + o.name);
    }
   }
   for(auto& layer:m.layers) if(layer.name=="props_depth") for(auto& o:layer.objects) if(o.type=="sprite") {
    auto path=property(o,"sprite",std::string());
    if(path.empty()||path.find("..")!=std::string::npos||fs::path(path).is_absolute()||o.w<=0||o.h<=0)throw std::runtime_error("invalid sprite object: "+o.name);
    auto tex=assets.texture("Mansion/"+path); if(!tex)throw std::runtime_error("missing sprite: "+o.name+" ("+path+")");
    if (o.repair != RepairProp::None) {
     float width = 0, height = 0;
     if (!SDL_GetTextureSize(tex, &width, &height) || width != o.w * HoshiRepairs::frame_count(o.repair) || height != o.h)
      throw std::runtime_error("invalid repair spritesheet: " + path);
    }
    SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);
    if (o.props.contains("overlay_sprite")) {
     const auto overlay = property(o, "overlay_sprite", std::string());
     if (overlay.empty() || overlay.find("..") != std::string::npos || fs::path(overlay).is_absolute())
      throw std::runtime_error("invalid sprite overlay: " + o.name);
     auto* layerTexture = assets.texture("Mansion/" + overlay);
     float width = 0, height = 0;
     if (!layerTexture || !SDL_GetTextureSize(layerTexture, &width, &height) || width != o.w || height != o.h)
      throw std::runtime_error("invalid sprite overlay dimensions: " + overlay);
     SDL_SetTextureScaleMode(layerTexture, SDL_SCALEMODE_NEAREST);
    }
   }
   for (auto& layer : m.layers) if (layer.name == "ring_vfx") for (auto& effect : layer.objects) {
    const auto path = property(effect, "sprite", std::string());
    if (path.empty() || path.find("..") != std::string::npos || fs::path(path).is_absolute())
     throw std::runtime_error("invalid ring effect: " + effect.name);
    auto* texture = assets.texture("Mansion/" + path);
    float width = 0.f, height = 0.f;
    if (!texture || !SDL_GetTextureSize(texture, &width, &height) || width != 5.f * effect.w || height != effect.h)
     throw std::runtime_error("invalid ring effect sheet: " + path);
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    effect.art.body = texture;
   }
   for(auto& layer:m.layers) if(layer.name=="props_depth") for(auto& o:layer.objects) if(o.type=="atlas_sprite") {
    int first=property(o,"tileset_firstgid",0),sx=property(o,"source_x",-1),sy=property(o,"source_y",-1),sw=property(o,"source_width",0),sh=property(o,"source_height",0);
    auto ts=std::find_if(m.tiles.begin(),m.tiles.end(),[&](const Tileset& t){return t.first==unsigned(first);});float tw=0,th=0;
    if(ts==m.tiles.end()||!SDL_GetTextureSize(ts->texture,&tw,&th)||sx<0||sy<0||sw<=0||sh<=0||sx+sw>tw||sy+sh>th||o.w<=0||o.h<=0||sw/o.w!=sh/o.h||std::floor(sw/o.w)!=sw/o.w)throw std::runtime_error("invalid integer-scaled atlas rectangle: "+o.name);
   }
   std::string nextFloor;
   bool dungeon = false;
   std::vector<RestorationSection> sections;
   for (const auto& value : j.value("properties", json::array())) {
    const auto key = value.value("name", std::string());
    if (key == "floor_name") nextFloor = value.at("value").get<std::string>();
    else if (key == "dungeon") dungeon = value.at("value").get<bool>();
   }
   for (const auto& layer : m.layers) if (layer.name == "atmosphere" && layer.visible) {
    for (const auto& zone : layer.objects) if (zone.visible && zone.type == "vacated_room" &&
        property(zone, "vacated_after", std::string()) == hoshiFarewellComplete) {
     m.hoshiRoom.push_back({zone.x, zone.y, zone.w, zone.h});
    }
    for (const auto& zone : layer.objects) if (zone.visible &&
         (zone.type == "restoration" || zone.type == "encounter")) {
     const SDL_FRect bounds{zone.x, zone.y, zone.w, zone.h};
     if (!courtyardMode() || dungeon || zone.name.empty() ||
         zone.x < 0 || zone.y < 0 || zone.w <= 0 || zone.h <= 0 ||
         zone.x + zone.w > m.w * m.tile || zone.y + zone.h > m.h * m.tile)
      throw std::runtime_error("invalid campaign zone: " + zone.name);
     if (zone.type == "encounter") {
      if (!m.encounters.emplace(zone.name, bounds).second)
       throw std::runtime_error("duplicate encounter: " + zone.name);
     } else {
      const auto room = property(zone, "story_room", std::string());
      const int cost = property(zone, "memory_cost", 0);
      if (room.empty() || cost < 1 || cost > HoshiRepairs::max_memory_orbs ||
          std::any_of(sections.begin(), sections.end(), [&](const auto& section) { return section.id == zone.name; }))
       throw std::runtime_error("invalid restoration section: " + zone.name);
      sections.push_back({zone.name, room, property(zone, "requires", std::string()), bounds, cost});
     }
    }
    for (const auto& zone : layer.objects) if (zone.visible && zone.type == "combat_area") {
     const auto spawn = property(zone, "retreat_spawn", std::string());
     const bool hasSpawn = std::any_of(m.layers.begin(), m.layers.end(), [&](const Layer& spawns) {
      return spawns.name == "spawns" && std::any_of(spawns.objects.begin(), spawns.objects.end(), [&](const Object& point) {
       return point.name == spawn;
      });
     });
     if (dungeon || m.combatArea || !hasSpawn || zone.w <= 0 || zone.h <= 0 ||
         zone.x < 0 || zone.y < 0 || zone.x + zone.w > m.w * m.tile || zone.y + zone.h > m.h * m.tile)
      throw std::runtime_error("invalid combat area: " + zone.name);
     m.combatArea = CombatArea{{zone.x, zone.y, zone.w, zone.h}, zone.name, spawn};
     m.combatArea->weakRoster = property(zone, "weak_roster", false);
     m.combatArea->profiles = readGhostPackProfiles(zone);
    }
    for (const auto& zone : layer.objects) if (zone.visible && zone.type == "ghost_pack") {
     const int capacity = property(zone, "capacity", 2);
     if (!m.combatArea || zone.name.empty() || capacity < 2 || capacity > 3 ||
         zone.w < m.tile || zone.h < m.tile || zone.x < 0 || zone.y < 0 ||
         zone.x + zone.w > m.w * m.tile || zone.y + zone.h > m.h * m.tile ||
         std::any_of(m.combatArea->packs.begin(), m.combatArea->packs.end(),
                     [&](const HallGhostPack& pack) { return pack.name == zone.name; }))
      throw std::runtime_error("invalid hall ghost sector: " + zone.name);
     m.combatArea->packs.push_back({zone.name, {zone.x, zone.y, zone.w, zone.h}, capacity, property(zone, "ambush", false)});
    }
    for (const auto& zone : layer.objects) if (zone.visible && zone.type == "room_ghost_spawn") {
     const int maximum = property(zone, "max_count", -1), chance = property(zone, "chance", -1);
     if (dungeon || zone.name.empty() || maximum < 0 || chance < 0 || chance > 100 ||
         zone.w < m.tile || zone.h < m.tile || zone.x < 0 || zone.y < 0 ||
         zone.x + zone.w > m.w * m.tile || zone.y + zone.h > m.h * m.tile)
      throw std::runtime_error("invalid room ghost spawn: " + zone.name);
     const SDL_FRect bounds{zone.x, zone.y, zone.w, zone.h};
     const auto room = std::find_if(m.roomGhostSpawns.begin(), m.roomGhostSpawns.end(),
                                   [&](const RoomGhostSpawn& spawn) { return spawn.room == zone.name; });
     if (room == m.roomGhostSpawns.end()) m.roomGhostSpawns.push_back({zone.name, maximum, chance, {bounds}});
     else {
      if (room->maxCount != maximum || room->chance != chance)
       throw std::runtime_error("inconsistent room ghost spawn settings: " + zone.name);
      room->areas.push_back(bounds);
     }
    }
   }
   for (const auto& layer : m.layers) if (layer.name == "triggers") {
    for (const auto& zone : layer.objects) if (zone.visible && zone.type == "darkness_corridor") {
     const auto spawn = property(zone, "retry_spawn", std::string());
     const float entry = property(zone, "entry_end", 0.f);
     const float escape = property(zone, "escape_x", 0.f);
     const bool hasSpawn = std::any_of(m.layers.begin(), m.layers.end(), [&](const Layer& spawns) {
      return spawns.name == "spawns" && std::any_of(spawns.objects.begin(), spawns.objects.end(),
                                                  [&](const auto& point) { return point.name == spawn; });
     });
     if (!courtyardMode() || m.darkness || !hasSpawn || zone.x < 0.f || zone.y < 0.f ||
         zone.w <= 0.f || zone.h <= 0.f || zone.x + zone.w > m.w * m.tile ||
         zone.y + zone.h > m.h * m.tile || entry <= zone.x || escape <= entry || escape >= zone.x + zone.w)
      throw std::runtime_error("invalid darkness corridor: " + zone.name);
     auto* tendrils = assets.texture("Mansion/Locations/Hoshi-Corridor/tendrils.png");
     float width = 0.f, height = 0.f;
     if (!tendrils || !SDL_GetTextureSize(tendrils, &width, &height) ||
         width != tendrilWidth * tendrilFrames || height != tendrilHeight)
      throw std::runtime_error("invalid Hoshi corridor tendril spritesheet");
     SDL_SetTextureScaleMode(tendrils, SDL_SCALEMODE_NEAREST);
     m.darkness = DarknessCorridor{{zone.x, zone.y, zone.w, zone.h}, entry, escape, spawn, tendrils};
    }
   }
   for (const auto& section : sections) {
    const auto bindings = [&](std::string_view layer, auto matches) {
     const auto objects = std::find_if(m.layers.begin(), m.layers.end(), [&](const auto& entry) { return entry.name == layer; });
     return std::count_if(objects->objects.begin(), objects->objects.end(), matches);
    };
    if (bindings("entities", [&](const auto& item) {
         return item.name == section.id && property(item, "courtyard_action", std::string()) == "restore";
        }) != 1 || bindings("lights", [&](const auto& item) {
         return property(item, "lit_section", std::string()) == section.id;
        }) == 0)
     throw std::runtime_error("missing station or light for restoration section: " + section.id);
   }
   const std::uint64_t nextDepth = dungeon ? (resumeDepth ? resumeDepth : preserve ? std::max<std::uint64_t>(1, dungeonDepth) :
                                                (deeper ? dungeonDepth + 1 : 1)) : 0;
   auto roster = dungeon_roster(std::max<std::uint64_t>(1, nextDepth));
   if (name == alpinaDepthRoom) roster.fill(EnemyKind::Empty);
   std::array<bool, roster.size()> usedSlots{};
   const auto* previous = preserve ? layer("entities") : nullptr;
   const bool preserveCombat = dungeon || (m.combatArea && m.combatArea->packs.empty());
   for(auto& layer:m.layers) if(layer.name=="entities") for(auto& o:layer.objects) if(o.type=="character") {
    auto kind = EnemyKind::Empty;
    const auto tierName = property(o, "enemy_tier", std::string("normal"));
    if (tierName != "normal" && tierName != "legendary") throw std::runtime_error("invalid enemy tier: " + o.name);
    const auto tier = tierName == "legendary" || legendary_floor(nextDepth) ? EnemyTier::Legendary : EnemyTier::Normal;
    int slot = -1;
    if (dungeon && o.props.count("dungeon_slot")) {
     slot = property(o, "dungeon_slot", -1);
     if (slot < 0 || slot >= int(roster.size()) || usedSlots[slot])
      throw std::runtime_error("invalid dungeon slot: " + o.name);
     usedSlots[slot] = true;
     kind = roster[slot];
     if (kind == EnemyKind::Empty) {
      o.visible = false;
      continue;
     }
    } else if (o.props.count("enemy_kind")) {
     kind = hall_enemy_kind(property(o, "enemy_kind", std::string()));
     const auto feet = characterFeet(o);
     if (o.props.contains("encounter")) {
      const auto encounter = m.encounters.find(property(o, "encounter", std::string()));
      if (encounter == m.encounters.end() || !SDL_PointInRectFloat(&feet, &encounter->second))
       throw std::runtime_error("enemy outside its encounter: " + o.name);
      o.encounter = encounter->second;
      o.encounterHome = feet;
     }
     if (room_miniboss(kind)) {
      for (const auto& bounds : json::parse(property(o, "miniboss_areas", std::string("[]")))) {
       const auto rect = bounds.get<std::array<float, 4>>();
       if (rect[0] < 0.f || rect[1] < 0.f || rect[2] <= 0.f || rect[3] <= 0.f ||
           rect[0]+rect[2] > m.w*m.tile || rect[1]+rect[3] > m.h*m.tile)
        throw std::runtime_error("invalid miniboss area: " + o.name);
       o.minibossAreas.push_back({rect[0],rect[1],rect[2],rect[3]});
      }
     }
     if (kind == EnemyKind::Empty || (!o.encounter && (!m.combatArea ||
         (room_miniboss(kind) ? !inMinibossRoom(o, feet) : !SDL_PointInRectFloat(&feet, &m.combatArea->bounds)))))
      throw std::runtime_error("invalid hall enemy: " + o.name);
    }
    if (kind != EnemyKind::Empty) {
     const auto& enemy = enemy_profile(kind);
     const int health = enemy.health * tier_multiplier(tier);
     o.combat = MonsterCombat{health, health, kind, tier};
     o.combat->patrolDelay = idleTime;
     o.props["sprite"] = enemy.sprite;
     if (enemy.patrolSpeed == 0.f) {
      for (const auto* key : {"patrol_min_x", "patrol_max_x", "patrol_speed", "patrol_phase"}) o.props.erase(key);
     } else if (o.props.contains("patrol_min_x")) {
      o.props["patrol_speed"] = enemy.patrolSpeed;
     }
     if (slot >= 0 && enemy.patrolSpeed > 0.f) {
      const auto variation = nextDepth * 0x9e3779b97f4a7c15ULL;
      o.props["patrol_phase"] = property(o, "patrol_phase", 0.f) + .025f * float((variation >> (8 * slot)) & 255);
     }
     if (previous && (preserveCombat || o.encounter || room_miniboss(kind))) {
      const auto old = std::find_if(previous->objects.begin(), previous->objects.end(),
                                    [&](const Object& actor) { return actor.name == o.name && actor.combat; });
      if (old != previous->objects.end() && old->combat->kind == kind) {
       o.combat = old->combat;
       o.combat->tier = tier;
       if (o.combat->health > 0) o.combat->health = std::max(1, health - (o.combat->maxHealth - o.combat->health));
       o.combat->maxHealth = health;
       if (!room_miniboss(kind) || inMinibossRoom(o,characterFeet(*old))) {
        o.x = old->x;
        o.y = old->y;
        o.patrolReverse = old->patrolReverse;
       } else {
        o.combat->phase = AttackPhase::Ready;
        o.combat->attackTime = 0.f;
        o.combat->hitTime = -1.f;
       }
       if (!old->visible && (old->combat->phase == AttackPhase::Flee || old->combat->lightFade >= 0.f))
        o.visible = false;
      }
     }
     if (room_miniboss(kind) && courtyardMode() && courtyard().defeatedGhosts.contains(o.name)) {
      o.visible = false;
      o.combat->health = 0;
     }
    }
    const auto sprite=property(o,"sprite",std::string());
    const int fw=property(o,"frame_width",32),fh=property(o,"frame_height",48),frames=property(o,"frames",1);
    if(sprite.empty() || sprite.find("..")!=std::string::npos || fs::path(sprite).is_absolute() || fw<=0 || fh<=0 || frames<=0 || property(o,"fps",1.f)<=0) throw std::runtime_error("invalid character properties: "+o.name);
    auto palette=property(o,"palette_map",std::string());if(palette.find("..")!=std::string::npos||fs::path(palette).is_absolute())throw std::runtime_error("invalid character palette: "+o.name);
    const bool fades=o.props.count("fade_near")||o.props.count("fade_far");
    if(!o.combat && o.props.count("combat_hp")) {
     const int baseHealth=property(o,"combat_hp",0);
     if(baseHealth<1||baseHealth>10)throw std::runtime_error("invalid combat health: "+o.name);
     const int health = baseHealth * tier_multiplier(tier);
     o.combat=MonsterCombat{health,health,EnemyKind::Crawler,tier};
    }
    if(o.combat&&(fades||property(o,"mana",false)||
                  (!o.encounter && !o.props.count("patrol_min_x") && enemy_profile(o.combat->kind).patrolSpeed > 0.f)))
     throw std::runtime_error("invalid combat character: "+o.name);
    if (o.props.count("flee_range_tiles")) {
     const auto range = property(o, "flee_range_tiles", 0.f);
     const auto rate = property(o, "flee_fps", 0.f);
     const auto speed = property(o, "flee_speed_tiles", defaultCharacterFlightSpeed);
     if (!std::isfinite(range) || range <= 0.f || !std::isfinite(rate) || rate <= 0.f ||
         !std::isfinite(speed) || speed <= 0.f ||
         o.combat || property(o, "mana", false) || o.props.count("patrol_min_x"))
      throw std::runtime_error("invalid flight properties: " + o.name);
     o.flight = CharacterFlight{range, rate, speed};
     if (previous && o.visible) {
      const auto old = std::find_if(previous->objects.begin(), previous->objects.end(), [&](const Object& actor) {
       return actor.name == o.name && actor.flight && actor.flight->elapsed >= 0.f;
      });
      if (old != previous->objects.end()) {
       o.flight->elapsed = old->flight->elapsed;
       o.flight->direction = old->flight->direction;
       o.x = old->x;
       o.y = old->y;
       o.patrolReverse = old->patrolReverse;
       o.visible = old->visible;
      }
     }
    }
    if (property(o, "ghost_spawn_template", false) && (o.visible || !o.flight || property(o, "solid", true)))
     throw std::runtime_error("invalid room ghost template: " + o.name);
    const int spriteFrames = frames + (o.combat ? ReactionCount + enemy_profile(o.combat->kind).extraFrames : 0);
    const bool secondRow = o.flight || (o.combat && o.combat->tier == EnemyTier::Legendary);
    o.art = loadCharacterArt(sprite, palette.empty() ? palette : "Mansion/" + palette,
                            fw * spriteFrames, fh * (secondRow ? 2 : 1));
    if(property(o,"mana",false))o.manaLayers=loadManaLayers(property(o,"mana_layers",std::string()));
    if(o.props.count("patrol_min_x")) {
     float lo=property(o,"patrol_min_x",-1.f),hi=property(o,"patrol_max_x",-1.f),speed=property(o,"patrol_speed",0.f),phase=property(o,"patrol_phase",0.f);
     if(!std::isfinite(lo)||!std::isfinite(hi)||!std::isfinite(speed)||!std::isfinite(phase)||lo<0||hi<=lo||speed<=0||phase<0||hi+o.w>m.w*m.tile) throw std::runtime_error("invalid patrol: "+o.name);
    }
    if(fades) {
     float near=property(o,"fade_near",-1.f),far=property(o,"fade_far",-1.f);
     if(!std::isfinite(near)||!std::isfinite(far)||near<0||far<=near)throw std::runtime_error("invalid fade range: "+o.name);
    }
   }
   for(auto& layer:m.layers) if(layer.name=="entities") for(auto& o:layer.objects) if(o.type=="door") {
    const float rise = property(o, "sprite_rise", 0.f);
    if (!std::isfinite(rise) || rise < 0.f) throw std::runtime_error("invalid door sprite rise: " + o.name);
    for(auto key:{"sprite_closed","sprite_open"}) {auto path=property(o,key,std::string());if(path.empty())continue;
     if(path.find("..")!=std::string::npos||fs::path(path).is_absolute())throw std::runtime_error("invalid door sprite: "+o.name);
     auto tex=assets.texture("Mansion/"+path);float w=0,h=0;
     if(!tex||!SDL_GetTextureSize(tex,&w,&h)||w!=o.w||h!=o.h+rise)throw std::runtime_error("door sprite dimensions do not match: "+o.name);
     SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);
    }
    if (o.props.contains("lock_level") || o.props.contains("lock_sprite") || o.props.contains("lock_frames")) {
     const auto path = property(o, "lock_sprite", std::string());
     const int frames = property(o, "lock_frames", 0);
     const int level = requiredDoorKey(o);
     const float columns = o.w / m.tile;
     if (!o.props.contains("lock_level") || !o.props.at("lock_level").is_number_integer() ||
         !o.props.contains("lock_frames") || !o.props.at("lock_frames").is_number_integer() ||
         level < 1 || level > 2 || frames < 2 || frames > 32 ||
         (columns != 2.f && columns != 3.f && columns != 4.f) || o.h != 2*m.tile || rise != 0.f ||
         o.props.contains("story_condition") || property(o, "hidden_fixture", false) ||
         property(o, "courtyard_gate", std::string()).empty() ||
         property(o, "sprite_closed", std::string()).empty() ||
         property(o, "sprite_open", std::string()).empty() ||
         path.empty() || path.find("..") != std::string::npos || fs::path(path).is_absolute())
      throw std::runtime_error("invalid door lock: " + o.name);
     auto* texture = assets.texture("Mansion/" + path);
     float w=0.f,h=0.f;
     if (!texture || !SDL_GetTextureSize(texture, &w, &h) || w != o.w*frames || h != o.h)
      throw std::runtime_error("door lock dimensions do not match: " + o.name);
     SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
     o.lock = DoorLock{texture, frames};
    }
   }
   for(auto& layer:m.layers) if(layer.name=="entities") for(auto& o:layer.objects) if(o.type=="pickup") {
    const auto path=property(o,"sprite",std::string());
    if(!path.empty()) {if(path.find("..")!=std::string::npos||fs::path(path).is_absolute())throw std::runtime_error("invalid pickup sprite: "+o.name);auto tex=assets.texture("Mansion/"+path);if(!tex)throw std::runtime_error("missing pickup sprite: "+o.name);SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);}
   }
   const auto arrival = !preserve && spawn.empty() && courtyardMode() ? campaignCheckpoint(sections) : spawn;
   float nx=x,ny=y; bool found=preserve;
   if(!preserve) for(auto& l:m.layers)if(l.name=="spawns")for(auto&o:l.objects)if(o.name==arrival){nx=o.x;ny=o.y;found=true;}
   if(!found)throw std::runtime_error("spawn not found: "+arrival);
   if (dungeon && std::find(usedSlots.begin(), usedSlots.end(), false) != usedSlots.end())
    throw std::runtime_error("missing dungeon slot");
   if (dungeon) {
    auto& actors = std::find_if(m.layers.begin(), m.layers.end(),
                                [](const Layer& layer) { return layer.name == "entities"; })->objects;
    prepareSplitBlobs(actors, previous);
   }
   if (m.combatArea && !m.combatArea->packs.empty()) prepareHallGhostPacks(m);
   if (!m.roomGhostSpawns.empty()) {
    auto& actors = std::find_if(m.layers.begin(), m.layers.end(),
                                [](const Layer& layer) { return layer.name == "entities"; })->objects;
    if (std::none_of(actors.begin(), actors.end(), [](const Object& actor) {
         return property(actor, "ghost_spawn_template", false);
        })) throw std::runtime_error("room ghost spawns need a ghost template");
    if (previous) for (const auto& actor : previous->objects) {
     if (!actor.ghostSpawnRoom.empty() && std::any_of(m.roomGhostSpawns.begin(), m.roomGhostSpawns.end(),
          [&](const RoomGhostSpawn& room) { return room.room == actor.ghostSpawnRoom && room.maxCount && room.chance; }))
      actors.push_back(actor);
    }
   }
   const bool enteredFloor = map.name != m.name;
   auto effect=loadStrikeAtlas("VFX/max_strike.png");
   auto poses=m.playerMana?loadStrikeAtlas("Mansion/Characters/max_mana_strike.png"):nullptr;
   map=std::move(m);x=nx;y=ny;strikeEffect=effect;strikePoses=poses;strikeTime=-1.f;
   cacheWallLightReceivers();
   if (!map.darkness) darknessChase.reset();
   if (!sections.empty() || restoration.contains(name)) restoration.insert_or_assign(name, std::move(sections));
   floorName = std::move(nextFloor);
   dungeonDepth = nextDepth;
   if (campaignMode()) addCampaignStations();
   if (!preserve) {
    cabinetSlide = 0.f;
    advancePowerLevers(powerLeverDuration);
    darknessChase.reset();
    darknessVignetteStrength = 0.f;
    cameraShake = {};
    shop.reset();
    artwork.reset();
    for (auto& actor : layer("entities")->objects)
     if (actor.combat && pointLit(characterFeet(actor))) actor.visible = false;
    memoryDrops.clear();
    enemyShots.clear();
    blobPuddles.clear();
    if (dungeon && !deeper) courtyardClearedDepth = 0;
    if (!deeper) dungeonHealth = maxDungeonHealth();
    dungeonGrace = combatMap() ? .48f : 0.f;
   }
   if (map.name == courtyardRoom || spriteRoomMode()) loadRadioScripts();
   if (spriteRoomMode()) {
    radio.reset();
    pendingRadio.clear();
    spriteRoomRadioZone.clear();
   }
   if (!preserve) {
    vignette = targetVignette();
    ghostVignetteStrength = 0.f;
   }
   if (enteredFloor || !preserve) {
    nextHallSpawnCheck = idleTime;
    updateHallGhostPacks();
   }
   if (!preserve && !map.roomGhostSpawns.empty()) spawnRoomGhosts();
   if (campaignMode()) addCampaignHaunts();
   for (auto& door : layer("entities")->objects) if (door.lock) {
    door.lock->opened = doorOpen(door);
    door.lock->breakTime = door.lock->frames * DoorLock::frameSeconds;
   }
   updatePatrols();
   if (preserve) updateCamera(0); else resetCamera();
   loadedMapFile = filename;
   observedMap = stamp;
   SDL_Log("%s map: %s", preserve ? "Reloaded" : "Loaded", loadedMapFile.c_str());
   return true;
  } catch(const std::exception& e) { message=localizedFormat(source_text("Map error: {0}"), {e.what()}); messageTime=8;log_warn("%s: %s", requestedName.c_str(), e.what());return false; }
 }
 Layer* layer(const std::string& n){for(auto& l:map.layers)if(l.name==n)return &l;return nullptr;}
 bool collisionActive(const Object& obstacle) const {
  if (vacated(obstacle)) return false;
  if (obstacle.props.contains("story_condition") && !objectActive(obstacle)) return false;
  if (obstacle.repair == RepairProp::None) return true;
  const bool unfinished = repairs.next(obstacle.repair) != nullptr;
  return unfinished != property(obstacle, "after_repair", false);
 }
 bool blocked(float px,float py) {
  float hw=map.footW/2.f,fh=float(map.footH);
  if(px-hw<0||py-fh<0||px+hw>map.w*map.tile||py>map.h*map.tile)return true;
  // Substeps can leave a foot a fraction of a pixel past a shared edge.
  constexpr float edgeTolerance = .001f;
  const auto hits = [&](const Object& obstacle) {
   return overlap(px-hw+edgeTolerance,py-fh+edgeTolerance,map.footW-2*edgeTolerance,fh-2*edgeTolerance,obstacle);
  };
  if(auto l=layer("collision")) for(auto& o:l->objects) if(hits(o)&&collisionActive(o))return true;
  if(auto l=layer("entities")) for(auto& o:l->objects) {
   if(o.type=="door"&&hits(o)&&!doorOpen(o))return true;
   if(o.type=="character"&&objectActive(o)&&property(o,"solid",true)) {
    Object feet;
    feet.w=property(o,"foot_width",14.f);feet.h=property(o,"foot_height",8.f);
    feet.x=o.x+o.w/2-feet.w/2;feet.y=o.y+o.h-feet.h+property(o,"foot_offset",0.f);
    if(hits(feet))return true;
   }
  }
  return false;
 }
 bool refreshMap(bool force = false) {
  const Uint64 now = SDL_GetTicks();
  if ((!force && now < nextMapCheck) || repairs.active() || stairTransition || !dialogue.empty() || shop ||
      artwork || hoshiFarewell || (force && (campaignDialogue || inventoryPanel || darknessChase))) return false;
  nextMapCheck = now + 350;
  SDL_PathInfo stamp{};
  if (loadedMapFile.empty() || !SDL_GetPathInfo(loadedMapFile.c_str(), &stamp)) return false;
  if (!force && stamp.modify_time == observedMap.modify_time && stamp.size == observedMap.size) return false;
  observedMap = stamp;
  if (!load(map.name, "", true)) return false;
  if (blocked(x, y)) {
   float best = INFINITY;
   SDL_FPoint nearest{x, y};
   for (int row = 0; row < map.h; ++row) for (int col = 0; col < map.w; ++col) {
    const SDL_FPoint point{(col + .5f) * map.tile, (row + .75f) * map.tile};
    const float distance = std::hypot(point.x - x, point.y - y);
    if (distance < best && !blocked(point.x, point.y)) {
     best = distance;
     nearest = point;
    }
   }
   x = nearest.x;
   y = nearest.y;
   resetCamera();
  }
  return true;
 }
 void move(float dx, float dy) {
  const int steps = std::max(1, int(std::ceil(std::max(std::abs(dx), std::abs(dy))/movementSubstep)));
  dx /= steps;
  dy /= steps;
  for (int i = 0; i < steps; ++i) {
   if (!blocked(x+dx, y)) x += dx;
   if (!blocked(x, y+dy)) y += dy;
  }
 }
 Object* nearbyDialogue() {
   auto* entities = layer("entities");
   if (!entities) return nullptr;
   Object* best = nullptr;
   float closest = INFINITY;
   for (auto& actor : entities->objects) {
     if (actor.type != "character" || !objectActive(actor) ||
         (!actor.props.contains("dialogue") && !actor.props.contains("dialogue_scene")) ||
         actor.props.contains("patrol_min_x")) continue;
     const auto feet = characterFeet(actor);
     const float distance = std::hypot(x - feet.x, y - feet.y);
     if (distance > property(actor, "interaction_distance", 28.f) || distance >= closest ||
         (courtyardMode() && !clearInspectionPath(feet.x, feet.y))) continue;
     best = &actor;
     closest = distance;
   }
   if (best || !courtyardMode()) return best;
   const auto* station = inspectionTarget();
   if (!station || property(*station, "courtyard_action", std::string()) != "shop") return nullptr;
   const auto vendor = property(*station, "shop_vendor", std::string());
   const auto actor = std::find_if(entities->objects.begin(), entities->objects.end(), [&](const Object& candidate) {
     return candidate.type == "character" && objectActive(candidate) &&
            candidate.props.contains("dialogue_full_portrait") &&
            property(candidate, "shop_vendor", std::string()) == vendor;
   });
   return actor == entities->objects.end() ? nullptr : &*actor;
 }
 DialogueChoice chooseDialogue(const Object& actor, std::string_view event) const {
   DialogueChoice choice;
   if (!courtyardMode()) return choice;
   const auto& progress = courtyard();
   const auto& id = actor.name;
   const auto seen = [&](std::string_view scene) { return progress.completedScenes.contains(scene); };
   const auto clue = [&](std::string_view item) { return progress.readClues.contains(item); };
   const auto lit = [&](std::string_view section) { return progress.litSections.contains(section); };
   const auto once = [&](std::string_view scene, std::string_view variant) {
     choice.variant = variant;
     choice.receipts.push_back(scene);
   };
   if (id == "npc_redhead") {
     if (!progress.metHoshi) choice.closing = progress.has_radio() ? "dialogue_radio_ready" : "dialogue_spare_radio";
     else {
       choice.variant = "dialogue_waiting";
       if (progress.cabinetMoved) {
         const bool partial = lit("kitchen_preparation") || lit("kitchen_center") || lit("kitchen_passage");
         choice.variant = partial ? "dialogue_partial" : "dialogue_dark";
       }
     }
   } else if (id == "hoshi_kitchen") {
     if (!seen("hoshi_kitchen")) {
       choice.opening = "dialogue_opening";
       choice.receipts.push_back("hoshi_kitchen");
     }
     if (storyCondition("west_stairs_restored")) choice.variant = "dialogue_landing";
   } else if (id == "hoshi_upstairs") {
     if (!seen("hoshi_room")) {
       choice.opening = "dialogue_opening";
       choice.receipts.push_back("hoshi_room");
     }
     const bool bench = lit("hoshi_workbench");
     const bool bed = lit("hoshi_bed");
     if (bench && bed) {
       if (seen("hoshi_restored")) choice.variant = "dialogue_restored_idle";
       else once("hoshi_restored", "dialogue_restored");
     } else if (bench) choice.variant = "dialogue_bench";
     else if (bed) choice.variant = "dialogue_bed";
   } else if (id == "hoshi_merchant" && !seen("hoshi_shop")) {
     once("hoshi_shop", "dialogue_first");
   } else if (event == "mari_key") {
     choice.opening = progress.escapedDarkness ? "dialogue_chase" : "dialogue_opening";
   } else if (id == "mari_bartender") {
     const bool cards = clue("mari_cards") || clue("mari_upstairs_cards");
     const bool roses = clue("mari_rose_journal");
     if (!seen("mari_bar")) once("mari_bar", "dialogue_first");
     else if (cards && roses && !seen("mari_clues")) once("mari_clues", "dialogue_clues");
     else if (repairs.next(RepairProp::MariBed) == nullptr && !seen("mari_bed"))
       once("mari_bed", "dialogue_bed");
     else if (cards && !roses) choice.variant = "dialogue_cards";
     else if (roses && !cards) choice.variant = "dialogue_roses";
   } else if (event == "alpina_quest") {
     if (!progress.hasMariKey) {
       const bool readEvidence = clue("alpina_tape_recorder") || clue("alpina_repeat_door") || clue("alpina_doubled_plans");
       choice.variant = readEvidence ? "dialogue_locked_clues" : "dialogue_locked";
     } else if (progress.alpinaQuest == AlpinaQuest::ReturnToAlpina || progress.deepestDescent >= alpinaTargetDepth) {
       choice.variant = progress.alpinaQuest == AlpinaQuest::NotStarted ? "dialogue_early" : "dialogue_reward";
       if (progress.defeatedTenthGuardian) choice.followup = "dialogue_guardian";
       choice.closing = "dialogue_handover";
     } else if (progress.alpinaQuest == AlpinaQuest::ReachTenthFloor) {
       choice.variant = "dialogue_waiting";
     } else if (progress.deepestDescent > 0) choice.variant = "dialogue_known_basement";
   } else if (id == "alpina_upstairs") {
     if (!seen("alpina_room")) once("alpina_room", "dialogue_first");
     else if (clue("alpina_tape_recorder") && !seen("alpina_tapes")) once("alpina_tapes", "dialogue_tapes");
     else if (clue("alpina_doubled_plans") && !seen("alpina_plans")) once("alpina_plans", "dialogue_plans");
   }
   return choice;
 }
 SDL_Texture* dialogueTexture(const std::string& path) {
   if (path.empty() || path.find("..") != std::string::npos || fs::path(path).is_absolute()) return nullptr;
   return assets.texture(path);
 }
 SDL_Texture* dialoguePoseTexture(const std::string& path) {
   constexpr std::string_view thigh = "Visual-Novel/characters/hoshi/poses/thigh-up-";
   if (hoshiFullBody && !spriteRoomMode() && path.starts_with(thigh)) {
     const auto fullBody = "Visual-Novel/characters/hoshi/poses/full-body-" + path.substr(thigh.size());
     if (auto* texture = dialogueTexture(fullBody)) return texture;
   }
   return dialogueTexture(path);
 }
 void beginDialogue(const Object& o) {
   if (beginCampaignTalk(o)) return;
   auto fullPortrait = dialogueAssetPath(property(o, "dialogue_full_portrait", std::string()));
   if (const auto vendor = shopVendor(property(o, "shop_vendor", std::string())); fullPortrait.empty() && vendor) {
     openShop(*vendor);
     return;
   }
   try {
     const auto event = property(o, "story_dialogue", std::string());
     auto choice = chooseDialogue(o, event);
     std::vector<DialogueLine> lines;
     if (fullPortrait.empty()) choice.receipts.clear();
     if (!dialogueTexture(fullPortrait)) fullPortrait.clear();
     const auto append = [&](std::string_view variant) {
       if (variant.empty() || !o.props.contains(std::string(variant))) return;
       const auto script = json::parse(property(o, std::string(variant), std::string()));
       if (!script.is_array() || script.empty() || lines.size() + script.size() > 32)
         throw std::runtime_error("invalid dialogue lines");
       for (const auto& entry : script) {
         DialogueLine line{entry.at("text").get<std::string>(), dialogueAssetPath(entry.value("portrait", std::string())),
                           entry.value("speaker", std::string()), dialogueAssetPath(entry.value("pose", std::string()))};
         if (line.text.empty()) throw std::runtime_error("empty dialogue line");
         if (fullPortrait.empty() && !dialogueTexture(line.portrait)) line.portrait.clear();
         lines.push_back(std::move(line));
       }
     };
     append(choice.opening);
     // Keep older maps playable when their actor only has the original script.
     auto variant = choice.variant;
     if (variant == "dialogue_early" && !o.props.contains("dialogue_early")) variant = "dialogue_reward";
     append(o.props.contains(std::string(variant)) ? variant : "dialogue");
     append(choice.followup);
     append(choice.closing);
     if (lines.empty()) throw std::runtime_error("missing dialogue");
     dialogueFullPortrait = std::move(fullPortrait);
     dialogueReceipts = std::move(choice.receipts);
     dialogue = std::move(lines);
     dialogueIndex = 0;
     dialogueSpeaker = property(o, "display_name", std::string(source_text("Hoshi")));
     dialogueActor = o.name;
     dialogueEvent = event;
     dialogueBottomPortrait = property(o, "dialogue_bottom_portrait", false);
     if (mansionInspection()) messageTime = 0.f;
     if (courtyardMode() && !courtyard().introduced && property(o, "courtyard_intro", false)) {
       auto next = courtyard();
       next.introduced = true;
       commitCourtyard(std::move(next));
     }
     moving = false;
   } catch (const std::exception& e) {
     message = source_text("Couldn’t load the conversation.");
     messageTime = 3;
     log_warn("%s / %s: %s", map.name.c_str(), o.name.c_str(), e.what());
   }
 }

 void finishDialogue(bool completed) {
   dialogue.clear();
   if (!completed || !courtyardMode()) return;
   auto next = courtyard();
   bool changed = false;
   std::string notice;
   for (const auto receipt : dialogueReceipts) changed |= next.completedScenes.emplace(receipt).second;
   if (map.name == courtyardRoom && dialogueActor == "npc_redhead" && !next.metHoshi) {
     next.metHoshi = next.introduced = changed = true;
   } else if (dialogueEvent == "mari_key" && !next.hasMariKey) {
     next.hasMariKey = changed = true;
     notice = source_text("Received the level 1 key.");
   } else if (dialogueEvent == "alpina_quest" && next.hasMariKey && next.alpinaQuest != AlpinaQuest::MovedIn) {
     if (next.alpinaQuest == AlpinaQuest::ReturnToAlpina || next.deepestDescent >= alpinaTargetDepth) {
       next.alpinaQuest = AlpinaQuest::MovedIn;
       notice = source_text("Received the level 2 key.");
     } else if (next.alpinaQuest == AlpinaQuest::NotStarted) {
       next.alpinaQuest = AlpinaQuest::ReachTenthFloor;
       notice = source_text("Alpina’s quest · Reach level ten.");
     }
   }
   if ((changed || !notice.empty()) && commitCourtyard(std::move(next)) && !notice.empty()) {
     message = std::move(notice);
     messageTime = 4.f;
   }
 }
 bool campaignMode() const { return courtyardMode() && courtyard().storyCampaign && campaignScript.is_object(); }
 bool plot(std::string_view flag) const { return campaignMode() && courtyard().storyFlags.contains(flag); }
 std::string_view campaignEnding() const {
  for (const auto* id : {"ending_death", "ending_hoshi", "ending_mari", "ending_wake"})
   if (plot(id)) return id;
  return {};
 }
 bool loadCampaignScript() {
  try {
   campaignScript = read(location_paths::from_utf8(assets.path("Mansion/Story/courtyard.json")));
   const auto& nodes = campaignScript.at("scenes");
   if (!nodes.is_object() || nodes.empty() || !campaignScript.at("calls").is_object() ||
       !campaignScript.at("notes").is_object()) throw std::runtime_error("invalid campaign script");
   for (const auto& [id, node] : nodes.items()) {
    if (!node.at("speaker").is_string() || !node.at("lines").is_array() || node.at("lines").empty())
     throw std::runtime_error("missing dialogue in " + id);
    if (node.contains("options_from") &&
        !nodes.at(node.at("options_from").get<std::string>()).at("options").is_array())
     throw std::runtime_error("invalid shared dialogue options in " + id);
    for (const auto& option : node.value("options", json::array()))
     if (!nodes.contains(option.at("next").get<std::string>()))
      throw std::runtime_error("unknown dialogue destination in " + id);
   }
   constexpr auto novelPath = "Visual-Novel/Scenes/reality.json";
   novelScenes = nullptr;
   if (assets.exists(novelPath)) {
    novelScenes = read(location_paths::from_utf8(assets.path(novelPath))).at("reality");
    if (!novelScenes.is_object() || !novelScenes.contains("prologue")) throw std::runtime_error("invalid reality scenes");
    for (const auto& [id, node] : novelScenes.items()) {
     if (!node.at("speaker").is_string() || !node.at("lines").is_array() || node.at("lines").empty())
      throw std::runtime_error("missing reality dialogue in " + id);
     const auto exit = node.value("exit", std::string("title"));
     if (exit != "title" && exit != "mansion") throw std::runtime_error("unknown reality exit in " + id);
     if (node.contains("next") && !novelScenes.contains(node.at("next").get<std::string>()))
      throw std::runtime_error("unknown reality destination in " + id);
     for (const auto& option : node.value("options", json::array()))
      if (!novelScenes.contains(option.at("next").get<std::string>()))
       throw std::runtime_error("unknown reality choice destination in " + id);
    }
    for (const auto& [id, node] : nodes.items())
     if (node.contains("epilogue") && !novelScenes.contains(node.at("epilogue").get<std::string>()))
      throw std::runtime_error("unknown epilogue for " + id);
   }
   for (const auto& [id, note] : campaignScript.at("notes").items())
    campaignScript["scenes"][id] = {{"speaker", note.at("title")}, {"lines", json::array({note.at("text")})},
                                    {"set", json::array({"read_" + id})}};
   return true;
  } catch (const std::exception& e) {
   SDL_Log("Campaign script: %s", e.what());
   campaignScript = nullptr;
   novelScenes = nullptr;
   return false;
  }
 }
 std::string campaignPortrait(std::string_view speaker) {
  auto* entities = layer("entities");
  if (!entities) return {};
  for (const auto& actor : entities->objects) {
   if (property(actor, "display_name", std::string()) != speaker) continue;
   const auto portrait = property(actor, "dialogue_full_portrait", std::string());
   if (!portrait.empty()) return dialogueAssetPath(portrait);
  }
  return {};
 }
 bool beginCampaignScene(const std::string& id, std::string actor = {}) {
  const auto& scenes = campaignScript.at("scenes");
  const auto& node = scenes.at(id);
  const auto& optionsNode = node.contains("options_from")
      ? scenes.at(node.at("options_from").get<std::string>()) : node;
  campaignDialogue = CampaignDialogue{id, {}, 0, false, node.value("radio", false)};
  const auto speaker = node.at("speaker").get<std::string>();
  const auto hasFlag = [&](std::string_view flag) { return plot(flag); };
  campaignDialogue->options = story_choices(optionsNode, hasFlag);
  dialogue = story_lines(node, hasFlag);
  for (auto& line : dialogue) line.pose = dialogueAssetPath(std::move(line.pose));
  dialogueIndex = 0;
  dialogueSpeaker = speaker;
  dialogueActor = std::move(actor);
  dialogueFullPortrait = campaignDialogue->radio ? std::string{} : campaignPortrait(speaker);
  if (id == "mari_show") dialogueFullPortrait.clear();
  if (id == "hoshi_date") audio.play_sound("Flash_Light");
  dialogueBottomPortrait = false;
  moving = false;
  strikeTime = -1.f;
  return true;
 }
 void closeCampaignDialogue() {
  campaignDialogue.reset();
  dialogue.clear();
  dialogueActor.clear();
  dialogueFullPortrait.clear();
 }
 bool completeCampaignNode(const std::string& id) {
  const auto& node = campaignScript.at("scenes").at(id);
  const auto cost = node.value("cost", 0);
  if (cost > repairs.memory_orbs()) {
   message = localizedFormat(source_text("You need {0} memory."), {std::to_string(cost)});
   messageTime = 4.f;
   return false;
  }
  auto next = courtyard();
  bool changed = cost > 0;
  for (const auto& flag : node.value("set", json::array())) changed |= next.storyFlags.insert(flag.get<std::string>()).second;
  for (const auto& flag : node.value("clear", json::array())) changed |= next.storyFlags.erase(flag.get<std::string>()) > 0;
  const auto effect = node.value("effect", std::string());
  if (effect == "meet_hoshi") {
   next.metHoshi = next.introduced = true;
   changed = true;
  } else if (effect == "meet_mari") {
   next.hasMariKey = true;
   changed = true;
  }
  if (changed && node.contains("epilogue") && novelScenes.is_object())
   next.novel = NovelPosition{node.at("epilogue").get<std::string>(), 0};
  if (changed && !commitCourtyard(std::move(next), cost)) return false;
  if (changed && (id == "offer_hoshi" || id == "offer_mari")) addCampaignHaunts();
  if (!campaignEnding().empty()) {
   endingElapsed = 0.f;
   audio.clear_effects();
  }
  return true;
 }
 void advanceCampaignDialogue(int direction, bool confirm, bool cancel) {
  auto& session = *campaignDialogue;
  if (cancel) { closeCampaignDialogue(); return; }
  if (session.choosing) {
   const int count = int(session.options.size());
   if (direction) session.selected = std::size_t((int(session.selected) + count + direction) % count);
   if (confirm) {
    const auto next = session.options[session.selected].second;
    const auto& node = campaignScript.at("scenes").at(next);
    const auto cost = node.value("cost", 0);
    if (cost > repairs.memory_orbs()) {
     message = localizedFormat(source_text("You need {0} memory."), {std::to_string(cost)});
     messageTime = 4.f;
     closeCampaignDialogue();
     return;
    }
    if (node.value("commit_on_select", false) && !completeCampaignNode(next)) {
     closeCampaignDialogue();
     return;
    }
    beginCampaignScene(next, dialogueActor);
   }
   return;
  }
  if (!confirm) return;
  if (dialogueIndex + 1 < dialogue.size()) { ++dialogueIndex; return; }
  const bool committed = campaignScript.at("scenes").at(session.node).value("commit_on_select", false);
  if ((!committed && !completeCampaignNode(session.node)) || session.options.empty()) {
   closeCampaignDialogue();
   return;
  }
  session.choosing = true;
 }
 void beginFarewellDialogue(const char* node) {
  beginCampaignScene(node);
  dialogueFullPortrait.clear();
 }
 bool tryHoshiFarewell() {
  if (!plot("offered_hoshi") || plot(hoshiFarewellComplete) || !inHoshiRoom({x, y}) ||
      !dialogue.empty() || campaignDialogue || campaignJournal || !campaignEnding().empty() ||
      stairTransition || shop || inventoryPanel || languageMenu || repairs.active() || darknessChase ||
      progressResetDelay > 0.f) return false;
  hoshiFarewell.emplace();
  hoshiFarewell->artReady = hoshiFarewellArt.load(assets);
  audio.clear_effects();
  beginFarewellDialogue("hoshi_farewell_open");
  return true;
 }
 bool finishHoshiFarewell() {
  auto next = courtyard();
  next.storyFlags.insert(hoshiFarewellComplete);
  next.storyFlags.insert(hoshiFarewell->admitted ? "hoshi_farewell_admitted" : "hoshi_farewell_hoped");
  if (!commitCourtyard(std::move(next))) return false;
  hoshiFarewell.reset();
  addHoshiRoomShadows();
  dungeonGrace = std::max(dungeonGrace, 1.4f);
  hoshiReveal = .65f;
  vignette = targetVignette();
  resetCamera();
  return true;
 }
 void updateHoshiFarewell(float dt, const bool* k) {
  using Phase = FarewellPhase;
  auto& scene = *hoshiFarewell;
  const auto key = app.frame().key;
  const bool enter = edge(k, SDL_SCANCODE_RETURN) || edge(k, SDL_SCANCODE_KP_ENTER) || key == App::Key::Enter;
  if (campaignDialogue) {
   const bool up = edge(k, SDL_SCANCODE_UP) || edge(k, SDL_SCANCODE_W) || key == App::Key::Up;
   const bool down = edge(k, SDL_SCANCODE_DOWN) || edge(k, SDL_SCANCODE_S) || key == App::Key::Down;
   if (scene.phase == Phase::Opening) scene.tick += dt * hoshiFarewellArt.fps();
   advanceCampaignDialogue(int(down) - int(up), enter, false);
   dialogueFullPortrait.clear();
   if (campaignDialogue) {
    if (campaignDialogue->node == "hoshi_farewell_admit") scene.admitted = true;
    return;
   }
   switch (scene.phase) {
    case Phase::Opening: scene.phase = Phase::Rise; scene.tick = 0.f; break;
    case Phase::Question: scene.phase = Phase::Cover; break;
    case Phase::Silhouette: scene.phase = Phase::Fall; break;
    case Phase::Empty: scene.phase = Phase::Finale; scene.tick = float(hoshiFarewellArt.collapse_end()); break;
    default: break;
   }
   return;
  }
  if (scene.phase == Phase::Save) {
   if (enter) finishHoshiFarewell();
   return;
  }
  scene.tick += dt * hoshiFarewellArt.fps();
  const auto pauseAt = [&](int tick, Phase phase, const char* node) {
   if (scene.tick < tick) return;
   scene.tick = float(tick);
   scene.phase = phase;
   beginFarewellDialogue(node);
  };
  switch (scene.phase) {
   case Phase::Rise:
    pauseAt(hoshiFarewellArt.question_tick(), Phase::Question, "hoshi_farewell_question");
    break;
   case Phase::Cover:
    pauseAt(hoshiFarewellArt.silhouette_tick(), Phase::Silhouette, "hoshi_farewell_silhouette");
    break;
   case Phase::Fall:
    pauseAt(hoshiFarewellArt.collapse_end() - 1, Phase::Empty, "hoshi_farewell_empty");
    break;
   case Phase::Finale:
    if (scene.tick >= hoshiFarewellArt.blackout_end()) {
     scene.phase = Phase::Save;
     finishHoshiFarewell();
    }
    break;
   default: break;
  }
 }
 bool hoshiRoomReady() const { return courtyard().litSections.contains("hoshi_bed") && courtyard().litSections.contains("hoshi_workbench"); }
 bool mariRoomReady() const { return plot("mari_room_bed") && plot("mari_room_music"); }
 bool beginCampaignTalk(const Object& actor) {
  if (const auto scene = property(actor, "dialogue_scene", std::string()); courtyardMode() && !scene.empty()) {
   if ((campaignScript.is_object() || loadCampaignScript()) && campaignScript.at("scenes").contains(scene))
    return beginCampaignScene(scene, actor.name);
   campaignNotice(source_text("Couldn’t load the conversation."));
   return true;
  }
  if (!campaignMode()) return false;
  if (actor.name == "npc_redhead" && !courtyard().metHoshi) return beginCampaignScene("hoshi_first");
  if (actor.name == "npc_alpina" && !plot("altar_open")) return beginCampaignScene("alpina_hut");
  if (actor.name == "npc_alpina") {
   return beginCampaignScene("alpina_instruction");
  }
  if (actor.name == "npc_mari" && !courtyard().hasMariKey) return beginCampaignScene("mari_first");
  if (actor.name == "hoshi_upstairs" || actor.name == "hoshi_merchant") {
   if (hoshiRoomReady() && !plot("plan_hoshi")) return beginCampaignScene("hoshi_ask");
   if (!plot("know_hoshi")) return beginCampaignScene("hoshi_history");
  }
  if (actor.name == "mari_bartender") {
   if (mariRoomReady() && !plot("plan_mari")) return beginCampaignScene("mari_ask");
   if (!plot("know_mari")) return beginCampaignScene("mari_history");
  }
  return false;
 }
 bool campaignActionVisible(std::string_view id) const {
  if (!campaignMode()) return false;
  if (id == "artifact_hoshi") return !plot("offered_hoshi") && hoshiUpstairs();
  if (id == "artifact_mari" || id == "mari_bed_station" || id == "mari_music_station")
   return !plot("offered_mari") && courtyard().hasMariKey;
  if (id == "hall_studio") return plot("plan_hoshi") && !plot("offered_hoshi") && !plot("date_hoshi");
  if (id == "hall_stage") return plot("plan_mari") && !plot("offered_mari") && !plot("show_mari");
  if (id == "hall_bar") return plot("plan_mari") && !plot("offered_mari") && !plot("date_mari");
  if (id == "depth_resume") return courtyard().deepestDescent >= 10;
  return true;
 }
 void campaignNotice(std::string_view source) {
  message = source;
  messageTime = 4.f;
 }
 void interactCampaign(std::string_view id) {
  if (id == "artifact_hoshi") {
   beginCampaignScene(plot("has_hoshi") ? "return_hoshi" : plot("know_hoshi") ? "hoshi_item" : "hoshi_history");
  } else if (id == "artifact_mari") {
   beginCampaignScene(plot("has_mari") ? "return_mari" : plot("know_mari") ? "mari_item" : "mari_history");
  } else if (id == "altar") {
   if (!plot("altar_open")) campaignNotice(source_text("Talk to Alpina in the cottage beyond the east fence first."));
   else beginCampaignScene("altar");
  } else if (id == "mari_bed_station" || id == "mari_music_station") {
   const bool bed = id == "mari_bed_station";
   if (plot(bed ? "mari_room_bed" : "mari_room_music"))
    campaignNotice(mariRoomReady() ? source_text("The room is restored. Mari is waiting at the counter in the hall.") : source_text("This section has already been restored."));
   else beginCampaignScene(bed ? "room_mari_bed" : "room_mari_music");
  } else if (id == "hall_studio") {
   if (!plot("know_hoshi")) beginCampaignScene("hoshi_history");
   else if (!plot("built_hoshi")) beginCampaignScene("build_hoshi");
   else if (!plot("memory_hoshi")) beginCampaignScene("hoshi_memory");
   else beginCampaignScene("hoshi_date");
  } else if (id == "hall_stage") {
   if (!plot("know_mari")) beginCampaignScene("mari_history");
   else if (!plot("built_stage")) beginCampaignScene("build_stage");
   else if (!plot("built_bar")) campaignNotice(source_text("Mari is waiting for the bar by the stage to be ready."));
   else if (!plot("memory_mari")) beginCampaignScene("mari_memory");
   else beginCampaignScene("mari_show");
  } else if (id == "hall_bar") {
   if (!plot("know_mari")) beginCampaignScene("mari_history");
   else if (!plot("built_bar")) beginCampaignScene("build_bar");
   else if (!plot("show_mari")) campaignNotice(source_text("Go to the stage and stay for the show."));
   else beginCampaignScene("mari_date");
  } else if (id == "depth_resume") {
   constexpr std::array rooms{"mansion_basement_320", "mansion_basement_cistern_320", "mansion_basement_stores_320"};
   const auto depth = std::min(finalDepth, courtyard().deepestDescent / 10 * 10);
   stairTransition = StairTransition{rooms[(depth - 1) % rooms.size()], "from_hall"};
   stairTransition->resumeDepth = depth;
  } else if (id == "depth_exit") {
   stairTransition = StairTransition{groundRoom, "altar"};
  } else if (id == "alpina_artifact") {
   beginCampaignScene(plot("has_alpina") ? "return_alpina" : "alpina_room");
  } else if (campaignScript.at("notes").contains(id)) {
   beginCampaignScene(std::string(id));
  }
 }
 SDL_FPoint campaignAnchor(std::string_view id) {
  for (const auto& point : layer("spawns")->objects)
   if (point.name == id) return {point.x, point.y};
  return {x, y};
 }
 bool campaignWalkable(SDL_FPoint point) {
  const int column = int(std::floor(point.x / map.tile)), row = int(std::floor(point.y / map.tile));
  return column >= 0 && column < map.w && row >= 0 && row < map.h &&
      layer("floor")->data[row * map.w + column] && !blocked(point.x, point.y);
 }
 void addCampaignStation(std::string id, std::string prompt, SDL_FPoint point) {
  auto* entities = layer("entities");
  const auto free = [&](SDL_FPoint candidate) {
   return campaignWalkable(candidate) && std::none_of(entities->objects.begin(), entities->objects.end(),
       [&](const auto& other) {
        return other.type == "campaign_action" && std::hypot(other.x - candidate.x, other.y - candidate.y) < 17.f;
       });
  };
  if (!free(point)) {
   std::optional<SDL_FPoint> nearest;
   float distance = 48.f;
   for (int dy = -40; dy <= 40; dy += 8) for (int dx = -40; dx <= 40; dx += 8) {
    const SDL_FPoint candidate{point.x + dx, point.y + dy};
    const float d = std::hypot(float(dx), float(dy));
    if (d < distance && free(candidate)) { nearest = candidate; distance = d; }
   }
   if (!nearest) {
    SDL_Log("No floor for campaign station %s in %s", id.c_str(), map.name.c_str());
    return;
   }
   point = *nearest;
  }
  Object station;
  station.name = std::move(id);
  station.type = "campaign_action";
  station.x = point.x;
  station.y = point.y;
  station.props["prompt"] = std::move(prompt);
  station.props["interaction_distance"] = 25.f;
  entities->objects.push_back(std::move(station));
 }
 void addCampaignProp(std::string sprite, SDL_FPoint point, float width, float height, std::string flag = {}) {
  Object prop;
  prop.type = "sprite";
  prop.x = point.x - width / 2.f;
  prop.y = point.y - height;
  prop.w = width;
  prop.h = height;
  prop.props["sprite"] = std::move(sprite);
  if (!flag.empty()) prop.props["campaign_flag"] = std::move(flag);
  layer("props_depth")->objects.push_back(std::move(prop));
 }
 void addCampaignStations() {
  const auto station = [&](const char* id, const char* title, const char* spawn, float dx, float dy) {
   const auto point = campaignAnchor(spawn);
   addCampaignStation(id, title, {point.x + dx, point.y + dy});
  };
  if (map.name == courtyardRoom) {
   station("altar", source_text("Altar"), "altar", 0, 0);
   station("hall_studio", source_text("Hoshi’s photo studio"), "hall", 53, -20);
   station("hall_stage", source_text("Mari’s stage"), "hall", -30, -40);
   station("hall_bar", source_text("Bar by the stage"), "bar", 25, 30);
   station("depth_resume", source_text("Return to a cleared level"), "from_basement", 14, 16);
   station("alpina_note", source_text("Read Alpina’s plans"), "alpina", 18, -17);
   for (const auto& item : layer("entities")->objects) {
    if (item.name == "hall_studio") {
     addCampaignProp("Locations/Hoshi-Room/objects/tripod_camera/front.png", {item.x - 12, item.y - 7}, 25, 34, "built_hoshi");
     addCampaignProp("Locations/Hoshi-Kitchen/photo_line.png", {item.x + 14, item.y - 13}, 43, 24, "built_hoshi");
    } else if (item.name == "hall_bar") {
     addCampaignProp("Props/Sprites/objects/counter/front.png", {item.x - 14, item.y - 4}, 42, 24, "built_bar");
    }
   }
  } else if (map.name == courtyardUpstairs) {
   station("artifact_hoshi", source_text("Hoshi’s Polaroid"), "start", 42, 2);
   station("hoshi_note", source_text("Read the note about the canceled photo shoot"), "start", 20, -23);
   station("artifact_mari", source_text("Mari’s voice recorder"), "upper_east_landing", 0, -13);
   station("mari_bed_station", source_text("Restore Mari’s bed"), "upper_east_landing", 27, -20);
   station("mari_music_station", source_text("Restore the recording area"), "upper_east_landing", -29, -23);
   station("mari_note", source_text("Read the audition list"), "upper_east_landing", -27, 8);
   for (const auto& item : layer("entities")->objects) {
    if (item.name == "mari_bed_station")
     addCampaignProp("Locations/Courtyard/narrow_bed.png", {item.x + 4, item.y - 7}, 25, 30, "mari_room_bed");
    if (item.name == "mari_music_station")
     addCampaignProp("Locations/Mari-Room/objects/reading_table/front.png", {item.x - 7, item.y - 8}, 25, 25, "mari_room_music");
   }
  } else if (map.name == alpinaDepthRoom) {
   for (auto& item : layer("triggers")->objects)
    if (item.type == "stairs" && property(item, "dungeon_descent", false)) item.visible = false;
   station("alpina_artifact", source_text("Alpina’s artifact"), "from_hall", 4, 53);
   station("depth_exit", source_text("Return to the altar"), "from_hall", 45, 80);
   addCampaignProp("Locations/Courtyard/narrow_bed.png", {94, 146}, 31, 42);
   addCampaignProp("Props/Sprites/objects/photo_desk/front.png", {209, 137}, 46, 26);
  } else if (dungeonDepth == 10) {
   station("basement_note", source_text("Read the note about the stairs"), "from_hall", 23, 12);
  }
 }
 SDL_FRect campaignWing(bool hoshi) const {
  if (map.name == courtyardRoom)
   return hoshi ? SDL_FRect{464, 1104, 240, 176} : SDL_FRect{1184, 1000, 300, 184};
  if (map.name == courtyardUpstairs && !hoshi)
   return {1150, 855, 324, 196};
  return {0, 0, 0, 0};
 }
 bool inHoshiRoom(SDL_FPoint point) const {
  return std::any_of(map.hoshiRoom.begin(), map.hoshiRoom.end(), [&](const SDL_FRect& part) {
   return SDL_PointInRectFloat(&point, &part);
  });
 }
 bool campaignWingDark(SDL_FPoint point) const {
  if (plot(hoshiFarewellComplete) && inHoshiRoom(point)) return true;
  for (const bool hoshi : {true, false}) {
   const auto wing = campaignWing(hoshi);
   if (plot(hoshi ? "offered_hoshi" : "offered_mari") && SDL_PointInRectFloat(&point, &wing)) return true;
  }
  return false;
 }
 void addCampaignHaunts() {
  auto& actors = layer("entities")->objects;
  for (const bool hoshi : {true, false}) {
   const std::string id = hoshi ? "haunt_hoshi" : "haunt_mari";
   const auto area = campaignWing(hoshi);
   if (!plot(hoshi ? "offered_hoshi" : "offered_mari") || area.w == 0.f ||
       map.encounters.contains(id)) continue;
   const auto living = std::find_if(actors.begin(), actors.end(), [hoshi](const Object& actor) {
    if (hoshi) return actor.name == "npc_redhead" || actor.name == "hoshi_upstairs";
    return actor.name == "npc_mari" || actor.name == "mari_bartender";
   });
   if (living == actors.end()) continue;
   const auto middle = center(area);
   std::vector<SDL_FPoint> points;
   for (float py = area.y + 12; py < area.y + area.h; py += map.tile * 2)
    for (float px = area.x + 12; px < area.x + area.w; px += map.tile * 2)
     if (campaignWalkable({px, py})) points.push_back({px, py});
   std::sort(points.begin(), points.end(), [&](SDL_FPoint a, SDL_FPoint b) {
    return std::hypot(a.x - middle.x, a.y - middle.y) < std::hypot(b.x - middle.x, b.y - middle.y);
   });
   if (points.empty()) continue;
   map.encounters.emplace(id, area);
   Object shade;
   shade.name = id;
   shade.type = "character";
   shade.w = living->w;
   shade.h = living->h;
   shade.x = points.front().x - shade.w / 2.f;
   const float footOffset = property(*living, "foot_offset", 0.f);
   shade.y = points.front().y - shade.h - footOffset;
   shade.encounter = area;
   shade.haunt = CampaignHaunt{hoshi};
   shade.props = {{"frame_width", property(*living, "frame_width", 64)},
                  {"frame_height", property(*living, "frame_height", 64)},
                  {"frames", property(*living, "frames", 1)}, {"fps", 2},
                  {"solid", false}, {"foot_offset", footOffset},
                  {"mana_long_hair", property(*living, "mana_long_hair", false)}};
   shade.art = living->art;
   shade.manaLayers = living->manaLayers;
   actors.push_back(std::move(shade));
   for (std::size_t i = 1; i < std::min<std::size_t>(points.size(), 5); ++i) {
    const auto kind = i % 2 ? EnemyKind::Blob : EnemyKind::Crawler;
    const auto& enemy = enemy_profile(kind);
    Object ghost;
    ghost.name = id + "_" + std::to_string(i);
    ghost.type = "character";
    ghost.visible = false;
    ghost.x = points[i].x - 16;
    ghost.y = points[i].y - 32;
    ghost.w = ghost.h = 32;
    ghost.encounter = area;
    ghost.encounterHome = points[i];
    ghost.props = {{"frame_width", 64}, {"frame_height", 64}, {"frames", 8}, {"fps", 5}, {"solid", false}};
    ghost.combat = MonsterCombat{enemy.health, enemy.health, kind};
    ghost.art = loadCharacterArt(enemy.sprite, "", 64 * (8 + ReactionCount), 64);
    actors.push_back(std::move(ghost));
   }
  }
  addHoshiRoomShadows();
 }
 void addHoshiRoomShadows() {
  if (!plot(hoshiFarewellComplete) || map.hoshiRoom.empty() || map.encounters.contains("hoshi_room_0")) return;
  const auto* stairs = layer("triggers");
  std::vector<SDL_FPoint> positions;
  for (const auto& part : map.hoshiRoom) {
   for (float py = part.y + map.tile * 1.75f; py < part.y + part.h - map.tile; py += map.tile * 2)
    for (float px = part.x + map.tile * 1.5f; px < part.x + part.w - map.tile; px += map.tile * 2) {
     const SDL_FPoint point{px, py};
     const bool onStairs = std::any_of(stairs->objects.begin(), stairs->objects.end(), [&](const Object& stair) {
      const SDL_FRect bounds{stair.x - 12, stair.y - 12, stair.w + 24, stair.h + 24};
      return stair.type == "stairs" && SDL_PointInRectFloat(&point, &bounds);
     });
     if (!onStairs && campaignWalkable(point)) positions.push_back(point);
    }
  }
  std::vector<SDL_FPoint> selected;
  constexpr std::array kinds{EnemyKind::Blob, EnemyKind::Crawler, EnemyKind::Wisp,
                             EnemyKind::Blob, EnemyKind::Crawler, EnemyKind::Wisp};
  const auto spacing = [&](SDL_FPoint point) {
   float distance = std::numeric_limits<float>::max();
   for (const auto other : selected)
    distance = std::min(distance, std::hypot(point.x - other.x, point.y - other.y));
   return distance;
  };
  for (std::size_t i = 0; i < kinds.size() && !positions.empty(); ++i) {
   const auto position = std::max_element(positions.begin(), positions.end(), [&](SDL_FPoint a, SDL_FPoint b) {
    return spacing(a) < spacing(b);
   });
   selected.push_back(*position);
   positions.erase(position);
   const auto feet = selected.back();
   const auto kind = kinds[i];
   const auto& enemy = enemy_profile(kind);
   Object ghost;
   ghost.name = "hoshi_room_shadow_" + std::to_string(i + 1);
   ghost.type = "character";
   ghost.x = feet.x - 16.f;
   ghost.y = feet.y - 32.f;
   ghost.w = ghost.h = 32.f;
   ghost.encounter = map.hoshiRoom.front();
   ghost.encounterHome = feet;
   ghost.props = {{"frame_width", 64}, {"frame_height", 64}, {"frames", 8}, {"fps", 5},
                  {"solid", false}, {"hoshi_room_shadow", true}, {"active_before_hoshi", true}};
   ghost.combat = MonsterCombat{enemy.health, enemy.health, kind};
   ghost.art = loadCharacterArt(enemy.sprite, "", 64 * (8 + ReactionCount), 64);
   layer("entities")->objects.push_back(std::move(ghost));
  }
  for (std::size_t i = 0; i < map.hoshiRoom.size(); ++i)
   map.encounters.emplace("hoshi_room_" + std::to_string(i), map.hoshiRoom[i]);
 }
 void updateCampaignShadows(float dt) {
  const SDL_FPoint player{x, y};
  if (!campaignMode() || stairTransition || dt <= 0.f || !campaignWingDark(player)) return;
  auto& actors = layer("entities")->objects;
  for (auto& actor : actors) {
   if (!actor.haunt || !arenaContains(player, &actor)) continue;
   auto& haunt = *actor.haunt;
   const auto feet = characterFeet(actor);
   const float distance = std::hypot(x - feet.x, y - feet.y);
   if (haunt.warningTime < 0.f) {
    if (distance > 128.f) continue;
    haunt.warningTime = haunt.hoshi ? .55f : 2.45f;
    campaignNotice(haunt.hoshi ? source_text("Hoshi, from the darkness: “Max! Come here.”") : source_text("From the darkness, you hear Mari finish her song."));
    audio.play_sound(haunt.hoshi ? "Flash_Light" : "mari_shadow_song");
    continue;
   }
   if (!haunt.pursuing) {
    haunt.warningTime = std::max(0.f, haunt.warningTime - dt);
    if (haunt.warningTime > 0.f || distance > (haunt.hoshi ? 72.f : 56.f) ||
        !clearCombatPath(feet, player, true)) continue;
    haunt.pursuing = true;
    const auto prefix = actor.name + "_";
    for (auto& ghost : actors) if (ghost.name.starts_with(prefix)) ghost.visible = true;
   }
   if (distance > 110.f) continue;
   if (distance <= 12.f && clearCombatPath(feet, player, true)) damageInCombat(1, &actor);
   else steerToward(actor, feet, player, (haunt.hoshi ? 43.f : 34.f) * dt);
   if (stairTransition) break;
  }
 }
 void loadRadioScripts() {
   radioScripts.clear();
   libraryRadioAt.reset();
   for (const auto& object : layer("entities")->objects) {
     if (property(object, "courtyard_action", std::string()) != "take_radio") continue;
     libraryRadioAt = SDL_FPoint{object.x + object.w / 2, object.y + object.h / 2};
     break;
   }
   for (const auto& trigger : layer("triggers")->objects) {
     if (trigger.type != "story_radio") continue;
     try {
       const auto lines = json::parse(property(trigger, "dialogue", std::string()));
       const auto& line = lines.at(0);
       const bool kitchen = trigger.name == "kitchen_radio";
       auto [entry, inserted] = radioScripts.emplace(trigger.name, RadioScript{property(trigger, "display_name", std::string(source_text("Hoshi · Radio"))),
           line.at("text").get<std::string>(), dialogueAssetPath(line.value("portrait", std::string())),
           property(trigger, "radio_sound", std::string(kitchen ? "hoshi_kitchen_radio" : "radio_chirp")),
           property(trigger, "radio_seconds", kitchen ? 7.6f : 7.f), property(trigger, "radio_once", false)});
       if (inserted) for (std::size_t i = 1; i < lines.size(); ++i)
        entry->second.followup.push_back(lines.at(i).at("text").get<std::string>());
     } catch (const std::exception& e) {
       SDL_Log("Invalid radio script %s: %s", trigger.name.c_str(), e.what());
     }
   }
   if (campaignMode()) for (const auto& [id, call] : campaignScript.at("calls").items()) {
    auto lines = call.at("lines").get<std::vector<std::string>>();
    if (lines.empty()) continue;
    RadioScript script{call.at("speaker").get<std::string>(), lines.front(),
                       "Visual-Novel/characters/alpina/portraits/c01-warning.png", "radio_chirp", 5.8f, true};
    script.followup.assign(lines.begin() + 1, lines.end());
    radioScripts.emplace(id, std::move(script));
   }
 }
 float libraryRadioGain() const {
   if (map.name != courtyardRoom || !libraryRadioAt || courtyard().tookLibraryRadio || stairTransition ||
       languageMenu || !dialogue.empty() || shop || artwork) return 0.f;
   const float distance = std::hypot(x - libraryRadioAt->x, y - libraryRadioAt->y);
   const float proximity = std::clamp(1.f - distance / (30.f * map.tile), 0.f, 1.f);
   return proximity * proximity;
 }
 void updateLibraryRadio() {
   audio.set_looping_sound("library_radio_ring", libraryRadioGain());
 }
 bool radioCurrent(std::string_view id) const {
   const auto script = radioScripts.find(id);
   if (script == radioScripts.end()) return false;
   if (spriteRoomMode()) return true;
   const auto& progress = courtyard();
   if (!progress.has_radio()) return false;
   if (script->second.once && (progress.completedScenes.contains(id) || deliveredRadioCalls.contains(id))) return false;
   if (id == "alpina_contact") return !campaignMode() && progress.tookLibraryRadio;
   if (id == "after_hoshi") return plot("offered_hoshi") && !plot("offered_mari");
   if (id == "after_mari") return plot("offered_mari") && !plot("offered_hoshi");
   if (id == "third_call") return plot("offered_hoshi") && plot("offered_mari") && campaignEnding().empty();
   if (id == "deep_call") return campaignMode() && dungeonDepth >= 10 && dungeonDepth < finalDepth;
   if (id == "alpina_power") return progress.power == MansionPower::Off;
   if (id == "alpina_second_panel") return progress.power == MansionPower::FirstPanel;
   if (id == "kitchen_radio")
     return progress.cabinetMoved && !progress.heardRadio && !kitchenCallFinished &&
            !roomRestored("kitchen", courtyardRoom);
   if (id == "kitchen_ready")
     return storyCondition("hoshi_kitchen") && !progress.completedScenes.contains("hoshi_kitchen");
   if (id == "hoshi_moved")
     return hoshiUpstairs() && !progress.completedScenes.contains("hoshi_room");
   return true;
 }
 void queueRadio(std::string_view id) {
   if (radioCurrent(id) && (!radio || radio->id != id) &&
       std::find(pendingRadio.begin(), pendingRadio.end(), id) == pendingRadio.end()) pendingRadio.emplace_back(id);
 }
 void queuePowerAdvice() {
   queueRadio("alpina_contact");
   queueRadio(courtyard().power == MansionPower::Off ? "alpina_power" : "alpina_second_panel");
 }
 bool radioCanPlay() const {
   return (courtyardMode() || spriteRoomMode()) && !stairTransition && !darknessChase &&
          dialogue.empty() && !shop && !repairs.active();
 }
 void updateSpriteRoomRadioZone() {
   const SDL_FPoint feet{x, y};
   std::string_view entered;
   for (const auto& trigger : layer("triggers")->objects) {
     if (trigger.type != "story_radio" || !trigger.visible) continue;
     const SDL_FRect bounds{trigger.x, trigger.y, trigger.w, trigger.h};
     if (SDL_PointInRectFloat(&feet, &bounds)) {
       entered = trigger.name;
       break;
     }
   }
   if (entered == spriteRoomRadioZone) return;
   spriteRoomRadioZone = entered;
   if (entered.empty()) return;
   // Entering another pad previews that call immediately, even during playback.
   radio.reset();
   pendingRadio.clear();
   queueRadio(entered);
 }
 void updateRadio(float dt) {
   if (!radioCanPlay()) return;
   if (spriteRoomMode()) updateSpriteRoomRadioZone();
   if (radio && !radioCurrent(radio->id)) radio.reset();
   if (radio) {
     radio->remaining -= dt;
     if (radio->remaining > 0.f) return;
     const auto& playing = radioScripts.at(radio->id);
     if (radio->line < playing.followup.size()) {
       ++radio->line;
       radio->remaining = playing.seconds;
       return;
     }
     if (courtyardMode() && radio->id == "kitchen_radio") {
       kitchenCallFinished = true;
       auto next = courtyard();
       next.heardRadio = true;
       commitCourtyard(std::move(next));
     } else if (courtyardMode() && radioScripts.at(radio->id).once) {
       deliveredRadioCalls.insert(radio->id);
       auto next = courtyard();
       next.completedScenes.insert(radio->id);
       commitCourtyard(std::move(next));
     }
     radio.reset();
   }
   if (map.name == courtyardRoom) {
     queueRadio("alpina_contact");
     if (cabinetSlide <= 0.f) queueRadio("kitchen_radio");
   }
   if (campaignMode()) for (const auto* id : {"after_hoshi", "after_mari", "third_call", "deep_call"}) queueRadio(id);
   std::erase_if(pendingRadio, [&](const std::string& id) { return !radioCurrent(id); });
   if (pendingRadio.empty()) return;
   const auto& script = radioScripts.at(pendingRadio.front());
   radio = RadioPlayback{std::move(pendingRadio.front()), script.seconds};
   pendingRadio.pop_front();
   audio.play_sound(script.sound);
 }
 void drawRadio(SDL_Renderer* renderer) {
   if (!radio || !radioCanPlay() || !radioCurrent(radio->id)) return;
   const auto script = radioScripts.find(radio->id);
   if (script == radioScripts.end()) return;
   const auto& card = script->second;
   constexpr float width = 218.f, lineHeight = 13.f;
   auto* font = text.small();
   const auto& line = radio->line ? card.followup.at(radio->line - 1) : card.text;
   const auto layout = text.layout(font, localized(line), width - 52.f);
   const bool provisionHud = courtyardMode() &&
       (courtyard().count(Provision::Meal) || courtyard().count(Provision::SpeedDrink) || speedBoost > 0);
   const Rect box{float(canvasW) - width - 8.f, provisionHud ? 82.f : 64.f, width,
                  std::max(45.f, 22.f + lineHeight * layout.lines.size())};
   pixel_ui::panel(renderer, box, {22, 23, 33}, {96, 95, 107});
   const SDL_FRect avatar{box.x + 7, box.y + 7, 32, 32};
   ui::fill(renderer, {avatar.x, avatar.y, avatar.w, avatar.h}, {38, 34, 43});
   if (auto* portrait = dialogueTexture(card.portrait)) {
     float w = 0, h = 0;
     if (SDL_GetTextureSize(portrait, &w, &h)) {
       SDL_SetTextureScaleMode(portrait, SDL_SCALEMODE_NEAREST);
       if (w == 64 && h == 64) {
         SDL_RenderTexture(renderer, portrait, nullptr, &avatar);
       } else {
         const float side = std::min(w, h) * .78f;
         const SDL_FRect face{(w - side) / 2, 0, side, side};
         SDL_RenderTexture(renderer, portrait, &face, &avatar);
       }
     }
   }
   text.draw_line(renderer, text.body(), localized(card.speaker), box.x + 44, box.y + 5, pixel_ui::amber);
   text.draw(renderer, font, layout, box.x + 44, box.y + 18, lineHeight, pixel_ui::paper);
 }
 SDL_FRect dialoguePortraitRect(SDL_Texture* portrait) const {
   if (!dialogueBottomPortrait) return {float(canvasW - 149), 0, 144, 144};

   float width = 0, height = 0;
   if (!SDL_GetTextureSize(portrait, &width, &height) || width <= 0 || height <= 0) return {};
   const float fit = std::min({1.0f, canvasW / width, canvasH / height});
   width = std::round(width * fit);
   height = std::round(height * fit);
   const float portraitX = std::round((canvasW - width) / 2 + canvasW * .15f);
   return {portraitX, canvasH - height, width, height};
 }

 void drawPixelDialogue(SDL_Renderer* renderer, const DialogueLine& line) {
   auto* font = text.body();
   auto* nameFont = text.body();
   constexpr float lineHeight = 15;
   const float width = dialogueBottomPortrait ? std::floor(canvasW * .50f) : float(canvasW - 16);
   const auto lines = text.layout(font, localized(line.text), width - 18);
   const float height = 28 + lineHeight * lines.lines.size();
   const Rect box{8, canvasH - height - 8, width, height};
   const auto speaker = localized(line.speaker.empty() ? dialogueSpeaker : line.speaker);
   const Rect tab{box.x + 7, box.y - 9, std::max(43.f, text.measure(nameFont, speaker) + 22), 16};
   pixel_ui::panel(renderer, box);
   pixel_ui::panel(renderer, tab, {49, 35, 29});
   ui::fill(renderer, {tab.x + 5, tab.y + 7, 2, 2}, pixel_ui::brass);
   text.draw_line(renderer, nameFont, speaker, tab.x + 11, tab.y + 1, pixel_ui::amber);
   text.draw(renderer, font, lines, box.x + 9, box.y + 10, lineHeight, pixel_ui::paper);

   const float right = box.x + box.w, bottom = box.y + box.h;
   pixel_ui::keycap(renderer, text, {right - 54, bottom - 18, 38, 14}, "Enter");
   pixel_ui::chevron(renderer, right - 11, bottom - 12);
 }

 void drawFullDialogue(SDL_Renderer* renderer, const DialogueLine& line, SDL_Texture* portrait,
                       std::string_view posePath) {
   float w = 0, h = 0;
   const bool hasSize = SDL_GetTextureSize(portrait, &w, &h) && w > 0 && h > 0;
   const bool characterPose = posePath.starts_with("Visual-Novel/characters/") && posePath.find("/poses/") != std::string_view::npos;
   const bool nativePose = hasSize && (characterPose || h == 250.f);
   const float textWidth = std::floor(canvasW * (nativePose ? .50f : .64f));
   const float stageWidth = canvasW - textWidth - 16.f;
   if (hasSize) {
     const float fit = std::min(stageWidth / w, (canvasH - 20.f) / h);
     const float scale = nativePose ? std::min(1.f, fit) : fit;
     const float width = w * scale, height = h * scale;
     const float x = textWidth + 8.f + (stageWidth - width) / 2;
     const SDL_FRect sprite{nativePose ? std::round(x) : x, canvasH - 9.f - height, width, height};
     SDL_SetTextureScaleMode(portrait, nativePose ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
     SDL_RenderTexture(renderer, portrait, nullptr, &sprite);
   }

   auto* font = text.body();
   const auto layout = text.layout(font, localized(line.text), textWidth - 24.f);
   constexpr float lineHeight = 16.f;
   const float height = std::max(70.f, 49.f + lineHeight * layout.lines.size());
   const Rect panel{8.f, canvasH - height - 8.f, textWidth, height};
   const auto speaker = localized(line.speaker.empty() ? dialogueSpeaker : line.speaker);
   pixel_ui::panel(renderer, panel, {19, 22, 31}, {103, 91, 83});
   text.draw_line(renderer, text.body(), speaker, panel.x + 12, panel.y + 7, pixel_ui::amber);
   text.draw(renderer, font, layout, panel.x + 12, panel.y + 26, lineHeight, pixel_ui::paper);
   const float bottom = panel.y + panel.h - 18;
   pixel_ui::keycap(renderer, text, {panel.x + 11, bottom, 25, 14}, "Esc");
   pixel_ui::keycap(renderer, text, {panel.x + panel.w - 49, bottom, 38, 14}, "Enter");
 }

 void drawDialogue(SDL_Renderer* renderer) {
   if (dialogue.empty()) return;

   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   SDL_SetRenderDrawColor(renderer, 5, 9, 20, 170);
   const SDL_FRect shade{0, 0, float(canvasW), float(canvasH)};
   SDL_RenderFillRect(renderer, &shade);
   if (campaignDialogue && campaignDialogue->choosing) {
    drawCampaignChoices(renderer);
    return;
   }
   const auto& line = dialogue[dialogueIndex];
   auto* pose = dialoguePoseTexture(line.pose);
   const auto& posePath = pose ? line.pose : dialogueFullPortrait;
   if (!pose) pose = dialoguePoseTexture(posePath);
   if (pose) {
     drawFullDialogue(renderer, line, pose, posePath);
     return;
   }
   if (auto* portrait = line.portrait.empty() ? nullptr : assets.texture(line.portrait)) {
     SDL_SetTextureScaleMode(portrait, SDL_SCALEMODE_NEAREST);
     const SDL_FRect destination = dialoguePortraitRect(portrait);
     SDL_RenderTexture(renderer, portrait, nullptr, &destination);
   }
   drawPixelDialogue(renderer, line);
 }
 void drawCampaignChoices(SDL_Renderer* renderer) {
  const auto& session = *campaignDialogue;
  const float width = std::min(float(canvasW) - 30.f, 410.f);
  std::vector<TextLayout> layouts;
  float height = 43;
  for (const auto& option : session.options) {
   layouts.push_back(text.layout(text.body(), localized(option.first), width - 46));
   height += 9.f + 15.f * layouts.back().lines.size();
  }
  const Rect box{(canvasW - width) / 2.f, hoshiFarewell ? canvasH - height - 8.f : (canvasH - height) / 2.f,
                 width, height};
  pixel_ui::panel(renderer, box);
  text.draw_line(renderer, text.body(), localized(session.radio ? source_text("Reply over the radio") : source_text("Choose an action")),
                 box.x + 12, box.y + 8, pixel_ui::amber);
  float row = box.y + 27;
  for (std::size_t i = 0; i < layouts.size(); ++i) {
   const auto h = 9.f + 15.f * layouts[i].lines.size();
   if (i == session.selected) ui::fill(renderer, {box.x + 8, row, box.w - 16, h}, {69, 49, 41});
   text.draw(renderer, text.body(), layouts[i], box.x + 17, row + 4, 15, pixel_ui::paper);
   row += h;
  }
  text.draw_line(renderer, text.small(), hoshiFarewell ? "↑ ↓    Enter" : "↑ ↓    Enter    Esc",
                 box.x + 12, row + 2, pixel_ui::amber);
 }
 std::string campaignObjective() const {
  if (!courtyard().has_radio()) return source_text("Act I. Find the radio in the library.");
  if (courtyard().power != MansionPower::BothPanels) return source_text("Act I. Go around the house through the courtyard and turn on both panels.");
  if (!plot("altar_open")) return source_text("Act I. Find Alpina in the cottage beyond the east fence.");
  if (!roomRestored("kitchen", courtyardRoom)) return source_text("Act II. Help Hoshi clear the kitchen and open the medical wing.");
  if (!hoshiUpstairs()) return source_text("Act II. Light up the west stairs and the upper landing.");
  if (plot("offered_hoshi") && !plot(hoshiFarewellComplete))
   return source_text("Act III. Return to Hoshi’s room upstairs.");
  if (plot("has_alpina")) return source_text("Act IV. Return to the altar. You need all three artifacts to wake up.");
  if (plot("offered_hoshi") && plot("offered_mari"))
   return source_text("Acts III–IV. Answer Alpina at the altar or explore the route to level 100.");
  if (plot("has_hoshi") || plot("has_mari")) return source_text("Act III. Inspect the courtyard altar or return the item you took.");
  if (plot("read_basement_note")) return source_text("Act IV. The note on level 10 points the way to Alpina’s room.");
  return source_text("Act II. Learn about Hoshi’s Polaroid and Mari’s voice recorder upstairs.");
 }
 std::vector<std::string> campaignNotes() const {
  std::vector<std::string> notes;
  for (const auto& [id, note] : campaignScript.at("notes").items()) {
   const auto held = note.value("held", std::string());
   if (plot("read_" + id) || (!held.empty() && plot(held))) notes.push_back(id);
  }
  return notes;
 }
 void drawCampaignJournal(SDL_Renderer* renderer) {
  const Rect box{18, 19, float(canvasW) - 36, float(canvasH) - 38};
  ui::fill(renderer, {0, 0, float(canvasW), float(canvasH)}, {8, 8, 18, 185});
  pixel_ui::panel(renderer, box);
  const auto notes = campaignNotes();
  const auto page = std::min(campaignJournalPage, notes.size());
  text.draw_line(renderer, text.body(), localized(page ? source_text("Notes and items") : source_text("Max’s journal")),
                 box.x + 12, box.y + 8, pixel_ui::amber);
  float y = box.y + 32;
  const auto paragraph = [&](std::string_view value) {
   const auto layout = text.layout(text.body(), localized(value), box.w - 28);
   text.draw(renderer, text.body(), layout, box.x + 14, y, 15, pixel_ui::paper);
   y += 14.f + layout.lines.size() * 15.f;
  };
  if (page) {
   const auto& note = campaignScript.at("notes").at(notes[page - 1]);
   paragraph(note.at("title").get<std::string>());
   paragraph(note.at("text").get<std::string>());
  } else {
   paragraph(campaignObjective());
   if (plot("plan_hoshi") && !plot("offered_hoshi"))
    paragraph(plot("date_hoshi") ? source_text("Hoshi. You can perform the ritual together at the altar.") :
              source_text("Hoshi. Build the photo studio and meet her in the hall."));
   if (plot("plan_mari") && !plot("offered_mari"))
    paragraph(plot("date_mari") ? source_text("Mari. You can perform the ritual together at the altar.") :
              source_text("Mari. Build the stage and bar in the hall. Stay for the show."));
   paragraph(localizedFormat(source_text("Notes and items: {0}"), {std::to_string(notes.size())}));
  }
  text.draw_line(renderer, text.small(), "← →     J / Esc", box.x + 13, box.y + box.h - 18, pixel_ui::amber);
 }
 void drawCampaignEnding(SDL_Renderer* renderer, std::string_view ending) {
  const bool wake = ending == "ending_wake";
  const bool death = ending == "ending_death";
  const auto shadeAlpha = Uint8(std::clamp(endingElapsed / 1.15f, 0.f, 1.f) * 255);
  ui::fill(renderer, {0, 0, float(canvasW), float(canvasH)}, wake ? Color{47, 53, 65, shadeAlpha} : Color{5, 6, 13, shadeAlpha});
  if (endingElapsed < .85f) return;
  const auto title = death ? source_text("The third artifact") : wake ? source_text("Awakening") :
                     ending == "ending_hoshi" ? source_text("Stay with Hoshi") : source_text("Stay with Mari");
  const auto body = death ? source_text("The courtyard vanishes. In the hospital room, Max never opens his eyes.") :
                     wake ? source_text("Max opens his eyes in a hospital room. The girls are gone.") :
                     ending == "ending_hoshi" ? source_text("They return to the studio. They have a few more evenings before the darkness swallows the mansion.") :
                     source_text("Mari gives one more concert. Max stays as the hall empties. Then the darkness swallows the mansion.");
  const Rect bounds{45, 80, float(canvasW) - 90, 112};
  pixel_ui::panel(renderer, bounds);
  text.draw_line(renderer, text.body(), localized(title), bounds.x + 16, bounds.y + 12, pixel_ui::amber);
  const auto layout = text.layout(text.body(), localized(body), bounds.w - 32);
  text.draw(renderer, text.body(), layout, bounds.x + 16, bounds.y + 35, 16, pixel_ui::paper);
  text.draw_line(renderer, text.small(), localized(source_text("Enter  ·  Main menu")), bounds.x + 16, bounds.y + 88, pixel_ui::amber);
 }
 bool updateCampaignInput(float dt, const bool* k) {
  if (!campaignDialogue && !campaignMode()) return false;
  const auto key = app.frame().key;
  const bool cancel = edge(k, SDL_SCANCODE_ESCAPE) || key == App::Key::Escape;
  const bool enter = edge(k, SDL_SCANCODE_RETURN) || edge(k, SDL_SCANCODE_KP_ENTER) || key == App::Key::Enter;
  if (!campaignEnding().empty()) {
   endingElapsed += dt;
   if (endingElapsed >= .85f && (enter || cancel)) campaignExit = true;
   return true;
  }
  if (campaignDialogue) {
   const bool up = edge(k, SDL_SCANCODE_UP) || edge(k, SDL_SCANCODE_W) || key == App::Key::Up;
   const bool down = edge(k, SDL_SCANCODE_DOWN) || edge(k, SDL_SCANCODE_S) || key == App::Key::Down;
   advanceCampaignDialogue(int(down) - int(up), enter, cancel);
   return true;
  }
  const bool journal = edge(k, SDL_SCANCODE_J);
  if (campaignJournal) {
   if (journal || cancel) campaignJournal = false;
   else {
    const auto count = int(campaignNotes().size() + 1);
    const bool left = edge(k, SDL_SCANCODE_LEFT) || key == App::Key::Left;
    const bool right = edge(k, SDL_SCANCODE_RIGHT) || key == App::Key::Right;
    campaignJournalPage = (int(campaignJournalPage) + count + int(right) - int(left)) % count;
   }
   return true;
  }
  if (!dialogue.empty() || shop || stairTransition || darknessChase || repairs.active() || inventoryPanel) return false;
  if (journal) {
   campaignJournal = true;
   campaignJournalPage = 0;
   return true;
  }
  if (edge(k, SDL_SCANCODE_C) && courtyard().has_radio() && !plot("radio_intro"))
   return beginCampaignScene("radio_contact");
  return false;
 }
 void openShop(ShopVendor vendor) {
   shop = ShopVisit{vendor, 0, {}};
   moving = false;
   strikeTime = -1.f;
   message.clear();
   messageTime = 0.f;
 }
 void buyShopItem() {
   auto& visit = *shop;
   const auto& item = shopItems(visit.vendor)[visit.selected];
   if (item.upgrade && playerUpgrade(item.upgrade)) {
     visit.note = source_text("You already own this upgrade.");
     return;
   }
   if (item.provision && courtyard().count(*item.provision) >= provisionLimit) {
     visit.note = source_text("You can’t carry any more of this item.");
     return;
   }
   if (repairs.memory_orbs() < item.price) {
     visit.note = source_text("Not enough memory.");
     return;
   }
   const int oldMax = maxDungeonHealth();
   bool saved;
   if (item.upgrade) {
     saved = repairs.buy_courtyard_unlock(item.upgrade, item.price, 0);
   } else {
     auto next = courtyard();
     ++next.provisions[static_cast<std::size_t>(*item.provision)];
     saved = commitCourtyard(std::move(next), item.price);
   }
   if (!saved) {
     visit.note = source_text("Couldn’t save the purchase.");
     return;
   }
   dungeonHealth += maxDungeonHealth() - oldMax;
   visit.note = localizedFormat(source_text("Purchased · {0}"), {localized(item.name)});
   audio.play_sound("Flash_Light");
 }
 void updateShop(const bool* k) {
   if (edge(k, SDL_SCANCODE_ESCAPE) || app.frame().key == App::Key::Escape) {
     shop.reset();
     return;
   }
   auto& visit = *shop;
   const auto size = shopItems(visit.vendor).size();
   if (edge(k, SDL_SCANCODE_UP) || edge(k, SDL_SCANCODE_W))
     visit.selected = (visit.selected + size - 1) % size;
   if (edge(k, SDL_SCANCODE_DOWN) || edge(k, SDL_SCANCODE_S))
     visit.selected = (visit.selected + 1) % size;
   if (edge(k, SDL_SCANCODE_RETURN) || edge(k, SDL_SCANCODE_KP_ENTER) || edge(k, SDL_SCANCODE_E)) buyShopItem();
 }
 void drawShop(SDL_Renderer* renderer) {
   if (!shop) return;
   const auto& visit = *shop;
   const auto items = shopItems(visit.vendor);
   const float width = std::min(354.f, canvasW - 24.f);
   const float height = 68.f + float(items.size()) * 36.f;
   const Rect box{std::floor((canvasW - width) / 2), std::floor((canvasH - height) / 2), width, height};
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   ui::fill(renderer, {0, 0, float(canvasW), float(canvasH)}, {5, 9, 20, 178});
   pixel_ui::panel(renderer, box);

   auto* heading = text.body();
   auto* body = text.body();
   auto* caption = text.small();
   const auto title = localized(visit.vendor == ShopVendor::Mari ? source_text("Mari’s upgrades") : source_text("Hoshi’s canteen"));
   const auto balance = localizedFormat(source_text("Memory {0}"), {std::to_string(repairs.memory_orbs())});
   text.draw_line(renderer, heading, title, box.x + 12, box.y + 9, pixel_ui::amber);
   text.draw_line(renderer, body, balance, box.x + box.w - 13 - text.measure(body, balance),
                  box.y + 10, pixel_ui::paper);

   for (std::size_t i = 0; i < items.size(); ++i) {
     const auto& item = items[i];
     const float y = box.y + 31.f + float(i) * 36.f;
     const bool owned = item.upgrade && playerUpgrade(item.upgrade);
     const bool full = item.provision && courtyard().count(*item.provision) >= provisionLimit;
     const bool available = !owned && !full && repairs.memory_orbs() >= item.price;
     if (i == visit.selected) {
       ui::fill(renderer, {box.x + 8, y - 3, box.w - 16, 33}, {52, 48, 47, 255});
       ui::fill(renderer, {box.x + 8, y - 3, 2, 33}, pixel_ui::brass);
     }
     text.draw_line(renderer, body, localized(item.name), box.x + 15, y, pixel_ui::paper);
     text.draw_line(renderer, caption, localized(item.effect), box.x + 15, y + 14, {172, 183, 199, 255});
     const std::string price = owned || full ? std::string(localized(owned ? source_text("Purchased") : source_text("Stock full")))
                                            : localizedFormat(source_text("{0} memory"), {std::to_string(item.price)});
     text.draw_line(renderer, body, price, box.x + box.w - 14 - text.measure(body, price), y,
                    available ? pixel_ui::amber : Color{163, 172, 189, 255});
     if (item.provision) {
       const auto stock = std::to_string(courtyard().count(*item.provision)) + " / " + std::to_string(provisionLimit);
       text.draw_line(renderer, caption, stock, box.x + box.w - 14 - text.measure(caption, stock), y + 13,
                      {172, 183, 199, 255});
     }
   }
   const float footer = box.y + box.h - 16;
   if (!visit.note.empty())
     text.draw_line(renderer, caption, localized(visit.note), box.x + 13, footer - 14, pixel_ui::amber);
   text.draw_line(renderer, caption, localized(source_text("W / S  Select     Enter  Buy     Esc  Close")),
                  box.x + 13, footer, pixel_ui::paper);
 }
 bool mansionInspection() const { return !floorName.empty() || map.name == groundRoom; }

 void saveProgress(std::string notice, float seconds) {
   if (!repairs.save()) {
     notice = localizedFormat(source_text("{0} Progress is saved for this session only."), {localized(notice)});
     log_warn("Could not save mansion progress");
   }
   message = std::move(notice);
   messageTime = seconds;
 }

 bool clearInspectionPath(float targetX, float targetY) {
   const auto* floor = layer("floor");
   if (!floor) return false;
   const int steps = std::max(1, int(std::ceil(std::hypot(targetX - x, targetY - y) / 2)));
   for (int step = 1; step <= steps; ++step) {
     const float t = float(step) / steps;
     const int tx = int(std::floor((x + (targetX - x) * t) / map.tile));
     const int ty = int(std::floor((y + (targetY - y) * t) / map.tile));
     if (tx < 0 || tx >= map.w || ty < 0 || ty >= map.h || !floor->data[ty * map.w + tx])
       return false;
     if (courtyardMode()) {
       const float px = x + (targetX - x) * t;
       const float py = y + (targetY - y) * t;
       if (const auto* walls = layer("collision")) {
         for (const auto& wall : walls->objects)
           if (wall.type == "wall" && overlap(px, py, .01f, .01f, wall)) return false;
       }
     }
   }
   return true;
 }

 Object* inspectionTarget() {
   const bool local = mansionInspection();
   Object* best = nullptr;
   float nearest = INFINITY;
   bool npcPriority = false;
   for (const char* name : {"entities", "triggers"}) {
     auto* candidates = layer(name);
     if (!candidates) continue;
     for (auto& object : candidates->objects) {
       if (!objectActive(object) || object.type == "stairs" || object.type == "story_radio" ||
           object.type == "darkness_corridor" ||
           picked.count(key(object)) || object.props.count("patrol_min_x")) continue;
       if (object.type == "courtyard_action" && property(object, "courtyard_action", std::string()) == "restore" &&
           courtyard().litSections.contains(object.name)) continue;
       if (object.type == "door" && doorOpen(object) &&
           (object.props.count("story_condition") || object.props.count("courtyard_gate") ||
            (object.props.count("starts_open") && playerInDoorway(object)))) continue;
       if (object.type == "repair" && !repairs.next(object.repair)) continue;
       float targetX = std::clamp(x, object.x, object.x + object.w);
       float targetY = std::clamp(y, object.y, object.y + object.h);
       if (local && object.type == "character") {
         const bool hoshiShadow = object.haunt && object.haunt->hoshi;
         if (!hoshiShadow && (object.props.count("dialogue") || !object.props.count("message"))) continue;
         const auto feet = characterFeet(object);
         targetX = feet.x;
         targetY = feet.y;
       }
       const float distance = std::hypot(x - targetX, y - targetY);
       const bool closeNpc = local && object.type == "character" && distance <= 18.f;
       if (distance > property(object, "interaction_distance", 48.f) ||
           (npcPriority && !closeNpc) || (npcPriority == closeNpc && distance >= nearest)) continue;
       if (local && !clearInspectionPath(targetX, targetY)) continue;
       best = &object;
       nearest = distance;
       npcPriority = closeNpc;
     }
   }
   return best;
 }

 bool courtyardMirrorReady() const {
   return repairs.courtyard_unlocked("hall_mari") || repairs.courtyard_unlocked("greenhouse_mari");
 }

 bool onCourtyardDoorSide(const Object& door, std::string_view side) const {
   if (side == "s") return y >= door.y + door.h;
   if (side == "n") return y <= door.y;
   if (side == "e") return x >= door.x + door.w;
   if (side == "w") return x <= door.x;
   return side.empty();
 }

 void interactCourtyardDoor(const Object& door, const std::string& id) {
   if (id == "intro") {
     message = source_text("Talk to Hoshi in the kitchen first.");
     return;
   }
   if (id == "sealed") {
     message = property(door, "message", std::string(source_text("The door is blocked by debris.")));
     return;
   }
   const auto side = property(door, "courtyard_clear_from", std::string());
   if (!onCourtyardDoorSide(door, side)) {
     message = id == "kitchen_archive" ? source_text("You can clear the debris from the Red Room side.")
                                        : source_text("You can clear the debris from the storeroom side.");
     return;
   }
   const int keyLevel = requiredDoorKey(door);
   if (courtyard().door_key_level() < keyLevel) {
     message = localizedFormat(source_text("You need a level {0} key."), {std::to_string(keyLevel)});
     return;
   }
   if (!repairs.buy_courtyard_unlock(id, 0, 0)) {
     message = source_text("Couldn’t save the opened passage.");
     return;
   }
   message = property(door, "message", std::string(source_text("The passage is open.")));
 }

 void interactCourtyard(const Object& object, const std::string& room, const std::string& spawn) {
   const auto action = property(object, "courtyard_action", std::string());
   if (action == "shop") {
     if (const auto vendor = shopVendor(property(object, "shop_vendor", std::string()))) openShop(*vendor);
     return;
   }
   if (action == "mirror") {
     if (courtyardMirrorReady()) stairTransition = StairTransition{room, spawn};
     else message = source_text("The second mirror is in Mari’s room, beyond the living room.");
     return;
   }
   auto next = courtyard();
   if (action == "answer_payphone") {
     beginDialogue(object);
     if (!dialogue.empty()) {
       dialogueReceipts.emplace_back(payphoneCall);
       message.clear();
     }
   } else if (action == "take_radio") {
     if (next.tookLibraryRadio) return;
     next.tookLibraryRadio = true;
     if (commitCourtyard(std::move(next))) {
       if (campaignMode()) beginCampaignScene("radio_contact");
       else queueRadio("alpina_contact");
       message.clear();
     }
   } else if (action == "panel_1" || action == "panel_2") {
     const bool first = action == "panel_1";
     const auto required = first ? MansionPower::Off : MansionPower::FirstPanel;
     if (next.power < required) {
       message = source_text("Switch on panel 1 in the east switchroom first. You can get there through the hall.");
       return;
     }
     if (next.power > required) { message = source_text("The breaker is already on."); return; }
     if (!first && std::any_of(layer("entities")->objects.begin(), layer("entities")->objects.end(), [&](const auto& door) {
          return door.type == "door" && property(door, "story_condition", std::string()) == "before_full_power" &&
                 playerInDoorway(door);
         })) {
       message = source_text("Step away from the doorway.");
       return;
     }
     next.power = first ? MansionPower::FirstPanel : MansionPower::BothPanels;
     if (commitCourtyard(std::move(next))) {
       updateHallGhostPacks();
       audio.play_sound("Flash_Light");
       message = first ? source_text("The right light by the front door is on.") : source_text("The front entrance is unlocked. The dining room is now your checkpoint.");
       if (first) queueRadio("alpina_second_panel");
     }
   } else if (action == "cabinet_lever") {
     if (!next.metHoshi) { message = source_text("Talk to Hoshi in the dining room first."); return; }
     if (next.cabinetMoved) { message = source_text("The passage is already clear."); return; }
     next.cabinetMoved = true;
     if (commitCourtyard(std::move(next))) {
       cabinetSlide = cabinetSlideTime;
       audio.play_sound("Wood");
       message.clear();
     }
   } else if (action == "restore") {
     const auto& sections = restorationOn(map.name);
     const auto section = std::find_if(sections.begin(), sections.end(),
                                       [&](const auto& entry) { return entry.id == object.name; });
     if (section == sections.end() || next.litSections.contains(object.name)) return;
     if (!storyCondition(section->requirement)) {
       message = property(object, "message", std::string(source_text("This area is still inaccessible.")));
       return;
     }
     if (repairs.memory_orbs() < section->cost) {
       message = localizedFormat(source_text("Restoring this costs {0} memory."), {std::to_string(section->cost)});
       return;
     }
     next.litSections.insert(object.name);
     if (commitCourtyard(std::move(next), section->cost)) {
       audio.play_sound("Flash_Light");
       if (section->room == "kitchen" && roomRestored("kitchen")) {
         message = source_text("The kitchen is lit. Respawn point: kitchen.");
         queueRadio("kitchen_ready");
       } else {
         message = property(object, "success_message", std::string(source_text("The lights are back on.")));
         if (section->id == "upper_west_stairs_landing") queueRadio("hoshi_moved");
       }
     }
   } else if (action == "harvest") {
     if (courtyard().hasHerbs) { message = source_text("There’s already lemon balm in your bag."); return; }
     if (!courtyard().herbsReady) { message = source_text("The lemon balm will grow back once you clear a level."); return; }
     next.hasHerbs = true;
     next.herbsReady = false;
     if (commitCourtyard(std::move(next))) message = source_text("Lemon balm collected. You can brew tea in the kitchen.");
   } else if (action == "brew") {
     if (courtyard().hasTea) { message = source_text("The thermos is already full."); return; }
     if (!courtyard().hasHerbs) {
       if (courtyard().door_key_level() < 2) message = source_text("The tea needs lemon balm. A level 2 key opens the greenhouse.");
       else if (!courtyard().herbsReady) message = source_text("The lemon balm in the greenhouse grows back after you clear a level.");
       else message = source_text("The tea needs lemon balm from the greenhouse.");
       return;
     }
     next.hasHerbs = false;
     next.hasTea = true;
     if (commitCourtyard(std::move(next))) message = source_text("The tea is ready. Press T in the basement to restore a heart.");
   }
 }

 void interactStoryDoor(const Object& door, bool onApproach = false) {
   if (door.name == "hall_library") {
     if (!noticedLibraryDoor) {
       noticedLibraryDoor = true;
       audio.play_sound("mansion_door_locked");
     }
     message = source_text("The door to the hall is locked. The radio on the library wall is ringing.");
   } else if (door.name == "operating_anteroom") {
     message = source_text("Answer the phone in the operating room.");
   } else if (door.name == "front") {
     if (!courtyard().inspectedFront) {
       auto next = courtyard();
       next.inspectedFront = true;
       if (!commitCourtyard(std::move(next))) return;
       audio.play_sound("mansion_door_locked");
     }
     if (courtyard().has_radio()) queuePowerAdvice();
     if (onApproach && courtyard().has_radio())
       message = source_text("The lock has no power.");
     else if (courtyard().power == MansionPower::FirstPanel)
       message = source_text("Switch on panel 2 by the dining room to unlock this door.");
     else message = source_text("The lock has no power. You can reach the panels through the dining room entrance from the yard.");
   } else if (door.name == "hall_electrical_2") {
     message = source_text("The breaker room door shut when the power came on.");
   } else if (door.name == "darkroom_kitchen") {
     message = source_text("Talk to Hoshi in the dining room first.");
   } else if (door.name == "dining_kitchen") {
     message = source_text("The grooves in the parquet run to the left. The cabinet slides. The lever is on the kitchen side.");
   } else {
     message = source_text("There’s a way around to the kitchen from outside. The cabinet lever is inside.");
   }
 }

 void noticeCourtyardDoors() {
   if (map.name != courtyardRoom) return;
   const bool entrancePowered = storyCondition("entrance_power");
   for (const auto& door : layer("entities")->objects) {
     if (door.name != "front" && door.name != "hall_library") continue;
     if (door.name == "front" && entrancePowered) continue;
     const float targetX = std::clamp(x, door.x, door.x + door.w);
     const float targetY = std::clamp(y, door.y, door.y + door.h);
     if (std::hypot(x - targetX, y - targetY) > 16.f || !clearInspectionPath(targetX, targetY)) continue;
     if (!entrancePowered && courtyard().tookLibraryRadio) queuePowerAdvice();
     const bool firstVisit = door.name == "front" ? !courtyard().inspectedFront : !noticedLibraryDoor;
     if (firstVisit && !doorOpen(door)) {
       interactStoryDoor(door, true);
       messageTime = 4.f;
     }
     return;
   }
 }

 void interact() {
   const auto* target = inspectionTarget();
   if (!target) return;
   const Object object = *target; // A transition may replace the map.
   const auto targetRoom = property(object, "target_room", std::string());
   const auto targetSpawn = property(object, "target_spawn", std::string("start"));
   const bool hoshiShadow = object.haunt && object.haunt->hoshi;
   if (object.type == "repair") {
     if (object.repair == RepairProp::KitchenFloor && repairs.next(RepairProp::KitchenLeak)) {
       message = source_text("Fix the leak under the sink first.");
       messageTime = 3.f;
       return;
     }
     const auto* repair = repairs.next(object.repair);
     if (repair && repairs.memory_stars() < repair->starCost) {
       message = starRequired;
       messageTime = 3.5f;
       return;
     }
     if (repair && repairs.memory_orbs() < repair->orbCost) {
       message = localizedFormat(source_text("Repairs cost {0} memory. Monsters in the basement sometimes drop orbs."),
                   {std::to_string(repair->orbCost)});
       messageTime = 3.5f;
       return;
     }
     if (repairs.start(object.repair)) {
       const float dx = object.x + object.w / 2 - x, dy = object.y + object.h / 2 - y;
       dir = std::abs(dx) > std::abs(dy) ? (dx < 0 ? 2 : 3) : (dy < 0 ? 1 : 0);
       messageTime = 0;
       moving = false;
       strikeTime = -1.f;
     }
     return;
   } else if (object.type == "door") {
     if (object.props.contains("story_condition")) {
       interactStoryDoor(object);
     } else if (const auto id = property(object, "courtyard_gate", std::string()); !id.empty()) {
       interactCourtyardDoor(object, id);
     } else if (property(object, "locked", false)) {
       message = property(object, "message", std::string(source_text("Locked.")));
     } else if (object.props.count("starts_open")) {
       const bool wasOpen = doorOpen(object);
       doors[key(object)] = !wasOpen;
       if (property(object, "service_gate", false)) message = wasOpen ? source_text("The gate is closed.") : source_text("The gate is open.");
       else message = wasOpen ? source_text("The door is closed.") : source_text("The door is open.");
     } else if (!doorOpen(object)) {
       doors[key(object)] = true;
       message = source_text("The door is open. Press E again to go in.");
     } else if (!targetRoom.empty()) {
       load(targetRoom, targetSpawn);
       message.clear();
     } else {
       doors[key(object)] = false;
       message = source_text("The door is closed.");
     }
   } else if (object.type == "campaign_action") {
     interactCampaign(object.name);
     return;
   } else if (object.type == "courtyard_action") {
     interactCourtyard(object, targetRoom, targetSpawn);
   } else if (object.type == "transition") {
     load(targetRoom, targetSpawn);
   } else if (object.type == "pickup") {
     picked.insert(key(object));
     message = property(object, "message", std::string(source_text("Picked up.")));
   } else if (object.type == "artwork" || hoshiShadow) {
     const auto path = hoshiShadow ? "Cutscenes/hoshi-shadow.png" : property(object, "artwork", std::string());
     if (!path.empty() && path.find("..") == std::string::npos && !fs::path(path).is_absolute()) {
       if (auto* image = assets.texture("Mansion/" + path)) {
         artwork = ArtworkView{image, property(object, "title", std::string()),
                               property(object, "message", std::string()),
                               hoshiShadow || property(object, "artwork_fullscreen", false)};
         if (artwork->fullscreen) SDL_SetTextureScaleMode(image, SDL_SCALEMODE_NEAREST);
         moving = false;
         strikeTime = -1.f;
         messageTime = 0.f;
         return;
       }
     }
     message = property(object, "message", std::string());
   } else {
     message = property(object, "message", std::string(source_text("Nothing unusual.")));
     if (courtyardMode() && property(object, "story_clue", false)) {
       if (!courtyard().readClues.contains(object.name)) {
         auto next = courtyard();
         next.readClues.insert(object.name);
         if (!commitCourtyard(std::move(next))) return;
       }
       messageTime = 5.f;
       return;
     }
   }
   messageTime = 3;
 }

 void drawArtwork(SDL_Renderer* renderer) {
   float width = 0.f, height = 0.f;
   if (!SDL_GetTextureSize(artwork->image, &width, &height) || width <= 0.f || height <= 0.f) return;
   if (artwork->fullscreen) {
     const float fit = std::min(canvasW / width, canvasH / height);
     const float scale = fit >= 1.f ? std::floor(fit) : fit;
     const float artWidth = std::round(width * scale), artHeight = std::round(height * scale);
     const SDL_FRect image{std::floor((canvasW - artWidth) / 2), std::floor((canvasH - artHeight) / 2),
                           artWidth, artHeight};
     SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
     SDL_RenderClear(renderer);
     SDL_RenderTexture(renderer, artwork->image, nullptr, &image);
     if (image.x >= 40.f)
       pixel_ui::keycap(renderer, text, {canvasW - 37.f, canvasH - 23.f, 27, 14}, "Esc");
     return;
   }
   ui::fill(renderer, {0, 0, float(canvasW), float(canvasH)}, {8, 8, 14, 215});
   constexpr float inset = 12.f, lineHeight = 15.f, gap = 7.f, footer = 16.f;
   const float panelWidth = std::min(350.f, canvasW - 2 * inset);
   const auto title = text.layout(text.body(), localized(artwork->title), panelWidth - 2 * inset);
   const auto caption = text.layout(text.small(), localized(artwork->caption), panelWidth - 2 * inset);
   const float textSpace = lineHeight * (title.lines.size() + caption.lines.size()) + 3 * gap + footer;
   const float scale = std::min((panelWidth - 2 * inset) / width,
                                (canvasH - 4 * inset - textSpace) / height);
   if (scale <= 0.f) return;
   const float artWidth = std::floor(width * scale), artHeight = std::floor(height * scale);
   const float panelHeight = artHeight + 2 * inset + textSpace;
   const Rect box{std::floor((canvasW - panelWidth) / 2), std::floor((canvasH - panelHeight) / 2),
                  panelWidth, panelHeight};
   pixel_ui::panel(renderer, box);
   const SDL_FRect image{std::floor((canvasW - artWidth) / 2), box.y + inset, artWidth, artHeight};
   ui::fill(renderer, {image.x - 1, image.y - 1, image.w + 2, image.h + 2}, pixel_ui::brass);
   SDL_RenderTexture(renderer, artwork->image, nullptr, &image);

   float lineY = image.y + image.h + gap;
   text.draw(renderer, text.body(), title, box.x + inset, lineY, lineHeight, pixel_ui::amber);
   lineY += lineHeight * title.lines.size();
   text.draw(renderer, text.small(), caption, box.x + inset, lineY, lineHeight, pixel_ui::paper);
   lineY += lineHeight * caption.lines.size() + gap;
   pixel_ui::keycap(renderer, text, {box.x + inset, lineY, 14, 14}, "E");
   pixel_ui::keycap(renderer, text, {box.x + inset + 18, lineY, 27, 14}, "Esc");
   text.draw_line(renderer, text.small(), localized(source_text("Close")), box.x + inset + 51, lineY + 1,
                  pixel_ui::mutedPaper);
 }

 void drawNotice(SDL_Renderer* renderer) {
   constexpr float lineHeight = 15;
   auto* font = text.body();
   const auto lines = text.layout(font, localized(message), float(canvasW - 36));
   const float height = 11 + lineHeight * lines.lines.size();
   const Rect box{8, canvasH - height - 8, float(canvasW - 16), height};
   pixel_ui::panel(renderer, box);
   text.draw(renderer, font, lines, box.x + 10, box.y + 5, lineHeight, pixel_ui::paper);
 }
 void drawMansionInspection(SDL_Renderer* renderer, bool hasDialogueHint) {
   if (!dialogue.empty() || repairs.active() || shop) return;
   const auto* target = inspectionTarget();
   const bool hoshiShadow = target && target->haunt && target->haunt->hoshi;
   if (!hoshiShadow && messageTime > 0 && !message.empty()) {
     drawNotice(renderer);
     return;
   }
   const auto* repair = target && target->type == "repair" ? repairs.next(target->repair) : nullptr;
   if (!target || (hasDialogueHint && !hoshiShadow && !repair && !target->props.contains("shop_vendor") &&
                   target->type != "campaign_action")) return;

   std::string source = repair ? repair->prompt : hoshiShadow ? source_text("Hoshi") :
                        target->type == "character" ? source_text("Talk") : source_text("Inspect");
   int keyLevel = 0;
   if (courtyardMode() && !repair) {
     source = property(*target, "prompt", source);
     if (target->type == "door" && target->props.count("starts_open")) {
       const bool open = doorOpen(*target);
       const bool gate = property(*target, "service_gate", false);
       source = gate ? (open ? source_text("Close gate") : source_text("Open gate"))
                     : (open ? source_text("Close door") : source_text("Open door"));
     }
     keyLevel = requiredDoorKey(*target);
   }
   std::string action = keyLevel > 0 ? localizedFormat(source_text("Level {0} lock"), {std::to_string(keyLevel)})
                                     : std::string(localized(source));
   if (repair && repair->starCost > 0) action += localizedFormat(source_text(" · {0} star"), {std::to_string(repair->starCost)});

   auto* font = text.body();
   const int cost = repair ? repair->orbCost : property(*target, "memory_cost", 0);
   const std::string amount = std::to_string(cost);
   const float suffixWidth = cost > 0 ? text.measure(font, amount) + 22 : 0;
   const auto lines = text.layout(font, action, canvasW - 45.f - suffixWidth);
   const float height = 8.f + 15.f * lines.lines.size();
   const Rect box{8, canvasH - height - 8, 29 + lines.width + suffixWidth, height};
   pixel_ui::panel(renderer, box);
   pixel_ui::keycap(renderer, text, {box.x + 4, box.y + 4, 13, 14}, "E");
   text.draw(renderer, font, lines, box.x + 22, box.y + 3, 15, pixel_ui::paper);
   if (cost > 0) {
     const float divider = box.x + box.w - suffixWidth - 2;
     ui::fill(renderer, {divider, box.y + 5, 1, 12}, pixel_ui::mutedBrass);
     pixel_ui::orb(renderer, divider + 5, box.y + 8, repairs.memory_orbs() >= cost);
     text.draw_line(renderer, font, amount, divider + 15, box.y + 3, pixel_ui::paper);
   }
 }
 void drawDialogueHint(SDL_Renderer* renderer, const Object& character) {
   const float center = std::round(screen(character.x + character.w / 2, character.y, 0, 0).x);
   const float top = std::round(screen(character.x, character.y, 0, 0).y);
   const float left = std::clamp(center - 19, 3.f, float(canvasW - 41));
   pixel_ui::keycap(renderer, text, {left, std::max(3.f, top - 17), 38, 14}, "Enter");
 }
 void updatePatrols() {
  auto entities=layer("entities");
  if(!entities)return;
  for(auto& o:entities->objects) {
   if(o.type!="character"||!o.visible)continue;
   float patrolTime=idleTime;
   if(o.combat) {
    auto& combat=*o.combat;
    if(combatMap() && combat.health==0)continue;
    if(combat.hitTime>=0.f) {
     const float elapsed=idleTime-combat.hitTime;
     const float duration=combat.duration();
     if(elapsed<duration)continue;
     combat.patrolDelay+=duration;
     combat.hitTime=-1.f;
     if(combat.health==0)combat.health=combat.maxHealth;
    }
    if(combatMap() && combat.alerted)continue;
    patrolTime-=combat.patrolDelay;
   }
   if (!o.props.contains("patrol_min_x")) continue;
   const float lo=property(o,"patrol_min_x",o.x),hi=property(o,"patrol_max_x",o.x);
   const float speed=property(o,"patrol_speed",0.f),range=hi-lo;
   if (range <= 0.f) continue;
   const float phase=std::fmod((patrolTime+property(o,"patrol_phase",0.f))*speed,2.f*range);
   o.patrolReverse=phase>range;
   o.x=lo+(o.patrolReverse?2.f*range-phase:phase);
  }
 }
 SDL_FPoint characterFeet(const Object& o) const {
  return {o.x+o.w/2,o.y+o.h+property(o,"foot_offset",0.f)};
 }
 const GhostPackProfile* ghostPackProfile() const {
  return map.combatArea ? map.combatArea->profile() : nullptr;
 }
 const GhostRetreat* ghostRetreat(const Object& actor) const {
  const auto* profile = ghostPackProfile();
  return actor.packGhost && profile && profile->retreat ? &*profile->retreat : nullptr;
 }
 float characterOpacity(const Object& o) const {
  if (!objectActive(o)) return 0.f;
  if (o.flight && o.flight->elapsed >= 0.f)
   return 1.f - proximityOpacity(o.flight->elapsed, characterFlightFadeStart, characterFlightTime);
  if (o.combat && combatMap()) {
   if (o.combat->lightFade >= 0.f) return 1.f - std::clamp(o.combat->lightFade / lightFadeTime, 0.f, 1.f);
   const float deathOpacity = o.combat->health == 0 ?
       std::clamp((.9f - (idleTime - o.combat->hitTime)) / .55f, 0.f, 1.f) : 1.f;
   if (!map.combatArea || o.encounter || room_miniboss(o.combat->kind)) return deathOpacity;
   const auto feet = characterFeet(o);
   const float distance = std::hypot(x - feet.x, y - feet.y);
   if (ghostPackProfile()) {
    const auto* retreat = ghostRetreat(o);
    return retreat ? deathOpacity * proximityOpacity(distance, 0.f, retreat->fadeTiles * map.tile) : deathOpacity;
   }
   return deathOpacity * (1.f - proximityOpacity(distance,
       (hallGhostRangeTiles - hallGhostFadeTiles) * map.tile, hallGhostRangeTiles * map.tile));
  }
  if(!o.props.count("fade_near"))return 1.f;
  const auto feet=characterFeet(o);
  return proximityOpacity(std::hypot(x-feet.x,y-feet.y),property(o,"fade_near",0.f),property(o,"fade_far",1.f));
 }
 bool fleeingCharacterInSight(const Object& actor, SDL_FPoint feet) {
  const auto head = screen(actor.x + actor.w / 2.f, actor.y + actor.h / 4.f, 0.f, 0.f);
  return head.x >= 0.f && head.x < canvasW && head.y >= 0.f && head.y < canvasH &&
      clearCombatPath({x, y}, feet, true);
 }
 void updateFleeingCharacters(float dt) {
  auto* entities = layer("entities");
  if (!entities || dt <= 0.f) return;
  for (auto& actor : entities->objects) {
   if (!actor.visible || !actor.flight) continue;
   auto& flight = *actor.flight;
   if (flight.elapsed < 0.f) {
    const auto feet = characterFeet(actor);
    const SDL_FPoint away{feet.x - x, feet.y - y};
    const float distance = std::hypot(away.x, away.y);
    if (distance > flight.rangeTiles * map.tile || !fleeingCharacterInSight(actor, feet)) continue;
    flight.direction = distance > 0.f ? SDL_FPoint{away.x / distance, away.y / distance} : SDL_FPoint{1.f, 0.f};
    flight.elapsed = 0.f;
   }
   const float previous = flight.elapsed;
   flight.elapsed = std::min(characterFlightTime, previous + dt);
   if (flight.elapsed < characterFlightDelay) continue;
   actor.patrolReverse = flight.direction.x < 0.f;
   const float travel = flight.speedTiles * map.tile * (flight.elapsed - std::max(previous, characterFlightDelay));
   actor.x += flight.direction.x * travel;
   actor.y += flight.direction.y * travel;
   if (flight.elapsed >= characterFlightTime) actor.visible = false;
  }
 }
 bool clearCombatPath(SDL_FPoint from, SDL_FPoint feet, bool checkDoors = false) {
  const float offset = 3.f * map.tile / 16.f;
  const auto intersects = [&](const Object& obstacle) {
   const SDL_FRect bounds{obstacle.x,obstacle.y,obstacle.w,obstacle.h};
   float x1=from.x,y1=from.y-offset,x2=feet.x,y2=feet.y-offset;
   return SDL_GetRectAndLineIntersectionFloat(&bounds,&x1,&y1,&x2,&y2);
  };
  if(auto walls=layer("collision"))for(const auto& wall:walls->objects) {
   if (collisionActive(wall) && intersects(wall)) return false;
  }
  if (checkDoors) if (const auto* entities = layer("entities")) for (const auto& door : entities->objects) {
   if (door.type == "door" && !doorOpen(door) && intersects(door)) return false;
  }
  return true;
 }
 bool clearCombatPath(SDL_FPoint feet) { return clearCombatPath({x, y}, feet); }
 void placeHallGhost(Object& ghost, const Object& type, SDL_FPoint feet, const SDL_FRect& bounds) {
  auto name = std::move(ghost.name);
  ghost = type;
  ghost.name = std::move(name);
  ghost.visible = true;
  ghost.packGhost = true;
  ghost.x = feet.x - ghost.w / 2.f;
  ghost.y = feet.y - ghost.h - property(ghost, "foot_offset", 0.f);
  ghost.combat->patrolDelay = idleTime;
  if (enemy_profile(ghost.combat->kind).patrolSpeed == 0.f) return;
  const float unit = map.tile / 4.f;
  const auto patrolEnd = [&](int direction) {
   float end = ghost.x;
   for (int step = 1; step <= 3; ++step) {
    const SDL_FPoint next{feet.x + direction * step * unit, feet.y};
    if (!SDL_PointInRectFloat(&next, &bounds) || blocked(next.x, next.y)) break;
    end = next.x - ghost.w / 2.f;
   }
   return end;
  };
  const float left = patrolEnd(-1), right = patrolEnd(1);
  ghost.props["patrol_min_x"] = left;
  ghost.props["patrol_max_x"] = right;
  ghost.props["patrol_phase"] = (ghost.x - left) / property(ghost, "patrol_speed", 1.f);
 }
 void spawnHallGhostPack(HallGhostPack& pack, std::vector<Object>& actors) {
  const float tile = float(map.tile);
  const auto playerDistance = [&](SDL_FPoint point) { return std::hypot(point.x - x, point.y - y); };
  const float safetyRadius = (pack.anchor ? hallGhostRespawnTiles : hallGhostSpawnBufferTiles) * tile;
  std::vector<SDL_FPoint> candidates;
  for (float row = pack.bounds.y + .75f * tile; row < pack.bounds.y + pack.bounds.h; row += tile) {
   for (float column = pack.bounds.x + .5f * tile; column < pack.bounds.x + pack.bounds.w; column += tile) {
    if (playerDistance({column, row}) <= safetyRadius || blocked(column, row)) continue;
    const bool occupied = std::any_of(actors.begin(), actors.end(), [&](const Object& actor) {
     if (!actor.visible || (!actor.flight && (!actor.combat || actor.combat->health == 0))) return false;
     const auto feet = characterFeet(actor);
     return std::hypot(column - feet.x, row - feet.y) < 2.f * tile;
    });
    if (!occupied) candidates.push_back({column, row});
   }
  }
  std::shuffle(candidates.begin(), candidates.end(), hallRandom);
  const int desired = pack.capacity == 3 && std::bernoulli_distribution(.35)(hallRandom) ? 3 : 2;
  for (const auto anchor : candidates) {
   std::array<SDL_FPoint, 3> formation{anchor};
   int count = 1;
   for (const auto next : candidates) {
    if (std::hypot(next.x - anchor.x, next.y - anchor.y) > 3.f * tile ||
        std::any_of(formation.begin(), formation.begin() + count, [&](SDL_FPoint member) {
         return std::hypot(next.x - member.x, next.y - member.y) < 1.5f * tile;
        }) || !clearCombatPath(anchor, next)) continue;
    formation[count++] = next;
    if (count == desired) break;
   }
   if (count < 2) continue;
   std::sort(formation.begin(), formation.begin() + count,
             [&](SDL_FPoint a, SDL_FPoint b) { return playerDistance(a) < playerDistance(b); });
   auto rearType = EnemyKind::Crawler;
   const auto* profile = ghostPackProfile();
   if (!profile) {
    if (pack.ambush) rearType = EnemyKind::Lurker;
    else if (map.combatArea->weakRoster) rearType = pack.capacity == 3 ? EnemyKind::Bat : EnemyKind::Blob;
    else if (count == 3 || std::bernoulli_distribution(.75)(hallRandom)) rearType = EnemyKind::Wisp;
   }
   for (int i = 0; i < count; ++i) {
    auto kind = profile ? profile->roster[i] : EnemyKind::Crawler;
    if (i == count - 1) {
     kind = profile ? (pack.ambush ? profile->ambushRear : kind) : rearType;
    } else if (!profile && i == 1 && count == 3 && map.combatArea->weakRoster) {
     kind = EnemyKind::Blob;
    }
    const auto& type = map.combatArea->ghostTypes.at(kind);
    placeHallGhost(actors[pack.firstGhost + i], type, formation[i], pack.bounds);
   }
   for (int i = count; i < pack.capacity; ++i) actors[pack.firstGhost + i].visible = false;
   pack.anchor = anchor;
   return;
  }
 }
 void updateHallGhostPacks() {
  if (!map.combatArea || map.combatArea->packs.empty()) return;
  auto& area = *map.combatArea;
  auto& actors = layer("entities")->objects;
  const auto selected = selectGhostPackProfile(area);
  if (selected != area.activeProfile) {
   area.activeProfile = selected;
   for (auto& pack : area.packs) {
    pack.anchor.reset();
    const auto first = actors.begin() + pack.firstGhost;
    for (auto ghost = first; ghost != first + pack.capacity; ++ghost) ghost->visible = false;
   }
   nextHallSpawnCheck = idleTime;
  }
  if (idleTime < nextHallSpawnCheck) return;
  nextHallSpawnCheck = idleTime + hallSpawnCheckInterval;
  for (auto& pack : area.packs) {
   if (pack.anchor && std::hypot(x - pack.anchor->x, y - pack.anchor->y) <= hallGhostRespawnTiles * map.tile) continue;
   const auto first = actors.begin() + pack.firstGhost;
   if (std::any_of(first, first + pack.capacity,
                   [](const Object& actor) { return actor.visible && actor.combat->health > 0; })) continue;
   spawnHallGhostPack(pack, actors);
   if (!pack.anchor && !area.profile()) pack.anchor = center(pack.bounds);
  }
 }
 void spawnRoomGhosts() {
  auto& actors = layer("entities")->objects;
  const auto& floor = layer("floor")->data;
  std::vector<Object> templates;
  std::copy_if(actors.begin(), actors.end(), std::back_inserter(templates), [](const Object& actor) {
   return property(actor, "ghost_spawn_template", false);
  });
  const float tile = float(map.tile);
  const float arrivalClearance = std::max_element(templates.begin(), templates.end(), [](const Object& a, const Object& b) {
   return a.flight->rangeTiles < b.flight->rangeTiles;
  })->flight->rangeTiles * tile;
  std::uniform_int_distribution<std::size_t> variant(0, templates.size() - 1);
  for (const auto& room : map.roomGhostSpawns) {
   if (!room.maxCount || !room.chance || !std::bernoulli_distribution(room.chance / 100.)(roomGhostRandom)) continue;
   std::vector<SDL_FPoint> candidates;
   for (const auto& area : room.areas) {
    for (float row = area.y + .75f * tile; row < area.y + area.h; row += tile) {
     for (float column = area.x + .5f * tile; column < area.x + area.w; column += tile) {
      if (floor[int(row/tile) * map.w + int(column/tile)] && !blocked(column, row) &&
          std::hypot(column - x, row - y) > arrivalClearance)
       candidates.push_back({column, row});
     }
    }
   }
   std::shuffle(candidates.begin(), candidates.end(), roomGhostRandom);
   int placed = 0;
   for (const auto point : candidates) {
    const bool occupied = std::any_of(actors.begin(), actors.end(), [&](const Object& actor) {
     if (!actor.visible || actor.type != "character") return false;
     const auto feet = characterFeet(actor);
     return std::hypot(point.x - feet.x, point.y - feet.y) < 2.f * tile;
    });
    if (occupied) continue;
    Object actor = templates[variant(roomGhostRandom)];
    actor.name = "room_ghost_" + room.room + "_" + std::to_string(placed);
    actor.ghostSpawnRoom = room.room;
    actor.props.erase("ghost_spawn_template");
    actor.visible = true;
    actor.x = point.x - actor.w / 2.f;
    actor.y = point.y - actor.h - property(actor, "foot_offset", 0.f);
    actors.push_back(std::move(actor));
    if (++placed == room.maxCount) break;
   }
  }
 }
 bool strikeReaches(const Object& o,SDL_FPoint facing) {
  const auto feet=characterFeet(o);
  const float dx=feet.x-x,dy=feet.y-y;
  const float forward=dx*facing.x+dy*facing.y;
  const float sideways=dx*facing.y-dy*facing.x;
  const float unit=map.tile/16.f, radius=property(o,"foot_width",12.f)/2;
  return forward>0.f && forward<=28*unit+radius && std::abs(sideways)<=12*unit+radius && clearCombatPath(feet);
 }
 void splitTwoHeaded(const Object& parent, std::vector<Object>& actors) {
  const auto origin = characterFeet(parent);
  auto first = origin;
  for (int i = 0; i < 2; ++i) {
   const auto name = splitBlobName(parent, i);
   auto blob = std::find_if(actors.begin(), actors.end(), [&](const Object& actor) { return actor.name == name; });
   if (blob == actors.end() || blob->visible) continue;
   const float side = i == 0 ? -1.f : 1.f;
   const std::array<SDL_FPoint, 6> offsets{{{side*14.f,0.f}, {0.f,side*14.f}, {-side*14.f,0.f},
                                           {0.f,-side*14.f}, {side*8.f,0.f}, {0.f,side*8.f}}};
   auto point = origin;
   for (const auto offset : offsets) {
    const SDL_FPoint candidate{origin.x + offset.x, origin.y + offset.y};
    if ((i == 0 || std::hypot(candidate.x - first.x, candidate.y - first.y) >= 8.f) &&
        arenaSpaceFree(candidate) && clearCombatPath(origin, candidate, true)) {
     point = candidate;
     break;
    }
   }
   if (i == 0) first = point;
   blob->x = point.x - blob->w / 2.f;
   blob->y = point.y - blob->h - property(*blob, "foot_offset", 0.f);
   blob->visible = true;
   blob->combat->phase = AttackPhase::Spawn;
   blob->combat->attackTime = blobSpawnTime;
   blob->combat->alerted = true;
  }
 }
 void applyStrike() {
  auto entities=layer("entities");
  if(!entities)return;
  const auto direction=strikeDirections[dir];
  bool hallGhostKilled = false;
  std::vector<const Object*> splits;
  for(auto& o:entities->objects) {
   if(!objectActive(o)||!o.combat||o.combat->health==0||o.combat->hitTime>=0.f||
      ghostRetreat(o)||!strikeReaches(o,direction))continue;
   auto& combat=*o.combat;
   const auto feet = characterFeet(o);
   const bool unique = room_miniboss(combat.kind);
   if (pointLit(feet) || (o.encounter && !clearCombatPath({x,y},feet,true))) continue;
   if (unique && (!inMinibossRoom(o,{x,y}) || !clearCombatPath({x,y},feet,true))) continue;
   if (combat.kind == EnemyKind::Antler && combat.phase == AttackPhase::Ready && combat.alerted &&
       dot(combat.facing, unitDirection(feet, {x,y})) >= .6f) continue;
   combat.health = std::max(0, combat.health - 1 - int(playerUpgrade("strike_power")));
   if (combatMap() && combat.health == 0) {
    hallGhostKilled |= map.combatArea.has_value() && !ghostPackProfile() && !unique && !o.encounter;
    if (dungeonDepth && combat.kind == EnemyKind::TwoHeaded) splits.push_back(&o);
    if (combat.kind == EnemyKind::Blob) blobPuddles.push_back({feet,idleTime+blobPuddleTime});
    if (unique) {
     auto next = courtyard();
     next.defeatedGhosts.insert(o.name);
     commitCourtyard(std::move(next));
    }
    if (courtyardMode() && dungeonDepth == alpinaTargetDepth && combat.kind == EnemyKind::HornedBeast &&
        !courtyard().defeatedTenthGuardian) {
     auto next = courtyard();
     next.defeatedTenthGuardian = true;
     next.deepestDescent = std::max(next.deepestDescent, dungeonDepth);
     commitCourtyard(std::move(next));
    }
    const auto drop = legendary_floor(dungeonDepth) && combat.kind == EnemyKind::HornedBeast ? MemoryDropKind::Star :
        o.encounter ? MemoryDropKind::Small :
        memory_drop(combat.kind, std::uniform_int_distribution<int>{0, 99}(orbRandom));
    if (drop != MemoryDropKind::None) {
     const float delay = drop == MemoryDropKind::Star ? memoryStarPickupDelay : memoryDropDelay;
     memoryDrops.push_back({drop, characterFeet(o), idleTime + delay});
    }
   }
   combat.hitTime=idleTime;
   const bool braced = combatMap() && combat.health > 0 && charges(combat.kind) &&
                       (combat.phase == AttackPhase::Windup || combat.phase == AttackPhase::Charge);
   if (!braced && (combat.phase != AttackPhase::Flee || combat.health == 0)) {
    combat.phase = AttackPhase::Recover;
    combat.attackTime = .25f;
   }
   combat.alerted = combatMap();
   const float distance = braced ? 0.f : map.tile / 16.f * std::max(1, 6-combat.maxHealth);
   combat.knock={distance*direction.x,distance*direction.y};
  }
  // Finish the hit before revealing the new enemies so they cannot take the blow that created them.
  for (const auto* parent : splits) splitTwoHeaded(*parent, entities->objects);
  if (!hallGhostKilled) return;
  for (auto& ghost : entities->objects) {
   if (!ghost.visible || ghost.encounter || !ghost.combat || ghost.combat->health == 0 || ghost.combat->phase == AttackPhase::Flee ||
       enemy_profile(ghost.combat->kind).fleeSpeedTiles <= 0.f) continue;
   const auto feet = characterFeet(ghost);
   if (std::hypot(x - feet.x, y - feet.y) > hallGhostRangeTiles * map.tile) continue;
   ghost.combat->phase = AttackPhase::Flee;
   ghost.combat->attackTime = 0.f;
   ghost.combat->alerted = true;
  }
 }
 void collectMemoryDrops(float dt) {
  int memory = 0, stars = 0;
  const int capacity = HoshiRepairs::max_memory_orbs - repairs.memory_orbs();
  std::erase_if(memoryDrops, [&](MemoryDrop& drop) {
   if (idleTime < drop.pickupAt) return false;
   const float dx = x - drop.feet.x, dy = y - drop.feet.y;
   const float distance = std::hypot(dx, dy);
   const bool star = drop.kind == MemoryDropKind::Star;
   if (distance > (star ? memoryPickupRadius : memoryMagnetRadius) || !clearCombatPath(drop.feet)) {
    drop.attractionTime = 0.f;
    return false;
   }
   if (star) {
    if (repairs.memory_stars() + stars == HoshiRepairs::max_memory_stars) return false;
    ++stars;
    return true;
   }
   const float attractionDt = std::min(dt, idleTime - drop.pickupAt);
   drop.attractionTime += attractionDt;
   const float speed = std::min(190.f, 54.f + 420.f * drop.attractionTime);
   const float step = speed * attractionDt;
   if (distance > memoryPickupRadius + step) {
    drop.feet.x += dx * step / distance;
    drop.feet.y += dy * step / distance;
    return false;
   }
   memory += std::min(static_cast<int>(drop.kind), capacity - memory);
   return true;
  });
  if (memory || stars) {
   std::string notice;
   if (stars) {
    repairs.set_memory_stars(repairs.memory_stars() + stars);
    notice = localizedFormat(source_text("Memory star  +{0}"), {std::to_string(stars)});
   }
   if (memory) {
    repairs.set_memory_orbs(repairs.memory_orbs() + memory);
    if (!notice.empty()) notice += "  ·  ";
    notice += localizedFormat(source_text("+{0} memory"), {std::to_string(memory)});
   }
   saveProgress(std::move(notice), 2.2f);
  }
 }
 int enemiesRemaining() {
  const auto* entities = layer("entities");
  if (!entities) return 0;
  return int(std::count_if(entities->objects.begin(), entities->objects.end(), [&](const Object& o) {
   return o.visible && o.combat && !o.encounter && o.combat->health>0 &&
          !room_miniboss(o.combat->kind) && !ghostRetreat(o);
  }));
 }
 void rewardCourtyardClear() {
  if (!courtyardMode() || !dungeonDepth || courtyardClearedDepth == dungeonDepth || enemiesRemaining()) return;
  courtyardClearedDepth = dungeonDepth;
  if (courtyard().herbsReady) return;
  auto next = courtyard();
  next.herbsReady = true;
  commitCourtyard(std::move(next));
 }
 void recordDescent() {
  if (!courtyardMode() || !dungeonDepth) return;
  auto next = courtyard();
  const bool reachedObjective = dungeonDepth >= alpinaTargetDepth && next.alpinaQuest == AlpinaQuest::ReachTenthFloor;
  if (!reachedObjective && dungeonDepth <= next.deepestDescent) return;
  next.deepestDescent = std::max(next.deepestDescent, dungeonDepth);
  if (reachedObjective) next.alpinaQuest = AlpinaQuest::ReturnToAlpina;
  if (commitCourtyard(std::move(next)) && reachedObjective) {
   message = source_text("You’ve reached level ten. You can go back to Alpina.");
   messageTime = 4.f;
  }
 }
 void drinkCourtyardTea() {
  if (!courtyardMode() || !dungeonDepth || !courtyard().hasTea || dungeonHealth >= maxDungeonHealth()) return;
  auto next = courtyard();
  next.hasTea = false;
  if (!commitCourtyard(std::move(next))) return;
  ++dungeonHealth;
  message = source_text("Lemon balm tea: +1 heart.");
  messageTime = 2.f;
 }
 void useProvision(Provision item) {
  if (!courtyardMode() || courtyard().count(item) == 0) return;
  if (item == Provision::Meal && dungeonHealth >= maxDungeonHealth()) {
   message = source_text("Max is at full health.");
   messageTime = 2.f;
   return;
  }
  if (item == Provision::SpeedDrink && speedBoost > 0.f) return;
  auto next = courtyard();
  --next.provisions[static_cast<std::size_t>(item)];
  if (!commitCourtyard(std::move(next))) return;
  if (item == Provision::Meal) {
   dungeonHealth = std::min(maxDungeonHealth(), dungeonHealth + 2);
   message = source_text("The meal restored health.");
  } else {
   speedBoost = speedDrinkSeconds;
   message = source_text("The ginger punch speeds Max up.");
  }
  messageTime = 2.f;
 }
 bool hallArenaContains(SDL_FPoint feet) const {
  if (map.combatArea) {
   return SDL_PointInRectFloat(&feet, &map.combatArea->bounds) ||
       std::any_of(map.combatArea->packs.begin(), map.combatArea->packs.end(),
                   [&](const HallGhostPack& pack) { return SDL_PointInRectFloat(&feet, &pack.bounds); });
  }
  return dungeonDepth && feet.y >= arenaTop && feet.y <= arenaBottom;
 }
 bool arenaContains(SDL_FPoint feet, const Object* actor = nullptr) const {
  if (actor && property(*actor, "hoshi_room_shadow", false)) return inHoshiRoom(feet);
  if (actor && actor->encounter) return SDL_PointInRectFloat(&feet, &*actor->encounter);
  if (!actor && std::any_of(map.encounters.begin(), map.encounters.end(), [&](const auto& entry) {
       return SDL_PointInRectFloat(&feet, &entry.second);
      })) return true;
  return actor && !actor->minibossAreas.empty() ? inMinibossRoom(*actor,feet) : hallArenaContains(feet);
 }
 bool arenaSpaceFree(SDL_FPoint feet, const Object* actor = nullptr) {
  if (!arenaContains(feet,actor) || feet.x < 6.f || feet.x > map.w * map.tile - 6.f) return false;
  const auto* walls = layer("collision");
  return !walls || std::none_of(walls->objects.begin(), walls->objects.end(), [&](const Object& obstacle) {
   return collisionActive(obstacle) && overlap(feet.x-6.f, feet.y-6.f, 12.f, 6.f, obstacle);
  });
 }
 bool pursueInArena(Object& monster, SDL_FPoint feet, float dx, float dy) {
  bool moved = false;
  if (dx != 0.f && arenaSpaceFree({feet.x+dx, feet.y},&monster)) {
   monster.x += dx;
   feet.x += dx;
   if (std::abs(dx)>.01f) monster.patrolReverse = dx<0.f;
   moved = true;
  }
  if (dy != 0.f && arenaSpaceFree({feet.x, feet.y+dy},&monster)) {
   monster.y += dy;
   moved = true;
  }
  return moved;
 }
 void pursueCrawler(Object& monster, SDL_FPoint feet, float dx, float dy, float travel) {
  auto& vertical = monster.combat->crawlerVertical;
  const auto step = [&](bool alongY) {
   const float distance = alongY ? dy : dx;
   if (std::abs(distance) <= .01f) return false;
   const float stride = std::clamp(distance, -travel, travel);
   return pursueInArena(monster, feet, alongY ? 0.f : stride, alongY ? stride : 0.f);
  };
  if (!step(vertical) && step(!vertical)) vertical = !vertical;
 }
 bool playerInArena() const { return arenaContains({x, y}); }
 float playerSpeed() const { return map.speed > 0.f ? map.speed : (map.tile == 16 ? 70.f : 110.f); }
 float walkingSpeed() const {
  const float permanent = playerUpgrade("walking_speed") ? 1.10f : 1.f;
  const float temporary = speedBoost > 0.f ? 1.25f : 1.f;
  return playerSpeed() * permanent * temporary;
 }
 std::string campaignCheckpoint(const std::vector<RestorationSection>& sections) const {
  if (plot("offered_hoshi") && roomRestoredIn("kitchen", sections)) return "from_basement";
  if (roomRestoredIn("kitchen", sections)) return "kitchen";
  return courtyard().power == MansionPower::BothPanels ? "dining" : "start";
 }
 std::string campaignCheckpoint() const { return campaignCheckpoint(restorationOn(courtyardRoom)); }
 void damageInCombat(int damage, const Object* attacker = nullptr) {
  if (dungeonGrace > 0.f || pointLit({x,y}) || (attacker && pointLit(characterFeet(*attacker))) ||
      !arenaContains({x,y},attacker)) return;
  dungeonGrace = dungeonHitGrace;
  dungeonHealth = std::max(0, dungeonHealth - damage);
  if (dungeonHealth == 0) {
   speedBoost = 0.f;
   const bool lostMemory = dungeonDepth && repairs.memory_orbs() > 0;
   if (courtyardMode()) {
    const auto spawn = campaignCheckpoint();
    message = spawn == "from_basement" ? source_text("Max woke up in the operating room.") :
              spawn == "kitchen" ? source_text("Max woke up in the kitchen.") :
              spawn == "dining" ? source_text("Max woke up in the dining room.") : source_text("Max woke up by the library.");
    if (lostMemory) {
     message = localizedFormat(source_text("{0} All memory orbs were lost."), {localized(message)});
     repairs.set_memory_orbs(0);
     saveProgress(message, 0.f);
    }
    stairTransition = StairTransition{groundRoom, spawn};
   } else if (map.combatArea) {
    message = source_text("Max woke up in the courtyard.");
    messageTime = 0.f;
    stairTransition = StairTransition{map.name, map.combatArea->retreatSpawn};
   } else {
    std::string notice = source_text("Max woke up in the foyer.");
    if (repairs.memory_orbs() > 0) notice = localizedFormat(source_text("{0} All memory orbs were lost."), {localized(notice)});
    repairs.set_memory_orbs(0);
    saveProgress(std::move(notice), 0.f);
    stairTransition = StairTransition{groundRoom, "from_basement"};
   }
   stairTransition->defeated = true;
   strikeTime = -1.f;
   dir = 1;
   playerLightDirection = {0, -1};
  }
 }
 bool steerToward(Object& monster, SDL_FPoint feet, SDL_FPoint target, float travel) {
  const float dx = target.x - feet.x, dy = target.y - feet.y;
  const float distance = std::hypot(dx, dy);
  if (distance <= .01f || travel <= 0.f) return false;
  const float heading = std::atan2(dy, dx);
  const float step = std::min(distance, travel);
  const float probe = std::min(distance, std::max(step, 8.f));
  for (const float turn : {0.f, .72f, -.72f, 1.30f, -1.30f}) {
   const float ax = std::cos(heading + turn), ay = std::sin(heading + turn);
   const SDL_FPoint waypoint{feet.x + ax * probe, feet.y + ay * probe};
   const SDL_FPoint next{feet.x + ax * step, feet.y + ay * step};
   if (!arenaSpaceFree(waypoint,&monster) || !arenaSpaceFree(next,&monster) || !clearCombatPath(feet, waypoint, true)) continue;
   monster.x += ax * step;
   monster.y += ay * step;
   if (std::abs(ax) > .01f) monster.patrolReverse = ax < 0.f;
   return true;
  }
  return false;
 }
 void updateSpider(Object& spider, SDL_FPoint feet, float distance, const EnemyProfile& enemy, float dt) {
  const auto facing = strikeDirections[dir];
  const float dx = feet.x - x, dy = feet.y - y;
  const float front = dx * facing.x + dy * facing.y;
  const bool behind = front < -.67f * distance;
  if (behind && distance <= enemy.attackStartRange && clearCombatPath({x, y}, feet, true)) {
   beginEnemyAttack(spider, feet, distance, enemy);
   return;
  }
  const auto travel = playerSpeed() * enemy.playerSpeedRatio * dt;
  const SDL_FPoint rear{ x - facing.x * 18.f, y - facing.y * 18.f };
  if (behind || distance < .01f) {
   steerToward(spider, feet, rear, travel);
   return;
  }
  const float angle = std::atan2(dx * -facing.y + dy * facing.x, -front);
  const float turn = std::clamp(angle, -.85f, .85f);
  const float orbit = std::clamp(distance, 30.f, 46.f) / distance;
  for (const float step : {turn, -turn}) {
   const float c = std::cos(step), s = std::sin(step);
   const SDL_FPoint side{x + (dx*c - dy*s)*orbit, y + (dx*s + dy*c)*orbit};
   if (arenaSpaceFree(side) && steerToward(spider, feet, side, travel)) return;
  }
  steerToward(spider, feet, rear, travel);
 }
 void updateSerpent(Object& serpent, SDL_FPoint feet, float dx, float dy, float distance,
                    const EnemyProfile& enemy, float dt) {
  auto& combat = *serpent.combat;
  if (combat.serpentPose != SerpentPose::Crawl && distance > serpentLeaveTiles * map.tile)
   combat.serpentPose = SerpentPose::Lower;
  switch (combat.serpentPose) {
   case SerpentPose::Crawl: {
    if (!playerInArena() || !combat.alerted) return;
    const auto reach = serpentDeployTiles * map.tile;
    const bool clear = clearCombatPath(feet, {x,y}, true);
    if (distance <= reach + .01f && clear) {
     combat.serpentPose = SerpentPose::Rise;
     return;
    }
    const auto stride = playerSpeed() * enemy.playerSpeedRatio * dt;
    steerToward(serpent, feet, {x,y}, clear ? std::min(stride, distance - reach) : stride);
    return;
   }
   case SerpentPose::Rise:
    combat.serpentRise = std::min(1.f, combat.serpentRise + dt / enemy.windup);
    if (combat.serpentRise >= 1.f) {
     combat.serpentPose = SerpentPose::Shoot;
     combat.attackTime = serpentFirstShotDelay;
    }
    return;
   case SerpentPose::Shoot:
    if (std::abs(dx) > .01f) serpent.patrolReverse = dx < 0.f;
    if (combat.attackTime <= 0.f && playerInArena() && clearCombatPath(feet, {x,y}, true)) {
     const float speed = serpentShotSpeedTiles * map.tile;
     const SDL_FPoint velocity = distance > .01f ? SDL_FPoint{dx * speed / distance, dy * speed / distance} :
                                                  SDL_FPoint{serpent.patrolReverse ? -speed : speed, 0.f};
     enemyShots.push_back({feet, velocity, serpentLeaveTiles / serpentShotSpeedTiles + .3f, enemyDamage(combat)});
     combat.attackTime = enemy.recovery;
    }
    return;
   case SerpentPose::Lower:
    combat.serpentRise = std::max(0.f, combat.serpentRise - dt / enemy.windup);
    if (combat.serpentRise <= 0.f) combat.serpentPose = SerpentPose::Crawl;
    return;
  }
 }
 void updateEnemyShots(float dt) {
  std::erase_if(enemyShots, [&](EnemyShot& shot) {
   if (stairTransition) return true;
   const float step = std::min(dt, shot.lifetime);
   const SDL_FPoint next{shot.point.x + shot.velocity.x * step, shot.point.y + shot.velocity.y * step};
   const auto nearest = nearestOnSegment(shot.point, next, {x, y});
   if (std::hypot(x - nearest.x, y - nearest.y) <= 6.f && clearCombatPath(shot.point, nearest, true)) {
    damageInCombat(shot.damage);
    return true;
   }
   if (next.x < 0.f || next.y < 0.f || next.x >= map.w * map.tile || next.y >= map.h * map.tile ||
       !clearCombatPath(shot.point, next, true)) return true;
   shot.point = next;
   shot.lifetime -= step;
   return shot.lifetime <= 0.f;
  });
 }
 void updateBat(Object& bat, SDL_FPoint feet, float distance, const EnemyProfile& enemy, float dt) {
  auto& combat = *bat.combat;
  if (!combat.batHome) combat.batHome = feet;
  const auto toward = unitDirection(feet, {x,y}, {bat.patrolReverse ? -1.f : 1.f,0.f});
  const auto fly = [&](SDL_FPoint direction, float travel) {
   bat.x += std::clamp(feet.x + direction.x * travel, 0.f, float(map.w * map.tile)) - feet.x;
   bat.y += std::clamp(feet.y + direction.y * travel, 0.f, float(map.h * map.tile)) - feet.y;
   if (std::abs(direction.x) > .01f) bat.patrolReverse = direction.x < 0.f;
  };
  if (combat.phase == AttackPhase::Bounce) {
   const float progress = 1.f - std::pow(combat.attackTime / batBounceTime, 2.f);
   bat.x += std::lerp(combat.attackOrigin.x, combat.attackTarget.x, progress) - feet.x;
   bat.y += std::lerp(combat.attackOrigin.y, combat.attackTarget.y, progress) - feet.y;
   if (combat.attackTime <= 0.f) {
    combat.phase = AttackPhase::SlowFlight;
    combat.attackTime = batSlowTime;
   }
   return;
  }
  if (combat.attackTime > 0.f) {
   if (combat.phase == AttackPhase::SlowFlight && playerInArena()) fly(toward, std::min(distance,batSlowSpeed*dt));
   return;
  }
  combat.phase = AttackPhase::Ready;
  if (playerInArena() && distance <= 5.f * map.tile) combat.alerted = true;
  if (combat.alerted) {
   combat.batLostTime = !playerInArena() || distance > 8.f * map.tile ? combat.batLostTime + dt : 0.f;
   if (combat.batLostTime >= 1.f) combat.alerted = false;
  }
  if (!combat.alerted) {
   const auto home = *combat.batHome;
   fly(unitDirection(feet,home), std::min(std::hypot(home.x-feet.x,home.y-feet.y),enemy.pursuitSpeed*dt));
   return;
  }
  if (!playerInArena()) return;
  fly(toward, std::min(std::max(0.f,distance-enemy.attackRadius), enemy.pursuitSpeed*dt));
  const auto contact = characterFeet(bat);
  if (std::hypot(contact.x-x,contact.y-y) > enemy.attackRadius+.01f) return;
  damageInCombat(enemyDamage(combat),&bat);
  combat.phase = AttackPhase::Bounce;
  combat.attackTime = batBounceTime;
  combat.attackOrigin = contact;
  combat.attackTarget = {std::clamp(contact.x-toward.x*batBounceDistance,0.f,float(map.w*map.tile)),
                         std::clamp(contact.y-toward.y*batBounceDistance,0.f,float(map.h*map.tile))};
 }
 void turnAntler(Object& monster, SDL_FPoint feet, float dt) {
  auto& facing = monster.combat->facing;
  const auto target = unitDirection(feet,{x,y},facing);
  const float heading = std::atan2(facing.y,facing.x);
  const float turn = std::atan2(facing.x*target.y-facing.y*target.x,dot(facing,target));
  const float angle = heading + std::clamp(turn,-2.8f*dt,2.8f*dt);
  facing = {std::cos(angle),std::sin(angle)};
  if (std::abs(facing.x) > .01f) monster.patrolReverse = facing.x < 0.f;
 }
 void aimSleeves(Object& monster, SDL_FPoint feet, const EnemyProfile& enemy) {
  auto& combat = *monster.combat;
  combat.attackTarget = feet;
  const auto direction = unitDirection(feet,{x,y},combat.facing);
  for (float step = 1.f; step <= enemy.attackStartRange + 12.f; ++step) {
   const SDL_FPoint point{feet.x + step*direction.x, feet.y + step*direction.y};
   if (!arenaContains(point,&monster) || !clearCombatPath(feet,point,true)) break;
   combat.attackTarget = point;
  }
  if (std::abs(direction.x) > .01f) monster.patrolReverse = direction.x < 0.f;
 }
 void sidestepBraid(Object& monster, SDL_FPoint feet) {
  auto& combat = *monster.combat;
  const auto toward = unitDirection(feet,{x,y},combat.facing);
  for (const float side : {1.f,-1.f}) {
   const SDL_FPoint point{feet.x - toward.y * 19.f * side, feet.y + toward.x * 19.f * side};
   if (!arenaSpaceFree(point,&monster) || !clearCombatPath(feet,point,true)) continue;
   combat.attackTarget = point;
   combat.attackTime = braidSidestepTime;
   combat.phase = AttackPhase::Sidestep;
   return;
  }
  combat.phase = AttackPhase::Ready;
 }
 void beginEnemyAttack(Object& monster, SDL_FPoint feet, float distance, const EnemyProfile& enemy) {
  auto& combat = *monster.combat;
  combat.phase = AttackPhase::Windup;
  combat.attackTime = enemy.windup;
  if (std::abs(x - feet.x) > .01f) monster.patrolReverse = x < feet.x;
  if (combat.kind == EnemyKind::Wisp) combat.attackTarget = {x, y};
  if (frontalSweep(combat.kind)) combat.facing = unitDirection(feet,{x,y},combat.facing);
  if (combat.kind == EnemyKind::Sleeves) aimSleeves(monster,feet,enemy);
  if (enemy.lunge.distance > 0.f) {
   combat.attackOrigin = feet;
   combat.attackTarget = feet;
   const SDL_FPoint direction = distance > .01f ? SDL_FPoint{(x-feet.x)/distance, (y-feet.y)/distance} :
                                                    SDL_FPoint{monster.patrolReverse ? -1.f : 1.f, 0.f};
   for (float step = 1.f; step <= enemy.lunge.distance; ++step) {
    const SDL_FPoint point{feet.x + step*direction.x, feet.y + step*direction.y};
    if (!arenaSpaceFree(point,&monster) || (!charges(combat.kind) && !clearCombatPath(feet, point, true))) break;
    combat.attackTarget = point;
   }
  }
 }
 void advanceCharge(Object& monster, SDL_FPoint feet, const EnemyProfile& enemy) {
  auto& combat = *monster.combat;
  const float progress = 1.f - combat.attackTime / enemy.lunge.duration;
  const SDL_FPoint dash{combat.attackTarget.x - combat.attackOrigin.x,
                        combat.attackTarget.y - combat.attackOrigin.y};
  const SDL_FPoint next{combat.attackOrigin.x + dash.x*progress, combat.attackOrigin.y + dash.y*progress};
  const float dx = next.x - feet.x, dy = next.y - feet.y;
  monster.x += dx;
  monster.y += dy;
  // Check the swept segment so a slow frame can't skip a player in the charge path.
  const auto nearest = nearestOnSegment(feet, next, {x, y});
  if (std::hypot(x-nearest.x, y-nearest.y) <= enemy.attackRadius && clearCombatPath(nearest))
   damageInCombat(enemyDamage(combat),&monster);
  if (combat.attackTime <= 0.f) {
   combat.phase = AttackPhase::Recover;
   combat.attackTime = enemy.recovery;
  }
 }
 void fleeHallGhost(Object& ghost, SDL_FPoint away, float distance, float dt, float speed, float escapeTiles) {
  const float escapeRange = escapeTiles * map.tile;
  if (distance > escapeRange) {
   ghost.visible = false;
   return;
  }
  SDL_FPoint direction = distance > 0.f ? SDL_FPoint{away.x / distance, away.y / distance} :
      SDL_FPoint{ghost.patrolReverse ? -1.f : 1.f, 0.f};
  if (ghost.combat->kind == EnemyKind::Crawler) {
   if (std::abs(direction.x) >= std::abs(direction.y)) direction = {std::copysign(1.f, direction.x), 0.f};
   else direction = {0.f, std::copysign(1.f, direction.y)};
  }
  const float travel = speed * map.tile * dt;
  ghost.x += direction.x * travel;
  ghost.y += direction.y * travel;
  if (direction.x != 0.f) ghost.patrolReverse = direction.x < 0.f;
  if (std::hypot(away.x + direction.x * travel, away.y + direction.y * travel) > escapeRange) ghost.visible = false;
 }
 void updateCombat(float dt) {
  if (!combatMap() || stairTransition || dt<=0.f) return;
  dungeonGrace = std::max(0.f, dungeonGrace-dt);
  updateEnemyShots(dt);
  if (stairTransition) return;
  auto* entities = layer("entities");
  if (!entities) return;
  for (auto& monster : entities->objects) {
   if (!objectActive(monster) || !monster.combat) continue;
   auto& combat = *monster.combat;
   const auto feet = characterFeet(monster);
   const float dx = x-feet.x, dy = y-feet.y;
   const float distance = std::hypot(dx,dy);
   if (combat.health == 0) {
    if (monster.encounter && !arenaContains({x,y}, &monster) && distance > 9.f * map.tile &&
        idleTime - combat.hitTime > combat.duration() && !pointLit(monster.encounterHome)) {
     monster.x += monster.encounterHome.x - feet.x;
     monster.y += monster.encounterHome.y - feet.y;
     combat = MonsterCombat{combat.maxHealth, combat.maxHealth, combat.kind, combat.tier};
    }
    continue;
   }
   if (pointLit(feet) || combat.lightFade >= 0.f) {
    combat.phase = AttackPhase::Ready;
    combat.alerted = false;
    if (combat.lightFade >= 0.f || distance <= 5.f * map.tile) {
     combat.lightFade = std::max(0.f, combat.lightFade) + dt;
     if (combat.lightFade >= lightFadeTime) monster.visible = false;
    }
    continue;
   }
   if (pointLit({x,y})) {
    combat.phase = AttackPhase::Ready;
    combat.alerted = false;
    continue;
   }
   if (const auto* retreat = ghostRetreat(monster)) {
    if (combat.phase == AttackPhase::Flee ||
        (distance <= retreat->approachTiles * map.tile && clearCombatPath({x, y}, feet, true))) {
     combat.phase = AttackPhase::Flee;
     combat.alerted = true;
     fleeHallGhost(monster, {-dx, -dy}, distance, dt, retreat->speedTiles, retreat->escapeTiles);
    }
    continue;
   }
   if (combat.hitTime>=0.f && combat.phase==AttackPhase::Recover) continue;
   const auto& enemy = enemy_profile(combat.kind);
   combat.attackTime = std::max(0.f, combat.attackTime - dt);
   const bool unique = room_miniboss(combat.kind);
   if (unique && (!combat.alerted || !inMinibossRoom(monster,{x,y}))) {
    if (combat.phase == AttackPhase::Windup || combat.phase == AttackPhase::FollowUp || combat.phase == AttackPhase::Sidestep) {
     combat.phase = AttackPhase::Recover;
     combat.attackTime = enemy.recovery;
    }
    continue;
   }
   if (combat.kind == EnemyKind::Bat) {
    updateBat(monster,feet,distance,enemy,dt);
    if (stairTransition) return;
    continue;
   }
   switch (combat.phase) {
    case AttackPhase::Flee:
     fleeHallGhost(monster, {-dx, -dy}, distance, dt, enemy.fleeSpeedTiles, hallGhostEscapeTiles);
     continue;
    case AttackPhase::Charge:
     advanceCharge(monster, feet, enemy);
     if (stairTransition) return;
     continue;
    case AttackPhase::Windup:
    case AttackPhase::FollowUp: {
     if (combat.attackTime > 0.f) continue;
     if (enemy.lunge.distance > 0.f) {
      combat.phase = AttackPhase::Charge;
      combat.attackTime = enemy.lunge.duration;
      continue;
     }
     auto center = combat.kind == EnemyKind::Wisp ? combat.attackTarget : feet;
     if (combat.kind == EnemyKind::Sleeves) center = nearestOnSegment(feet,combat.attackTarget,{x,y});
     const bool followUp = combat.phase == AttackPhase::FollowUp;
     const float radius = followUp && combat.kind == EnemyKind::TwoHeaded ? followUpRadius : enemy.attackRadius;
     const bool inCone = !frontalSweep(combat.kind) || distance <= .01f ||
         dot(combat.facing,unitDirection(feet,{x,y})) >= sweepCone(combat.kind);
     if (std::hypot(x-center.x, y-center.y) <= radius && inCone && clearCombatPath({x,y},center,unique))
      damageInCombat(enemyDamage(combat),&monster);
     if (stairTransition) return;
     const bool sleevesRepeat = combat.kind == EnemyKind::Sleeves && !followUp && combat.health <= combat.maxHealth/2;
     const bool repeat = (combat.kind == EnemyKind::TwoHeaded && !followUp) || sleevesRepeat;
     if (sleevesRepeat) aimSleeves(monster,feet,enemy);
     combat.phase = repeat ? AttackPhase::FollowUp : AttackPhase::Recover;
     combat.attackTime = sleevesRepeat ? sleevesFollowUpWindup : repeat ? followUpWindup : enemy.recovery;
     continue;
    }
    case AttackPhase::Recover:
     if (combat.attackTime > 0.f) continue;
     if (combat.kind == EnemyKind::Lurker) {
      combat.phase = AttackPhase::Return;
      continue;
     }
     if (combat.kind == EnemyKind::Braid && combat.health <= 2) {
      sidestepBraid(monster,feet);
      continue;
     }
     [[fallthrough]];
    case AttackPhase::Spawn:
     if (combat.attackTime > 0.f) continue;
     combat.phase = AttackPhase::Ready;
     break;
    case AttackPhase::Return: {
     const float backX = combat.attackOrigin.x - feet.x, backY = combat.attackOrigin.y - feet.y;
     const float wayBack = std::hypot(backX, backY);
     if (wayBack > .01f) {
      const float step = std::min(enemy.pursuitSpeed * dt, wayBack) / wayBack;
      if (pursueInArena(monster, feet, backX * step, backY * step)) continue;
     }
     combat.phase = AttackPhase::Ready;
     combat.alerted = false;
     continue;
    }
    case AttackPhase::Ready:
     break;
    case AttackPhase::Sidestep:
     if (combat.attackTime > 0.f && steerToward(monster,feet,combat.attackTarget,55.f*dt)) continue;
     combat.phase = AttackPhase::Ready;
     continue;
    case AttackPhase::Bounce:
    case AttackPhase::SlowFlight:
     continue;
   }
   if (!arenaContains({x,y},&monster) && combat.kind != EnemyKind::Serpent) continue;
   const bool seesPlayer = clearCombatPath({x, y}, feet, unique || combat.kind == EnemyKind::Lurker || combat.kind == EnemyKind::Spider);
   if (!combat.alerted && playerInArena() && distance < enemy.sightRange && seesPlayer) {
    combat.alerted = true;
    combat.crawlerVertical = std::abs(dy) > std::abs(dx);
   }
   if (!combat.alerted) continue;
   if (combat.kind == EnemyKind::Antler) turnAntler(monster,feet,dt);
   if (combat.kind == EnemyKind::Serpent) {
    updateSerpent(monster, feet, dx, dy, distance, enemy, dt);
   } else if (combat.kind == EnemyKind::Spider) {
    updateSpider(monster, feet, distance, enemy, dt);
   } else if (combat.kind == EnemyKind::Wisp && distance < wispRetreatRange && distance > .01f && seesPlayer) {
    const float step = std::min(enemy.pursuitSpeed * dt, wispRetreatRange - distance);
    pursueInArena(monster, feet, -dx*step/distance, -dy*step/distance);
   } else if (distance <= enemy.attackStartRange && seesPlayer &&
              (combat.kind != EnemyKind::Antler || dot(combat.facing,unitDirection(feet,{x,y},combat.facing)) >= .6f)) {
    beginEnemyAttack(monster, feet, distance, enemy);
   } else if (combat.kind == EnemyKind::Crawler) {
    pursueCrawler(monster, feet, dx, dy, enemy.pursuitSpeed * dt);
   } else if (unique || combat.kind == EnemyKind::Blob || combat.kind == EnemyKind::Antler) {
    steerToward(monster,feet,{x,y},enemy.pursuitSpeed*dt);
   } else if (combat.kind != EnemyKind::Lurker && distance > .01f) {
    const float step = std::min(enemy.pursuitSpeed * dt, distance);
    pursueInArena(monster, feet, dx*step/distance, dy*step/distance);
   }
  }
 }
 MonsterReaction monsterReaction(const MonsterCombat& combat) const {
  const float elapsed=idleTime-combat.hitTime;
  if(elapsed<0.07f)return Contact;
  if(elapsed<0.16f)return Recoil;
  if(combat.health>0)return Settle;
  return dungeonDepth || elapsed<1.78f ? Down : Rising;
 }
 int strikeFrame() const {
  if(strikeTime<0.f)return -1;
  return int(std::upper_bound(strikeFrameEnds.begin(),strikeFrameEnds.end(),strikeTime)-strikeFrameEnds.begin());
 }
 Vignette targetVignette() {
  if (campaignWingDark({x, y})) return heavyVignette;
  if (dungeonDepth) return heavyVignette;
  if (pointLit({x,y})) return {.35f, 0.f};
  const auto* atmosphere = layer("atmosphere");
  if (!atmosphere || !atmosphere->visible) return mediumVignette;
  const SDL_FPoint feet{x, y};
  for (const auto& zone : atmosphere->objects) {
   const SDL_FRect bounds{zone.x, zone.y, zone.w, zone.h};
   if (zone.visible && zone.type == "vignette" && SDL_PointInRectFloat(&feet, &bounds) &&
       property(zone, "level", std::string()) == "weak") return weakVignette;
  }
  return mediumVignette;
 }
 float targetGhostVignette() {
  const auto* entities = layer("entities");
  if (!entities) return 0.f;
  float strength = 0.f;
  for (const auto& actor : entities->objects) {
   if (!actor.visible || !actor.flight) continue;
   if (actor.flight->elapsed >= 0.f) return 1.f;
   const auto feet = characterFeet(actor);
   const float near = actor.flight->rangeTiles * map.tile;
   const float far = near + ghostVignetteApproachTiles * map.tile;
   const float distance = std::hypot(feet.x - x, feet.y - y);
   if (distance >= far || !fleeingCharacterInSight(actor, feet)) continue;
   const float t = 1.f - proximityOpacity(distance, near, far);
   strength = std::max(strength, t*t*(3.f - 2.f*t));
  }
  return strength;
 }
 void updateVignette(float dt) {
  const auto target = targetVignette();
  const float elapsed = std::max(dt, 0.f);
  const float rate = target.opacity > vignette.opacity ? 8.f : 5.f;
  const float blend = -std::expm1(-rate * elapsed);
  vignette.opacity = std::lerp(vignette.opacity, target.opacity, blend);
  vignette.pulseAmplitude = std::lerp(vignette.pulseAmplitude, target.pulseAmplitude, blend);
  const float ghostTarget = targetGhostVignette();
  const float ghostRate = ghostTarget > ghostVignetteStrength ? 13.f : 6.f;
  ghostVignetteStrength = std::lerp(ghostVignetteStrength, ghostTarget, -std::expm1(-ghostRate * elapsed));
  if (elapsed > 0.f && std::abs(ghostVignetteStrength - ghostTarget) < 1.f / 255.f)
   ghostVignetteStrength = ghostTarget;
  const float pressure = darknessChase ? darknessPressure() : 0.f;
  const float chaseTarget = darknessChase ? .08f + pressure * .43f + darknessBeat() * (.04f + pressure * .19f) : 0.f;
  darknessVignetteStrength = std::lerp(darknessVignetteStrength, chaseTarget,
                                       -std::expm1(-(darknessChase ? 19.f : 7.f) * elapsed));
 }
 float vignetteOpacityAt(float seconds) const {
  const float phase = seconds * (2.f * std::numbers::pi_v<float> / vignettePulsePeriod);
  return vignette.opacity + vignette.pulseAmplitude * std::sin(phase);
 }
 float vignetteDamageOpacity(float baseOpacity) const {
  const float healthFraction = std::clamp(float(dungeonHealth) / maxDungeonHealth(), 0.f, 1.f);
  return baseOpacity * (1.f - healthFraction);
 }
 void drawVignette(SDL_Renderer* renderer) {
  auto* texture = assets.texture("VFX/vignette.png");
  if (!texture) return;
  const float baseOpacity = vignetteOpacityAt(idleTime);
  Uint8 previousAlpha = 255;
  SDL_GetTextureAlphaMod(texture, &previousAlpha);
  const SDL_FRect frame{0, 0, float(canvasW), float(canvasH)};
  const auto drawPass = [&](float opacity) {
   const auto alpha = Uint8(std::lround(std::clamp(opacity, 0.f, 1.f) * 255.f));
   if (alpha == 0) return;
   SDL_SetTextureAlphaMod(texture, alpha);
   SDL_RenderTexture(renderer, texture, nullptr, &frame);
  };
  drawPass(baseOpacity);
  // An identical pass doubles optical density without clipping the original alpha.
  drawPass(vignetteDamageOpacity(baseOpacity));
  drawPass(baseOpacity * ghostVignetteStrength);
  drawPass(darknessVignetteStrength);
  SDL_SetTextureAlphaMod(texture, previousAlpha);
 }
 float playerLightRadius() const {
  const float phase = idleTime * (2.f * std::numbers::pi_v<float> / playerLightPulsePeriod);
  return std::round((playerLightRadiusTiles + playerLightPulseTiles * std::sin(phase)) * map.tile * scale);
 }
 SDL_FPoint playerLightCenter() {
  const auto position = screen(x, y + playerStairOffset().value_or(0.f) - .8f * map.tile, 0.f, 0.f);
  return {position.x, position.y};
 }
 SDL_FPoint equipmentAnchor(std::size_t slot, float px, float py) const {
  const float unit = map.tile == 32 ? 2.f : 1.f;
  if (slot == Inventory::head) return {px, py - 27.f * unit};
  const float side = dir == 1 || dir == 2 ? -1.f : 1.f;
  return {px + side * 6.f * unit, py - 13.f * unit};
 }
 void drawPlayerLight(SDL_Renderer* renderer) {
  if (!playerLightMask) {
   playerLightMask.reset(createPlayerLightMask(renderer));
   if (!playerLightMask) {
    SDL_LogWarn(SDL_LOG_CATEGORY_RENDER, "Cannot create neutral light: %s", SDL_GetError());
    lighting = false;
    return;
   }
  }
  const float radius = playerLightRadius();
  const auto center = playerLightCenter();
  const SDL_FRect mask{center.x - radius, center.y - radius, 2.f * radius, 2.f * radius};
  const float width = float(canvasW), height = float(canvasH);
  const float left = std::clamp(mask.x, 0.f, width);
  const float right = std::clamp(mask.x + mask.w, 0.f, width);
  const float top = std::clamp(mask.y, 0.f, height);
  const float bottom = std::clamp(mask.y + mask.h, 0.f, height);
  const SDL_FRect outside[]{
      {0.f, 0.f, width, top}, {0.f, bottom, width, height - bottom},
      {0.f, top, left, bottom - top}, {right, top, width - right, bottom - top}};
  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderFillRects(renderer, outside, 4);
  SDL_RenderTexture(renderer, playerLightMask.get(), nullptr, &mask);
  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
 }
 float mapLightBrightness(const Object& light) const {
  if (!property(light, "enabled", true) || !objectActive(light) || campaignWingDark({light.x, light.y})) return 0.f;
  if (light.props.contains("lit_section") &&
      !courtyard().litSections.contains(property(light, "lit_section", std::string()))) return 0.f;
  if (light.repair == RepairProp::KitchenFloor && repairs.next(light.repair)) return 0.f;
  if (light.repair == RepairProp::Window && repairs.frame(light.repair) < 33) return 0.f;
  return light.repair == RepairProp::Lantern ? repairs.lantern_light() : 1.f;
 }
 unsigned mapLightColor(const Object& light) const {
  const auto color = property(light, "color", std::string("#ffffff"));
  try { return std::stoul(color.substr(1), nullptr, 16); } catch (...) { return 0xffffff; }
 }
 void cacheWallLightReceivers() {
  wallLightReceivers.clear();
  const auto* walls = layer("walls");
  const auto* floor = layer("floor");
  const auto* overhead = layer("overhead");
  const auto hasTile = [&](const Layer& layer, int x, int y) {
   return x >= 0 && x < map.w && y >= 0 && y < map.h &&
          size_t(y * map.w + x) < layer.data.size() && layer.data[y * map.w + x] != 0;
  };
  const auto wall = [&](int x, int y) { return walls->visible && hasTile(*walls, x, y); };
  const auto open = [&](int x, int y) { return !wall(x, y) && hasTile(*floor, x, y); };
  const float tile = float(map.tile);
  for (int row = 0; row < map.h; ++row) for (int col = 0; col < map.w; ++col) {
   const float left = col * tile, top = row * tile;
   const SDL_FRect face{left, top, tile, tile};
   if (!wall(col, row)) {
    if (overhead->visible && hasTile(*overhead, col, row) && open(col, row + 1))
     wallLightReceivers.push_back({face, {left, top + tile + 1.f, tile, 1.f}, WallSide::South, .86f, .60f});
    continue;
   }
   const bool west = open(col - 1, row), east = open(col + 1, row);
   const bool horizontal = wall(col - 1, row) || wall(col + 1, row);
   int below = row + 1;
   while (below <= row + wallLightCourses && wall(col, below)) ++below;
   if (below <= row + wallLightCourses && open(col, below) && (horizontal || (!west && !east))) {
    const float near = .96f - .11f * (below - row - 1);
    wallLightReceivers.push_back({face, {left, below * tile + 1.f, tile, 1.f}, WallSide::South, near, near - .11f});
   } else {
    const float width = west && east ? tile / 2.f : tile;
    if (west) wallLightReceivers.push_back({{left, top, width, tile}, {left - 2.f, top, 1.f, tile},
                                          WallSide::West, .80f, .54f});
    if (east) wallLightReceivers.push_back({{left + tile - width, top, width, tile}, {left + tile + 1.f, top, 1.f, tile},
                                          WallSide::East, .80f, .54f});
   }
   if (open(col, row - 1))
    wallLightReceivers.push_back({face, {left, top - 2.f, tile, 1.f}, WallSide::North, .80f, .40f});
  }
 }
 bool drawRgbLighting(SDL_Renderer* renderer) {
  const int padding = (wallLightCourses * map.tile + 3) * scale;
  sceneLighting.clear(padding);
  const SDL_FRect viewport{0.f, 0.f, float(canvasW), float(canvasH)};
  const auto toScreen = [&](SDL_FRect rect) { return screen(rect.x, rect.y, rect.w, rect.h); };
  const auto addReceiver = [&](const WallLightReceiver& receiver) {
   const auto face = toScreen(receiver.surface);
   if (SDL_HasRectIntersectionFloat(&face, &viewport))
    sceneLighting.add_wall_receiver({face, toScreen(receiver.floorSample), receiver.roomSide,
                                     receiver.nearEdge, receiver.farEdge});
  };
  for (const auto& receiver : wallLightReceivers) addReceiver(receiver);
  for (const auto& wall : layer("collision")->objects) {
   if ((wall.type == "wall" || wall.name == "Стена или пустота") && collisionActive(wall))
    sceneLighting.add_occluder(screen(wall.x, wall.y, wall.w, wall.h));
  }
  for (const auto& door : layer("entities")->objects) {
   if (door.type != "door" || !objectActive(door) || doorOpen(door)) continue;
   const SDL_FRect face{door.x, door.y, door.w, door.h};
   sceneLighting.add_occluder(toScreen(face));
   if (property(door, "hidden_fixture", false)) continue;
   if (face.w >= face.h) {
    addReceiver({face, {face.x, face.y + face.h + 1.f, face.w, 1.f}, WallSide::South, .90f, .65f});
    addReceiver({face, {face.x, face.y - 2.f, face.w, 1.f}, WallSide::North, .70f, .30f});
   } else {
    addReceiver({face, {face.x - 2.f, face.y, 1.f, face.h}, WallSide::West, .85f, .45f});
    addReceiver({face, {face.x + face.w + 1.f, face.y, 1.f, face.h}, WallSide::East, .85f, .45f});
   }
  }

  const auto feet = screen(x, y - .5f * map.footH, 0.f, 0.f);
  const float flicker = .98f + .014f * std::sin(idleTime * 5.3f) + .008f * std::sin(idleTime * 9.7f);
  const auto addPlayerLight = [&](LightShape shape, SDL_FPoint center) {
   const float radius = player_light_zones(shape).farRadius * map.tile * scale;
   sceneLighting.add_light({center, {feet.x, feet.y}, {radius, radius},
                            {1.f, .84f, .68f, flicker}, 1.5f * scale, shape, playerLightDirection});
  };
  const auto& inventory = repairs.inventory();
  if (inventory.item(Inventory::head) == InventoryItem::None && inventory.item(Inventory::hand) == InventoryItem::None)
   addPlayerLight(LightShape::Ordinary, playerLightCenter());
  const float playerY = y + playerStairOffset().value_or(0.f);
  for (const auto slot : {Inventory::head, Inventory::hand}) {
   const auto item = inventory.item(slot);
   if (item == InventoryItem::None) continue;
   const auto anchor = equipmentAnchor(slot, x, playerY);
   const auto position = screen(anchor.x, anchor.y, 0.f, 0.f);
   addPlayerLight(item == InventoryItem::Lamp ? LightShape::Lamp : LightShape::Flashlight,
                  {position.x, position.y});
  }

  const auto* lights = layer("lights");
  if (lights->visible) for (const auto& source : lights->objects) {
   const float brightness = mapLightBrightness(source);
   if (brightness <= 0.f) continue;
   const float range = property(source, "radius", 100.f) * scale;
   const bool window = property(source, "window_beam", false);
   const auto position = screen(source.x, source.y, 0.f, 0.f);
   const auto shadowOrigin = screen(source.x, property(source, "shadow_origin_y", source.y), 0.f, 0.f);
   const SDL_FPoint lightCenter{position.x, position.y + (window ? range * .36f : 0.f)};
   const float rangeY = property(source, "radius_y", range / scale * (window ? 1.f : .85f)) * scale;
   if (lightCenter.x + range <= -padding || lightCenter.x - range >= canvasW + padding ||
       lightCenter.y + rangeY <= -padding || lightCenter.y - rangeY >= canvasH + padding) continue;
   const unsigned color = mapLightColor(source);
   const float strength = std::clamp(.36f * property(source, "intensity", .5f) * brightness, 0.f, 1.f);
   sceneLighting.add_light({lightCenter, {shadowOrigin.x, shadowOrigin.y}, {range, rangeY},
                            {float((color >> 16) & 255) / 255.f, float((color >> 8) & 255) / 255.f,
                             float(color & 255) / 255.f, strength},
                            (window ? 4.f : 2.5f) * scale, window ? LightShape::Window : LightShape::Radial});
  }
  return sceneLighting.apply(renderer, canvasW, canvasH);
 }
 bool horizontalStair(const Object& stair) const {
  return property(stair, "axis", std::string()) == "x";
 }
 std::optional<StairFlight> stairFlight(const Object* stair) const {
  if (!stair || !stair->props.contains("stair_steps")) return std::nullopt;
  return StairFlight{property(*stair, "stair_steps", 0), property(*stair, "stair_step_height", 0),
                     property(*stair, "stair_landing", 0.f), stair->w};
 }
 const Object* stairAt(float margin) {
  const auto* stairs = layer("triggers");
  if (!stairs || !stairs->visible) return nullptr;
  for (const auto& stair : stairs->objects) {
   if (!stair.visible || stair.type != "stairs") continue;
   const bool horizontal = horizontalStair(stair);
   const float marginX = horizontal ? margin : 0.f, marginY = horizontal ? 0.f : margin;
   if (x >= stair.x-marginX && x < stair.x+stair.w+marginX &&
       y >= stair.y-marginY && y <= stair.y+stair.h+marginY) return &stair;
  }
  return nullptr;
 }
 float stairSurfaceOffset(const Object& stair, const StairFlight& flight) const {
  return flight.offset(x - stair.x, property(stair, "direction", 0) < 0);
 }
 bool stairLocked(const Object& stair) {
  const auto room = property(stair, "restored_room", std::string());
  if (!room.empty()) return !roomRestored(room);
  return dungeonDepth && property(stair,"dungeon_descent",false) && enemiesRemaining()>0;
 }
 float darknessFront() const {
  const float seconds = darknessChase->elapsed;
  const auto& corridor = *map.darkness;
  constexpr float originalRouteTiles = 44.f;
  const float routeTiles = (corridor.escapeX - corridor.entryEnd) / map.tile;
  const float acceleration = .185f * (originalRouteTiles / routeTiles);
  return corridor.bounds.x + map.tile * seconds * (1.65f + acceleration * seconds);
 }
 float darknessProgress() const {
  const auto& corridor = *map.darkness;
  return std::clamp((darknessChase->furthestX - corridor.entryEnd) /
                    (corridor.escapeX - corridor.entryEnd), 0.f, 1.f);
 }
 float darknessPressure() const {
  const float proximity = std::clamp(1.f - (x - darknessFront()) / (8.f * map.tile), 0.f, 1.f);
  return darknessProgress() * .76f + proximity * .24f;
 }
 float darknessBeat() const {
  const float wave = .5f + .5f * std::cos(darknessChase->pulsePhase);
  return wave * wave * wave;
 }
 SDL_FPoint darknessShake() const {
  if (!darknessChase) return {};
  const float pressure = darknessPressure();
  const float magnitude = (.15f + 3.f * pressure * pressure) * (.72f + .28f * darknessBeat());
  const float elapsed = darknessChase->elapsed;
  return {magnitude * std::sin(elapsed * 38.f), .72f * magnitude * std::sin(elapsed * 49.f)};
 }
 TendrilPose darknessTendril(const TendrilLane& lane, float front, float progress) const {
  const auto& bounds = map.darkness->bounds;
  const float elapsed = darknessChase->elapsed;
  const float headStart = lane.arrival == 0.f ? elapsed : 0.f;
  const float emergence = std::clamp((progress - lane.arrival) / .16f + headStart, 0.f, 1.f);
  const float breath = .5f + .5f * std::sin(elapsed * (3.4f + 2.4f * progress) + lane.phase);
  const float reach = map.tile * lane.reach * emergence *
      std::lerp(.9f + .4f * breath, 2.25f + 1.05f * breath, progress);
  const float y = bounds.y + bounds.h * lane.height;
  const int frame = int(elapsed * (8.f + progress * 5.f) + lane.phase) % tendrilFrames;
  return {{std::min(front + reach, bounds.x + bounds.w), y}, emergence, frame};
 }
 bool darknessCaughtPlayer() const {
  const float front = darknessFront();
  if (x <= front) return true;
  const float progress = darknessProgress();
  return std::any_of(tendrilLanes.begin(), tendrilLanes.end(), [&](const auto& lane) {
   const auto pose = darknessTendril(lane, front, progress);
   return pose.emergence >= .65f && x <= pose.tip.x - 3.f &&
       std::abs(y - map.footH * .5f - pose.tip.y) <= 5.f;
  });
 }
 void updateDarkness(float dt, SDL_FPoint previous) {
  if (!map.darkness || !hoshiUpstairs() || courtyard().escapedDarkness) {
   darknessChase.reset();
   return;
  }
  const auto& corridor = *map.darkness;
  const SDL_FPoint feet{x,y};
  if (!SDL_PointInRectFloat(&feet, &corridor.bounds)) {
   darknessChase.reset();
   return;
  }
  if (!darknessChase) {
   if (feet.x >= corridor.entryEnd || SDL_PointInRectFloat(&previous, &corridor.bounds)) return;
   darknessChase = DarknessPursuit{0.f, 0.f, feet.x};
   message = source_text("The darkness is following you. Run east!");
   messageTime = 3.f;
  }
  auto& chase = *darknessChase;
  chase.elapsed += dt;
  chase.furthestX = std::max(chase.furthestX, feet.x);
  chase.pulsePhase += dt * turn * std::lerp(.78f, 2.18f, darknessPressure());
  if (darknessCaughtPlayer()) {
   speedBoost = 0.f;
   message = source_text("The darkness caught up with Max. Try running down the corridor again.");
   stairTransition = StairTransition{map.name, corridor.retrySpawn};
   stairTransition->defeated = true;
  } else if (feet.x >= corridor.escapeX) {
   auto next = courtyard();
   next.escapedDarkness = true;
   if (commitCourtyard(std::move(next))) {
    darknessChase.reset();
    message = source_text("Max outran the darkness.");
    messageTime = 3.f;
   }
  }
 }
 void checkStairExit(float previousX, float previousY) {
  const auto* stair = stairAt(0.f);
  if (!stair) return;
  const int direction = property(*stair, "direction", 0);
  const bool horizontal = horizontalStair(*stair);
  const float start = horizontal ? stair->x : stair->y;
  const float length = horizontal ? stair->w : stair->h;
  const float previous = horizontal ? previousX : previousY;
  float& position = horizontal ? x : y;
  // Leave one collision step between the threshold and a wall above the player's feet.
  const float entryMargin = horizontal ? 10.f : std::max(10.f, map.footH + movementSubstep);
  const auto flight = stairFlight(stair);
  const bool blockAtApproach = flight && stairLocked(*stair);
  const bool leftEnd = (direction < 0) != blockAtApproach;
  const float exitMargin = flight && !blockAtApproach ? flight->landing : (leftEnd ? entryMargin : 10.f);
  const float threshold = leftEnd ? start + exitMargin : start + length - exitMargin;
  if ((direction < 0 && previous > threshold && position <= threshold) ||
      (direction > 0 && previous < threshold && position >= threshold)) {
   if (courtyardMode() && property(*stair, "courtyard_intro", false) && !courtyard().introduced) {
    position = threshold - direction*.1f;
    message = source_text("Talk to Hoshi in the kitchen first.");
    messageTime = 2.5f;
    return;
   }
   if (stairLocked(*stair)) {
    position = threshold - direction*.1f;
    if (stair->props.contains("restored_room")) {
     message = source_text("Light the room with the stairs first.");
     messageTime = 2.5f;
    }
    return;
   }
   auto room = property(*stair, "target_room", std::string());
   if (room == mansionRoom) room = groundRoom;
   if (!room.empty()) {
    stairTransition = StairTransition{room, property(*stair,"target_spawn",std::string("start"))};
    stairTransition->deeper = property(*stair,"dungeon_descent",false);
    if (flight) {
     // Keep the walk inside the final landing before the far wall of the flight.
     constexpr float exitInset = 2.f;
     const float exitX = direction < 0 ? start + exitInset + map.footW / 2.f
                                       : start + length - exitInset - map.footW / 2.f;
     stairTransition->walk = StairWalk{direction, position, exitX};
    }
   }
  }
 }
 void updateStairTransition(float dt) {
  auto& transition = *stairTransition;
  transition.elapsed += dt;
  if (transition.walk) {
   const auto& walk = *transition.walk;
   const float duration = transition.arriving ? stairFadeIn : stairFadeOut;
   const float previousX = x;
   x = std::lerp(walk.fromX, walk.toX, std::min(transition.elapsed / duration, 1.f));
   moving = x != previousX;
   dir = walk.direction < 0 ? 2 : 3;
   anim += std::abs(x - previousX) / walkingSpeed();
   updateCamera(dt);
  }
  if (transition.arriving) {
   updateVignette(dt);
   if (transition.elapsed >= stairFadeIn) {
    moving = false;
    stairTransition.reset();
   }
  } else if (transition.elapsed >= stairFadeOut) {
   if (load(transition.room, transition.spawn, false, transition.deeper, transition.resumeDepth)) {
    if (!transition.defeated) message.clear();
    messageTime = transition.defeated ? 3.5f : 0.f;
    floorNotice = 2.f;
    if (transition.walk) {
     const float landingX = x;
     move(-transition.walk->direction * 8.f, 0.f);
     transition.walk->fromX = x;
     transition.walk->toX = landingX;
    } else {
     dir = dir == 1 ? 1 : 0;
    }
    recordDescent();
   } else {
    transition.walk.reset();
   }
   moving = false;
   transition.arriving = true;
   transition.elapsed = 0.f;
  }
 }
 void drawAttackRing(SDL_Renderer* renderer, SDL_FPoint center, float radius) {
  const auto spot = screen(center.x, center.y, 0.f, 0.f);
  const float r = radius * scale, diagonal = r * .7071f;
  const SDL_FPoint ring[] = {{spot.x-r,spot.y},{spot.x-diagonal,spot.y-diagonal},
   {spot.x,spot.y-r},{spot.x+diagonal,spot.y-diagonal},{spot.x+r,spot.y},
   {spot.x+diagonal,spot.y+diagonal},{spot.x,spot.y+r},{spot.x-diagonal,spot.y+diagonal},{spot.x-r,spot.y}};
  SDL_RenderLines(renderer, ring, 9);
 }
 void drawAttackCone(SDL_Renderer* renderer, SDL_FPoint origin, SDL_FPoint direction, float radius, float cone) {
  std::array<SDL_FPoint, 10> points;
  const auto center = screen(origin.x,origin.y,0.f,0.f);
  points.front() = points.back() = {center.x,center.y};
  const float heading = std::atan2(direction.y,direction.x);
  const float arc = std::acos(cone);
  for (std::size_t i = 1; i + 1 < points.size(); ++i) {
   const float angle = heading + std::lerp(-arc,arc,float(i-1)/float(points.size()-3));
   const auto point = screen(origin.x+radius*std::cos(angle),origin.y+radius*std::sin(angle),0.f,0.f);
   points[i] = {point.x,point.y};
  }
  SDL_RenderLines(renderer,points.data(),int(points.size()));
 }
 void drawChargeWarning(SDL_Renderer* renderer, SDL_FPoint from, SDL_FPoint to, float radius) {
  const float dx = to.x - from.x, dy = to.y - from.y, length = std::hypot(dx, dy);
  if (length < 1.f) {
   drawAttackRing(renderer, from, radius);
   return;
  }
  const float tx = dx/length, ty = dy/length;
  const auto corner = [&](SDL_FPoint center, float along, float across) {
   const auto point = screen(center.x + radius*(tx*along - ty*across),
                             center.y + radius*(ty*along + tx*across), 0.f, 0.f);
   return SDL_FPoint{point.x, point.y};
  };
  constexpr float diagonal = .7071f;
  const SDL_FPoint corridor[] = {
   corner(from,0.f,1.f), corner(from,-diagonal,diagonal), corner(from,-1.f,0.f),
   corner(from,-diagonal,-diagonal), corner(from,0.f,-1.f),
   corner(to,0.f,-1.f), corner(to,diagonal,-diagonal), corner(to,1.f,0.f),
   corner(to,diagonal,diagonal), corner(to,0.f,1.f), corner(from,0.f,1.f)
  };
  SDL_RenderLines(renderer, corridor, 11);
  const auto tip = screen(to.x, to.y, 0.f, 0.f);
  const auto left = screen(to.x - (dx+dy)*8.f/length, to.y - (dy-dx)*8.f/length, 0.f, 0.f);
  const auto right = screen(to.x - (dx-dy)*8.f/length, to.y - (dy+dx)*8.f/length, 0.f, 0.f);
  const SDL_FPoint arrow[] = {{left.x,left.y},{tip.x,tip.y},{right.x,right.y}};
  SDL_RenderLines(renderer, arrow, 3);
 }
 void drawMemoryDrops(SDL_Renderer* renderer) {
  constexpr std::string_view starPixels[] = {
   "       o       ",
   "       o       ",
   "      o#o      ",
   "      o#o      ",
   "     o###o     ",
   "oooooo###oooooo",
   " o###+++++###o ",
   "  o##+++++##o  ",
   "   o##+++##o   ",
   "    o####oo    ",
   "    o##o##o    ",
   "   o##o o##o   ",
   "   ooo   ooo   ",
   "   o       o   ",
  };
  for (const auto& drop : memoryDrops) {
   const bool star = drop.kind == MemoryDropKind::Star;
   const int radius = star ? 7 : static_cast<int>(drop.kind) + 1;
   const float phase = idleTime * (star ? 3.4f : 5.f) + drop.feet.x * .12f;
   const float pulse = .5f + .5f * std::sin(phase);
   const float lift = star ? 13.f + 2.f * pulse : 5.f + pulse + std::min(9.f, 28.f * drop.attractionTime);
   const float centerY = drop.feet.y - lift;
   const auto fill = [&](float dx, float dy, float w, float h) {
    const auto rect = screen(drop.feet.x + dx, centerY + dy, w, h);
    SDL_RenderFillRect(renderer, &rect);
   };
   const auto disc = [&](int r) {
    for (int row = -r; row <= r; ++row) {
     const auto half = float(int(std::sqrt(float(r*r - row*row))));
     fill(-half, float(row), 2.f*half + 1.f, 1.f);
    }
   };
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   SDL_SetRenderDrawColor(renderer, 13, 15, 23, 140);
   fill(float(-radius), lift, float(2*radius + 1), 2.f);
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
   for (int ring = 3; ring > 0; --ring) {
    const auto alpha = Uint8((4 - ring) * (8.f + 5.f * pulse));
    SDL_SetRenderDrawColor(renderer, star ? 255 : 191, star ? 193 : 217, star ? 95 : 255, alpha);
    disc(radius + ring * 2);
   }
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   if (!star) {
    SDL_SetRenderDrawColor(renderer, 210, 223, 239, 255);
    disc(radius);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    disc(radius - 1);
    continue;
   }
   for (std::size_t row = 0; row < std::size(starPixels); ++row) {
    for (std::size_t col = 0; col < starPixels[row].size(); ++col) {
     const char pixel = starPixels[row][col];
     if (pixel == ' ') continue;
     const float light = std::clamp(1.7f - .42f * std::abs(float(col) + .4f * float(row) - 25.f * pulse), 0.f, 1.f);
     if (pixel == 'o') SDL_SetRenderDrawColor(renderer, 178, 112, 67, 255);
     else if (pixel == '+') SDL_SetRenderDrawColor(renderer, 255, Uint8(233 + 22 * light), Uint8(154 + 101 * light), 255);
     else SDL_SetRenderDrawColor(renderer, 255, Uint8(188 + 64 * light), Uint8(102 + 142 * light), 255);
     fill(float(col) - 7.f, float(row) - 7.f, 1.f, 1.f);
    }
   }
   const float sparkX = std::round(10.f * std::cos(phase));
   const float sparkY = std::round(8.f * std::sin(phase));
   SDL_SetRenderDrawColor(renderer, 255, 246, 202, Uint8(80 + 175 * pulse));
   fill(sparkX - 2, sparkY, 5, 1);
   fill(sparkX, sparkY - 2, 1, 5);
  }
 }
 void drawCombatScene(SDL_Renderer* renderer) {
  if (!combatMap()) return;
  for (const auto& puddle : blobPuddles) {
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   const auto alpha = Uint8(std::lround(160.f*std::clamp((puddle.expiresAt-idleTime)*3.f,0.f,1.f)));
   SDL_SetRenderDrawColor(renderer, 83, 106, 80, alpha);
   for (int row = 1-int(blobPuddleRadius); row < int(blobPuddleRadius); ++row) {
    const float span = std::sqrt(blobPuddleRadius*blobPuddleRadius-float(row*row));
    const auto strip = screen(puddle.point.x-span,puddle.point.y+row,span*2.f,1.f);
    SDL_RenderFillRect(renderer,&strip);
   }
  }
  if (const auto* triggers = layer("triggers")) for (const auto& stair : triggers->objects) {
   if (stair.type!="stairs" || !stair.visible || !stairLocked(stair)) continue;
   if (stairFlight(&stair)) {
    const bool ascending = property(stair, "direction", 0) < 0;
    const float gateX = ascending ? stair.x+stair.w-10.f : stair.x+10.f;
    const auto barrier = screen(gateX-1.f, stair.y, 3.f, stair.h);
    SDL_SetRenderDrawColor(renderer, 34, 24, 28, 255);
    SDL_RenderFillRect(renderer, &barrier);
    for (float end : {stair.y, stair.y+stair.h}) {
     const auto pin = screen(gateX-2.f, end-3.f, 5.f, 5.f);
     SDL_SetRenderDrawColor(renderer, 83, 47, 42, 255);
     SDL_RenderFillRect(renderer, &pin);
    }
    const auto chain = screen(gateX, stair.y+1.f, 1.f, stair.h-2.f);
    SDL_SetRenderDrawColor(renderer, 151, 106, 79, 255);
    SDL_RenderFillRect(renderer, &chain);
    continue;
   }
   const float gateY = stair.y+stair.h-10.f;
   const auto gate = screen(stair.x-1.f, gateY-7.f, stair.w+2.f, 8.f);
   SDL_SetRenderDrawColor(renderer, 23, 24, 31, 255);
   SDL_RenderFillRect(renderer,&gate);
   SDL_SetRenderDrawColor(renderer, 126, 117, 111, 255);
   for (float post=stair.x; post<stair.x+stair.w; post+=5.f) {
    const auto bar = screen(post,gateY-6.f,2.f,6.f);
    SDL_RenderFillRect(renderer,&bar);
   }
  }
  if (const auto* entities = layer("entities")) for (const auto& monster : entities->objects) {
   if (!monster.visible || !monster.combat) continue;
   const auto& combat = *monster.combat;
   if (combat.phase != AttackPhase::Windup && combat.phase != AttackPhase::FollowUp &&
       combat.phase != AttackPhase::Charge) continue;
   const auto opacity = Uint8(std::lround(characterOpacity(monster) * 255.f));
   if (opacity == 0) continue;
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   const auto& enemy = enemy_profile(combat.kind);
   const auto feet = characterFeet(monster);
   if (frontalSweep(combat.kind)) {
    SDL_SetRenderDrawColor(renderer, 238, 164, 121, opacity);
    drawAttackCone(renderer,feet,combat.facing,enemy.attackRadius,sweepCone(combat.kind));
    continue;
   }
   if (combat.kind == EnemyKind::Sleeves) {
    SDL_SetRenderDrawColor(renderer, 218, 164, 251, opacity);
    drawChargeWarning(renderer,feet,combat.attackTarget,enemy.attackRadius);
    continue;
   }
   if (enemy.lunge.distance > 0.f) {
    SDL_SetRenderDrawColor(renderer, 255, combat.tier == EnemyTier::Legendary ? 89 : 139, 102, opacity);
    drawChargeWarning(renderer, feet, combat.attackTarget, enemy.attackRadius);
    continue;
   }
   const bool followUp = combat.phase == AttackPhase::FollowUp;
   const bool ranged = combat.kind == EnemyKind::Wisp;
   const auto center = ranged ? combat.attackTarget : feet;
   const float radius = followUp ? followUpRadius : enemy.attackRadius;
   const float progress = 1.f - combat.attackTime / (followUp ? followUpWindup : enemy.windup);
   SDL_SetRenderDrawColor(renderer, ranged ? 213 : 255, ranged ? 163 : 180, ranged ? 255 : 106, opacity);
   drawAttackRing(renderer, center, radius);
   drawAttackRing(renderer, center, radius * (.22f + .70f*progress));
  }
 }
 void drawEnemyShots(SDL_Renderer* renderer) {
  for (const auto& shot : enemyShots) {
   const auto halo = screen(shot.point.x-3.f, shot.point.y-8.f, 6.f, 6.f);
   const auto core = screen(shot.point.x-1.f, shot.point.y-6.f, 2.f, 2.f);
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   SDL_SetRenderDrawColor(renderer, 224, 122, 59, 145);
   SDL_RenderFillRect(renderer,&halo);
   SDL_SetRenderDrawColor(renderer, 255, 215, 136, 255);
   SDL_RenderFillRect(renderer,&core);
  }
 }
 void drawCombatHud(SDL_Renderer* renderer) {
  if (!dialogue.empty() || !combatMap() || pointLit({x,y})) return;
  const int remaining = enemiesRemaining();
  const Object* roomBoss = nullptr;
  std::string encounterTitle;
  if (!dungeonDepth) {
   const auto& actors = layer("entities")->objects;
   const auto boss = std::find_if(actors.begin(),actors.end(),[&](const Object& actor) {
    return actor.visible && actor.combat && actor.combat->health > 0 && actor.combat->alerted && inMinibossRoom(actor,{x,y});
   });
   if (boss != actors.end()) roomBoss = &*boss;
   if (!roomBoss && (!playerInArena() || std::none_of(actors.begin(), actors.end(), [&](const Object& actor) {
        return actor.combat && !room_miniboss(actor.combat->kind) && actor.combat->health > 0 && !ghostRetreat(actor) &&
               arenaContains({x,y}, &actor) && characterOpacity(actor) > 0.f;
       }))) return;
   const SDL_FPoint feet{x,y};
   for (const auto& area : layer("atmosphere")->objects) {
    const SDL_FRect bounds{area.x,area.y,area.w,area.h};
    if (area.type != "encounter" || !SDL_PointInRectFloat(&feet, &bounds)) continue;
    encounterTitle = property(area, "title", std::string());
    break;
   }
  }
  if (dungeonGrace>dungeonHitGrace-.18f) {
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   SDL_SetRenderDrawColor(renderer, 166, 35, 38, 68);
   const SDL_FRect frame{0.f,0.f,float(canvasW),float(canvasH)};
   SDL_RenderFillRect(renderer,&frame);
  }
  auto* font = text.body();
  const bool bossFloor = legendary_floor(dungeonDepth) && map.name != alpinaDepthRoom;
  const bool starOnFloor = std::any_of(memoryDrops.begin(), memoryDrops.end(), [](const MemoryDrop& drop) {
   return drop.kind == MemoryDropKind::Star;
  });
  const auto encounter = roomBoss ? property(*roomBoss, "display_name", roomBoss->name) :
      encounterTitle.empty() && map.combatArea ? map.combatArea->title : encounterTitle;
  const auto title = dungeonDepth
      ? localizedFormat(source_text("Level {0} · {1}"), {std::to_string(dungeonDepth), localized(bossFloor ? source_text("Legendary Horned Beast") : floorName)})
      : std::string(localized(encounter));
  const auto titleLines = text.layout(font, title, 230);
  const float healthY = 12 + 15.f * titleLines.lines.size();
  const Rect box{8, 6, std::max(16.f + 11 * maxDungeonHealth(), titleLines.width + 16), healthY + 9};
  pixel_ui::panel(renderer, box);
  text.draw(renderer, font, titleLines, box.x + 8, box.y + 4, 15, pixel_ui::paper);
  for (int i = 0; i < maxDungeonHealth(); ++i) {
   const bool filled = i < dungeonHealth;
   const float left = box.x + 8 + 11 * i, top = box.y + healthY - 5;
   const Color edge = filled ? Color{242, 151, 129} : Color{99, 73, 78};
   const Color center = filled ? Color{169, 74, 73} : Color{43, 34, 43};
   ui::fill(renderer, {left + 1, top, 7, 7}, edge);
   ui::fill(renderer, {left, top + 1, 9, 5}, edge);
   ui::fill(renderer, {left + 1, top + 1, 7, 5}, center);
  }
  if (messageTime > 0 && !message.empty()) return;
  const bool hasEnemy = remaining > 0 || roomBoss;
  const auto status = hasEnemy && dungeonDepth ? localizedFormat(source_text("Strike · Left: {0}"), {std::to_string(remaining)})
      : std::string(localized(hasEnemy ? source_text("Strike") : starOnFloor ? source_text("Pick up the star") : source_text("The way down is open")));
  const auto key = localized(source_text("Space"));
  const float keyWidth = text.measure(text.small(), key) + 10;
  const float labelOffset = hasEnemy ? keyWidth + 10 : 8;
  const float width = text.measure(font, status) + labelOffset + 8;
  const Rect prompt{canvasW - width - 8, float(canvasH - 31), width, 23};
  pixel_ui::panel(renderer, prompt);
  if (hasEnemy)
   pixel_ui::keycap(renderer, text, {prompt.x + 4, prompt.y + 4, keyWidth, 14}, key);
  text.draw_line(renderer, font, status, prompt.x + labelOffset, prompt.y + 4, pixel_ui::paper);
 }
 void drawStairUi(SDL_Renderer* renderer) {
  if (dialogue.empty()) {
   std::string label;
   const bool showFloor = !dungeonDepth && floorNotice > 0.f && !(map.combatArea && playerInArena());
   if (showFloor) label = localized(floorName);
   else if (const auto* stair = stairAt(14.f)) {
    const bool backward = property(*stair, "direction", 0) < 0;
    const char* controls = horizontalStair(*stair) ? (backward ? "A / ←   " : "D / →   ")
                                                   : (backward ? "W / ↑   " : "S / ↓   ");
    const std::string name = stairFlight(stair) ? (backward ? source_text("Up to the upper floor") : source_text("Down to the ground floor"))
                             : courtyardMode() && property(*stair, "target_room", std::string()) == mansionRoom
                                 ? source_text("Up to the operating room") : stair->name;
    label = stairLocked(*stair) ? std::string(localized(stair->props.contains("restored_room") ?
        source_text("Light the room first") : source_text("The gate opens after the fight"))) : std::string(controls) + std::string(localized(name));
   }
   if (!label.empty()) {
    auto* font = text.body();
    const float width = text.measure(font, label) + 18.f;
    const float left = showFloor ? 8.f : std::floor((canvasW - width) / 2.f);
    const Rect box{left, repairsLoaded && !showFloor ? 50.f : 6.f, width, 20.f};
    pixel_ui::panel(renderer, box);
    text.draw_line(renderer, font, label, box.x + 9, box.y + 3, pixel_ui::paper);
   }
  }
  if (stairTransition) {
   const auto& transition = *stairTransition;
   const float opacity = transition.arriving ? 1.f - transition.elapsed / stairFadeIn :
                                                 transition.elapsed / stairFadeOut;
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   SDL_SetRenderDrawColor(renderer, 0, 0, 0, Uint8(std::lround(255.f * std::clamp(opacity, 0.f, 1.f))));
   const SDL_FRect frame{0.f, 0.f, float(canvasW), float(canvasH)};
   SDL_RenderFillRect(renderer, &frame);
  }
 }
 bool progressHudVisible() const {
  return repairsLoaded && dialogue.empty() && !stairTransition && !shop;
 }
 Rect resetButton() const {
  const float width = text.measure(text.small(), localized(source_text("Reset progress"))) + 16;
  return {canvasW - width - 8, 26, width, 16};
 }
 std::string_view orbAction() const { return localized(debugOrbCount() ? source_text("Refill") : source_text("Drain")); }
 Rect orbsButton() const {
  const float width = text.measure(text.small(), orbAction()) + 16;
  return {resetButton().x - width - 4, 26, width, 16};
 }
 Rect languageButton() const { return {float(canvasW - 61), 5, 53, 17}; }
 Rect languagePanel() const {
  return {std::floor((canvasW - 208) / 2.f), std::floor((canvasH - 182) / 2.f), 208, 182};
 }
 Rect languageRow(int index) const {
  const auto panel = languagePanel();
  return {panel.x + 9, panel.y + 29 + index * 21.f, panel.w - 18, 19};
 }
 void applyLanguage(int index) {
  locale.select(index);
  SDL_SetWindowTitle(app.window(), localized(windowTitle).data());
  languageMenu.reset();
 }
 bool updateLanguageMenu() {
  const auto& frame = app.frame();
  const auto key = frame.key;
  if (!languageMenu) {
   if (key != App::Key::F10 && !(progressHudVisible() && frame.click &&
       languageButton().contains(frame.mouseX, frame.mouseY))) return false;
   languageMenu = locale.selected();
  } else if (key == App::Key::Escape || key == App::Key::F10) {
   languageMenu.reset();
  } else if (key == App::Key::Enter) {
   applyLanguage(*languageMenu);
  } else if (key == App::Key::Up || key == App::Key::Down) {
   const int count = int(languages.size());
   *languageMenu = (*languageMenu + count + (key == App::Key::Up ? -1 : 1)) % count;
  } else if (frame.click) {
   for (int i = 0; i < int(languages.size()); ++i) {
    if (!languageRow(i).contains(frame.mouseX, frame.mouseY)) continue;
    applyLanguage(i);
    break;
   }
  }
  return true;
 }
 void drawLanguageMenu(SDL_Renderer* renderer) {
  if (!languageMenu) return;
  ui::fill(renderer, {0, 0, float(canvasW), float(canvasH)}, {5, 9, 20, 178});
  const auto box = languagePanel();
  pixel_ui::panel(renderer, box);
  text.draw_line(renderer, text.body(), localized(source_text("Language")), box.x + 12, box.y + 8, pixel_ui::amber);
  for (int i = 0; i < int(languages.size()); ++i) {
   const auto row = languageRow(i);
   const bool selected = i == *languageMenu;
   if (selected) ui::fill(renderer, row, {56, 42, 37});
   if (i == locale.selected()) pixel_ui::orb(renderer, row.x + 6, row.y + 6, true);
   text.draw_line(renderer, text.body(), languages[i].name, row.x + 21, row.y + 3,
                  selected ? pixel_ui::amber : pixel_ui::paper);
  }
  const float footer = box.y + box.h - 18;
  pixel_ui::keycap(renderer, text, {box.x + 10, footer, 25, 13}, "Esc");
  pixel_ui::keycap(renderer, text, {box.x + 90, footer, 28, 13}, "↑ ↓");
  pixel_ui::keycap(renderer, text, {box.x + box.w - 48, footer, 38, 13}, "Enter");
 }
 int debugOrbCount() const {
  return repairs.memory_orbs() >= HoshiRepairs::max_memory_orbs ? 0 : HoshiRepairs::max_memory_orbs;
 }
 void finishProgressReset() {
  if (!load(groundRoom, "start")) return;
  radio.reset();
  pendingRadio.clear();
  deliveredRadioCalls.clear();
  noticedLibraryDoor = false;
  kitchenCallFinished = false;
  picked.clear();
  doors.clear();
  speedBoost = 0.f;
  moving = false;
  dir = 0;
  playerLightDirection = {0, 1};
  floorNotice = 0.f;
  message = source_text("Progress reset.");
  messageTime = 2.2f;
 }
 bool poweredPanelInView() {
  const SDL_FRect viewport{0, 0, float(canvasW), float(canvasH)};
  const auto* props = layer("props_depth");
  return courtyardMode() && props && std::any_of(props->objects.begin(), props->objects.end(), [&](const auto& prop) {
   const int panel = property(prop, "power_panel", 0);
   if (!prop.visible || panel < 1 || panel > static_cast<int>(powerLeverPosition.size()) ||
       powerLeverPosition[panel-1] <= 0.f) return false;
   const auto bounds = screen(prop.x, prop.y, prop.w, prop.h);
   return SDL_HasRectIntersectionFloat(&viewport, &bounds);
  });
 }
 bool resetProgress() {
  if (!repairs.reset_progress()) {
   message = source_text("Couldn’t reset progress.");
   messageTime = 3.f;
   return false;
  }
  if (poweredPanelInView()) {
   progressResetDelay = powerLeverDuration + .08f;
   moving = false;
  } else finishProgressReset();
  return true;
 }
 bool clickProgressHud() {
  if (!debug || !progressHudVisible() || !app.frame().click) return false;
  const auto& frame = app.frame();
  if (resetButton().contains(frame.mouseX, frame.mouseY)) {
   resetProgress();
   return true;
  }
  if (!orbsButton().contains(frame.mouseX, frame.mouseY)) return false;
  if (!repairs.active()) {
   repairs.set_memory_orbs(debugOrbCount());
   saveProgress(localizedFormat(source_text("Memory  {0}"), {std::to_string(repairs.memory_orbs())}), 1.8f);
  }
  return true;
 }
 void drawProgressHud(SDL_Renderer* renderer) {
  if (!progressHudVisible()) return;
  const auto& frame = app.frame();
  auto* font = text.small();
  const auto button = [&](Rect box, std::string_view label, bool enabled) {
   const bool active = enabled && box.contains(frame.mouseX, frame.mouseY);
   pixel_ui::panel(renderer, box, active ? Color{51, 37, 31} : pixel_ui::ink,
                   active ? pixel_ui::brass : pixel_ui::mutedBrass);
   text.draw_line(renderer, font, label, box.x + std::floor((box.w - text.measure(font, label)) / 2),
                  box.y + 2, enabled ? pixel_ui::paper : pixel_ui::mutedPaper);
  };
  if (debug) {
   button(resetButton(), localized(source_text("Reset progress")), true);
   button(orbsButton(), orbAction(), !repairs.active());
  }

  const int count = repairs.memory_orbs();
  const auto balance = localizedFormat(source_text("Memory {0} / {1}"), {std::to_string(count), std::to_string(HoshiRepairs::max_memory_orbs)});
  const auto lang = languageButton();
  const float width = text.measure(font, balance) + 28;
  const Rect box{lang.x - width - 4, 5, width, 17};
  pixel_ui::panel(renderer, box);
  pixel_ui::orb(renderer, box.x + 7, box.y + 5, count > 0);
  text.draw_line(renderer, font, balance, box.x + 20, box.y + 2, pixel_ui::paper);
  button(lang, std::string("F10 ") + std::string(languages[locale.selected()].badge), true);
 }
 void drawProvisionsHud(SDL_Renderer* renderer) {
  if (!courtyardMode() || !progressHudVisible()) return;
  const int meals = courtyard().count(Provision::Meal), drinks = courtyard().count(Provision::SpeedDrink);
  std::string label;
  if (meals) label = localizedFormat(source_text("Meal [H] {0}"), {std::to_string(meals)});
  if (drinks) {
   if (!label.empty()) label += "  ·  ";
   label += localizedFormat(source_text("Punch [R] {0}"), {std::to_string(drinks)});
  }
  if (speedBoost > 0.f) {
   if (!label.empty()) label += "  ·  ";
   label += localizedFormat(source_text("Boost {0} s"), {std::to_string(int(std::ceil(speedBoost)))});
  }
  if (label.empty()) return;
  auto* font = text.small();
  const float width = text.measure(font, label) + 10.f;
  const Rect box{float(canvasW) - width - 8.f, 63.f, width, 16.f};
  pixel_ui::panel(renderer, box);
  text.draw_line(renderer, font, label, box.x + 5, box.y + 1, {250, 212, 148, 255});
 }
 bool updateInventory() {
  if (spriteRoomMode()) return false;
  const auto& frame = app.frame();
  if (!inventoryPanel) {
   if (frame.key != App::Key::Tab || languageMenu || !dialogue.empty() || shop || repairs.active() ||
       stairTransition || progressResetDelay > 0.f || cabinetSlide > 0.f) return false;
   inventoryPanel.emplace(canvasW, canvasH);
   audio.pause_effects(true);
   return true;
  }
  if (inventoryPanel->closing(frame)) {
   inventoryPanel.reset();
   audio.pause_effects(false);
   return true;
  }
  const auto& current = repairs.inventory();
  auto next = current;
  if (inventoryPanel->update(frame, next)) {
   if (current.item(Inventory::head) != next.item(Inventory::head) ||
       current.item(Inventory::hand) != next.item(Inventory::hand)) rgbLighting = lighting = true;
   if (!repairs.save_inventory(next)) inventoryPanel->show_save_failure();
  }
  return true;
 }
 void update(float dt,const bool* k) {
  if (artwork) {
   if (edge(k, SDL_SCANCODE_E) || edge(k, SDL_SCANCODE_ESCAPE) || app.frame().key == App::Key::Escape)
    artwork.reset();
   updateLibraryRadio();
   std::copy(k, k + SDL_SCANCODE_COUNT, keys);
   return;
  }
  const bool beganFarewell = !hoshiFarewell && tryHoshiFarewell();
  if (hoshiFarewell) {
   if (!beganFarewell) updateHoshiFarewell(dt, k);
   std::copy(k, k + SDL_SCANCODE_COUNT, keys);
   return;
  }
  hoshiReveal = std::max(0.f, hoshiReveal - dt);
  if (updateCampaignInput(dt, k)) {
   updateLibraryRadio();
   std::copy(k, k + SDL_SCANCODE_COUNT, keys);
   return;
  }
  if (updateInventory()) {
   std::copy(k, k + SDL_SCANCODE_COUNT, keys);
   return;
  }
  if (updateLanguageMenu()) {
   updateLibraryRadio();
   std::copy(k, k + SDL_SCANCODE_COUNT, keys);
   return;
  }
  if (spriteRoomMode() && dialogue.empty()) {
   const bool toggleComparison = edge(k, SDL_SCANCODE_C);
   if (spriteRoomComparison || toggleComparison) {
    if (toggleComparison) spriteRoomComparison = !spriteRoomComparison;
    else if (edge(k, SDL_SCANCODE_ESCAPE) || app.frame().key == App::Key::Escape) spriteRoomComparison = false;
    std::copy(k, k + SDL_SCANCODE_COUNT, keys);
    return;
   }
  }
  const bool talking = !dialogue.empty();
  updateGameplay(dt, k);
  updateLibraryRadio();
  if (!talking && dialogue.empty()) updateDoorLocks(dt);
 }
 void updateGameplay(float dt,const bool* k) {
  if (!dialogue.empty()) {
   if (edge(k,SDL_SCANCODE_ESCAPE) || app.frame().key == App::Key::Escape) finishDialogue(false);
   else if (edge(k,SDL_SCANCODE_RETURN) || edge(k,SDL_SCANCODE_KP_ENTER)) {
    if (++dialogueIndex >= dialogue.size()) finishDialogue(true);
   }
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  advancePowerLevers(dt);
  if (progressResetDelay > 0.f) {
   progressResetDelay = std::max(0.f, progressResetDelay - dt);
   if (progressResetDelay <= 0.f) finishProgressReset();
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  if (shop) {
   updateShop(k);
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  if (clickProgressHud()) {
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  if (repairs.active()) {
   if (const auto* completed = repairs.advance(dt, edge(k, SDL_SCANCODE_ESCAPE), audio)) {
    saveProgress(completed->result, 2.2f);
   }
   updateCamera(dt);
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  if (stairTransition) {
   updateStairTransition(dt);
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  cabinetSlide = std::max(0.f, cabinetSlide - dt);
  if (cabinetSlide > 0.f) {
   moving = false;
   strikeTime = -1.f;
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  idleTime+=std::max(0.f,dt);
  speedBoost = std::max(0.f, speedBoost - dt);
  std::erase_if(blobPuddles,[&](const BlobPuddle& puddle) { return idleTime >= puddle.expiresAt; });
  updatePatrols();
  if(edge(k,SDL_SCANCODE_F1))grid=!grid;
  if(edge(k,SDL_SCANCODE_F2))coll=!coll;
  if(edge(k,SDL_SCANCODE_F3))debug=!debug;
  if(edge(k,SDL_SCANCODE_F4))toggleDarkness();
  if(edge(k,SDL_SCANCODE_F5))load(map.name,"",true);
  if(edge(k,SDL_SCANCODE_F6))stats=!stats;
  if(edge(k,SDL_SCANCODE_F7)) {
   rgbLighting = !rgbLighting;
   lighting = true;
  }
  constexpr std::array modeKeys{SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3};
  constexpr std::array lightItems{InventoryItem::None, InventoryItem::Lamp, InventoryItem::Flashlight};
  for (std::size_t i = 0; i < modeKeys.size(); ++i) {
   if (!edge(k, modeKeys[i])) continue;
   if (k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT]) scale = int(i) + 1;
   else if (!spriteRoomMode()) {
    auto inventory = repairs.inventory();
    if (inventory.select_light(lightItems[i])) {
     rgbLighting = lighting = true;
     if (!repairs.save_inventory(inventory)) {
      message = source_text("Equipment changes are saved for this session only.");
      messageTime = 3.f;
     }
    } else {
     message = source_text("Could not change equipment.");
     messageTime = 3.f;
    }
   }
  }
  if(edge(k,SDL_SCANCODE_E) && !darknessChase)interact();
  if (repairs.active() || cabinetSlide > 0.f || shop || artwork) {
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  if(!darknessChase && (edge(k,SDL_SCANCODE_RETURN)||edge(k,SDL_SCANCODE_KP_ENTER))) {
   if(auto o=nearbyDialogue())beginDialogue(*o);
  }
  if(!dialogue.empty() || shop) {
   strikeTime=-1.f;
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  if(edge(k,SDL_SCANCODE_Q))if(auto l=layer("entities"))for(auto& o:l->objects)if(o.type=="door"&&!o.props.count("courtyard_gate")&&!o.props.count("story_condition")&&!o.props.count("starts_open")&&doorOpen(o)&&std::hypot(x-std::clamp(x,o.x,o.x+o.w),y-std::clamp(y,o.y,o.y+o.h))<=48&&!playerInDoorway(o)){doors[key(o)]=false;message=source_text("The door is closed.");messageTime=3;break;}
  if (edge(k, SDL_SCANCODE_T)) drinkCourtyardTea();
  if (edge(k, SDL_SCANCODE_H)) useProvision(Provision::Meal);
  if (edge(k, SDL_SCANCODE_R)) useProvision(Provision::SpeedDrink);
  const bool strikePressed=edge(k,SDL_SCANCODE_SPACE)||app.frame().key==App::Key::Space;
  std::copy(k,k+SDL_SCANCODE_COUNT,keys);

  if(strikeTime>=0.f) {
   const float lastStrikeTime=strikeTime;
   strikeTime+=dt;
   if(lastStrikeTime<strikeContactTime&&strikeTime>=strikeContactTime)applyStrike();
   if(strikeTime>=strikeFrameEnds.back())strikeTime=-1.f;
  }
  float dx=float(k[SDL_SCANCODE_D]||k[SDL_SCANCODE_RIGHT])-float(k[SDL_SCANCODE_A]||k[SDL_SCANCODE_LEFT]);
  float dy=float(k[SDL_SCANCODE_S]||k[SDL_SCANCODE_DOWN])-float(k[SDL_SCANCODE_W]||k[SDL_SCANCODE_UP]);
  const SDL_FPoint previousFeet{x,y};
  moving=false;
  if(strikeTime<0.f) {
   if (dx || dy) {
    dir = std::abs(dx) > std::abs(dy) ? (dx < 0 ? 2 : 3) : (dy < 0 ? 1 : 0);
    playerLightDirection = {int(dx), int(dy)};
   }
   if(strikePressed)strikeTime=0.f;
   else if(dx||dy) {
    const float length=std::hypot(dx,dy);
    const bool slowed = std::any_of(blobPuddles.begin(),blobPuddles.end(),[&](const BlobPuddle& puddle) {
     return std::hypot(x-puddle.point.x,y-puddle.point.y) <= blobPuddleRadius;
    });
    const auto flight = stairFlight(stairAt(0.f));
    const float speed=walkingSpeed()*(slowed ? .80f : 1.f)*(flight ? stairWalkingFactor : 1.f);
    const float previousX = x, previousY = y;
    move(dx/length*speed*dt,dy/length*speed*dt*(flight && dx ? .45f : 1.f));
    if (flight) {
     moving = x != previousX || y != previousY;
     if (x != previousX) {
      dir = dx < 0.f ? 2 : 3;
      playerLightDirection = {int(dx), 0};
      const float cycle = map.playerMana ? map.manaWalkCycle : float(map.walkFrames) / map.walkFps;
      anim += std::abs(x - previousX) * cycle / (2.f * flight->pitch());
     } else if (moving) {
      anim += dt;
     }
    } else {
     moving = true;
     anim += dt;
    }
    checkStairExit(previousX, previousY);
   }
  }
  if (tryHoshiFarewell()) return;
  if (!stairTransition) updateDarkness(dt, previousFeet);
  if (!stairTransition && !memoryDrops.empty()) collectMemoryDrops(dt);
  if (!stairTransition) noticeCourtyardDoors();
  if (!stairTransition) rewardCourtyardClear();
  updateCombat(dt);
  updateCampaignShadows(dt);
  updateCamera(dt);
  if (!stairTransition) {
   updateFleeingCharacters(dt);
   updateHallGhostPacks();
  }
  updateVignette(dt);
  messageTime-=dt;
  floorNotice-=dt;
  updateRadio(dt);
  if(dt>0)fps=1/dt;
 }
 void configureCamera(){camera.configure(float(map.w*map.tile),float(map.h*map.tile),float(canvasW)/scale,float(canvasH)/scale);}
 float cameraAnchorY() const {
  const SDL_FPoint feet{x, y};
  for (const auto& focus : map.cameraFoci)
   if (SDL_PointInRectFloat(&feet, &focus.area)) return std::min(y, focus.anchorY);
  if (!map.windowRepair) return y;
  const auto& window = *map.windowRepair;
  // Give the tall wall some headroom while Max is close enough to work at the window.
  const bool byWindow = x >= window.x - 26.f && x <= window.x + window.w + 26.f &&
                        y >= window.y && y <= window.y + window.h + 27.f;
  return byWindow ? std::min(y, window.y + 6.f) : y;
 }
 void resetCamera(){configureCamera();camera.reset(x,cameraAnchorY());}
 void updateCamera(float dt){configureCamera();camera.update(x,cameraAnchorY(),dt);}
 float camx()const {return camera.x();}
 float camy()const {return camera.y();}
 SDL_FRect screen(float a, float b, float w, float h) const {
  return {std::round(a - std::round(camx() - cameraShake.x)) * scale,
          std::round(b - std::round(camy() - cameraShake.y)) * scale,
          w * scale, h * scale};
 }
 void drawSpriteLayer(SDL_Texture* texture, const SDL_FRect& src, const SDL_FRect& dst,
                      bool flip, float opacity, std::optional<Color> tint) {
  Uint8 red=255, green=255, blue=255, alpha=255;
  if (tint) {
   SDL_GetTextureColorMod(texture, &red, &green, &blue);
   SDL_SetTextureColorMod(texture, tint->r, tint->g, tint->b);
  }
  if (opacity < 1.f) {
   SDL_GetTextureAlphaMod(texture, &alpha);
   SDL_SetTextureAlphaMod(texture, Uint8(std::lround(float(alpha) * opacity)));
  }
  SDL_RenderTextureRotated(app.renderer(), texture, &src, &dst, 0, nullptr,
                           flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
  if (opacity < 1.f) SDL_SetTextureAlphaMod(texture, alpha);
  if (tint) SDL_SetTextureColorMod(texture, red, green, blue);
 }
 void drawMana(const std::vector<SpriteLayer>& layers, int cell, float px, float py,
               bool flip, bool longHair, float opacity = 1.f, std::optional<Color> tint = {}) {
  auto* renderer = app.renderer();
  const float unit = map.tile == 16 ? 1.f : 2.f;
  const auto fillDetail = [&](const SDL_FRect& rect, Color color) {
   if (tint) {
    color.r = Uint8(int(color.r) * tint->r / 255);
    color.g = Uint8(int(color.g) * tint->g / 255);
    color.b = Uint8(int(color.b) * tint->b / 255);
   }
   SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, Uint8(std::lround(255.f * opacity)));
   SDL_RenderFillRect(renderer, &rect);
  };
  if (longHair) {
   // Extend the supplied bob on Hoshi's standing pose.
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   for (float x : {23.f, 37.f})
    fillDetail(screen(px + x * unit, py + 20 * unit, 3 * unit, 17 * unit), {73, 41, 34});
   for (float x : {24.f, 38.f})
    fillDetail(screen(px + x * unit, py + 21 * unit, 2 * unit, 14 * unit), {201, 94, 54});
  }
  for (std::size_t i = 0; i < layers.size(); ++i) {
   const auto& layer = layers[i];
   const SDL_FRect src{float((cell % 16) * 64), float((cell / 16) * 64), 64, float(layer.crop)};
   const auto dst = screen(px, py, 64 * unit, layer.crop * unit);
   drawSpriteLayer(layer.texture, src, dst, flip, opacity, tint);
   if (longHair && i == 3)
    fillDetail(screen(px + 30 * unit, py + 27 * unit, 4 * unit, 6 * unit), {26, 41, 65});
  }
 }
 std::optional<float> playerStairOffset() {
  const auto* stair = stairAt(0.f);
  const auto flight = stairFlight(stair);
  if (!flight) return std::nullopt;
  return stairSurfaceOffset(*stair, *flight);
 }
 void drawPlayer() {
  auto renderer=app.renderer();
  const int strike=strikeFrame();
  const float unit=map.tile==32?2.f:1.f;
  const auto stairY = playerStairOffset();
  const float px=std::round(x),py=std::round(y+stairY.value_or(0.f));
  if (stairY) {
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   SDL_SetRenderDrawColor(renderer, 17, 12, 16, 110);
   const auto contact = screen(px-5.f, py-1.f, 11.f, 2.f);
   SDL_RenderFillRect(renderer, &contact);
  }
  const SDL_FRect strikeSrc{float(strike*strikeCell),float(dir*strikeCell),strikeCell,strikeCell};
  const auto strikeDst=screen(px-32*unit,py-45*unit,strikeCell*unit,strikeCell*unit);
  if(strike>=0&&dir==1)SDL_RenderTexture(renderer,strikeEffect,&strikeSrc,&strikeDst);
  if(strike>=0&&strikePoses) {
   SDL_RenderTexture(renderer,strikePoses,&strikeSrc,&strikeDst);
  } else if(map.playerMana) {
   const int row=std::min(dir,2);
   const int cell=moving?manaWalkFrame(map.manaWalk[row],anim,map.manaWalkCycle):row*16;
   drawMana(map.playerManaLayers,cell,px-32*unit,py-45*unit,dir==2,false);
  } else {
   const auto& path=(!moving&&!map.playerIdle.empty())?map.playerIdle:map.playerSprite;
   auto texture=map.playerPalette.empty()?assets.texture("Mansion/"+path):assets.texture_remapped("Mansion/"+path,"Mansion/"+map.playerPalette);
   if(texture) {
    const int frames=moving?map.walkFrames:map.idleFrames;
    const int frame=strike>=0?0:int((moving?anim:idleTime)*(moving?map.walkFps:map.idleFps))%frames;
    const int w=map.playerW,h=map.playerH;
    const SDL_FRect src{float(frame*w),float(map.rows[dir]*h),float(w),float(h)};
    auto dst=screen(px-w/2,py-h,float(w),float(h));
    if(strike>=0&&dir>=2) {
     constexpr std::array<float,strikeFrameEnds.size()> lean={-5,-12,18,12,5,0};
     const SDL_FPoint feet{dst.w/2,dst.h};
     SDL_RenderTextureRotated(renderer,texture,&src,&dst,lean[strike]*(dir==2?-1:1),&feet,SDL_FLIP_NONE);
    } else {
     if(strike>=0) {
      constexpr std::array<float,strikeFrameEnds.size()> crouch={1,3,2,2,1,0};
      const float dip=crouch[strike]*unit*scale;
      dst.y+=dip;
      dst.h-=dip;
     }
     SDL_RenderTexture(renderer,texture,&src,&dst);
    }
   }
  }
  if (strike < 0) {
   const auto& inventory = repairs.inventory();
   for (const auto slot : {Inventory::head, Inventory::hand}) {
    const auto item = inventory.item(slot);
    if (item == InventoryItem::None) continue;
    const auto at = equipmentAnchor(slot, px, py);
    const auto gear = screen(at.x - 2.f * unit, at.y, (slot == Inventory::head ? 6.f : 4.f) * unit, 3.f * unit);
    SDL_SetRenderDrawColor(renderer, 58, 46, 44, 255);
    SDL_RenderFillRect(renderer, &gear);
    const auto lens = screen(at.x - unit, at.y + unit, 2.f * unit, unit);
    SDL_SetRenderDrawColor(renderer, 244, 201, item == InventoryItem::Lamp ? 118 : 156, 255);
    SDL_RenderFillRect(renderer, &lens);
   }
  }
  if(strike>=0&&dir!=1)SDL_RenderTexture(renderer,strikeEffect,&strikeSrc,&strikeDst);
 }
 void drawCharacter(const Object& character) {
  float opacity = characterOpacity(character);
  if (opacity == 0.f) return;
  std::optional<Color> tint;
  if (const auto& shadow = character.haunt) {
   tint = shadow->hoshi ? Color{102, 78, 123} : Color{67, 117, 129};
   opacity *= shadow->pursuing ? .92f : .65f;
  } else if (property(character, "hoshi_room_shadow", false)) {
   tint = Color{137, 109, 170};
  }
  if(!character.manaLayers.empty()) {
   const int cell=std::fmod(idleTime,3.5f)<0.35f?48:0;
   drawMana(character.manaLayers, cell, character.x, character.y, false,
            property(character, "mana_long_hair", false), opacity, tint);
   return;
  }
  if(!character.art.body)return;
  const int width=property(character,"frame_width",32),height=property(character,"frame_height",48);
  const int frames=property(character,"frames",1);
  const float rate=property(character,"fps",1.f);
  int frame=int(idleTime*rate)%frames;
  const bool legendary = character.combat && character.combat->tier == EnemyTier::Legendary;
  float frameY = legendary ? float(height) : 0.f;
  float heightScale = 1.f;
  bool showEyes = property(character, "eyes_visible", true);
  SDL_FPoint offset{};
  if(character.combat&&character.combat->hitTime>=0.f) {
   const auto& combat=*character.combat;
   const auto pose=monsterReaction(combat);
   frame=frames+pose;
   constexpr std::array<float,ReactionCount> displacement={.5f,1.f,.25f,0.f,0.f};
   offset={combat.knock.x*displacement[pose],combat.knock.y*displacement[pose]};
  }
  if (character.combat && character.combat->health > 0 && character.combat->hitTime < 0.f) {
   const auto& combat = *character.combat;
   const auto& enemy = enemy_profile(combat.kind);
   if (combat.phase == AttackPhase::Spawn) heightScale = std::lerp(.35f, 1.f, 1.f - combat.attackTime / blobSpawnTime);
   if (combat.kind == EnemyKind::Lurker) {
    if (combat.phase == AttackPhase::Ready) {
     frame = frames + ReactionCount;
     showEyes = false;
    }
    if (combat.phase == AttackPhase::Windup) {
     const float progress = 1.f - combat.attackTime / enemy.windup;
     if (progress < .22f) frame = frames + ReactionCount + 1;
     else heightScale = std::lerp(.32f, 1.f, std::min((progress - .22f) / .48f, 1.f));
    }
   }
   if (combat.kind == EnemyKind::Serpent && combat.serpentPose != SerpentPose::Crawl)
    frame = frames + ReactionCount + int(std::lround(combat.serpentRise * (serpentRiseFrames - 1)));
   if (room_miniboss(combat.kind) && combat.alerted &&
       (combat.phase == AttackPhase::Ready || combat.phase == AttackPhase::Sidestep))
    frame = frames + ReactionCount + frame;
   if (combat.phase == AttackPhase::Charge && (combat.kind == EnemyKind::Lurker || combat.kind == EnemyKind::Spider))
    offset.y -= 7.f * std::sin(std::numbers::pi_v<float> * combat.attackTime / enemy.lunge.duration);
  }
  if (character.flight && character.flight->elapsed >= characterFlightDelay) {
   frame = int((character.flight->elapsed - characterFlightDelay) * character.flight->fps) % frames;
   frameY = float(height);
  }
  const SDL_FRect src{float(frame*width),frameY,float(width),float(height)};
  const float drawHeight = character.h * heightScale;
  const auto dst=screen(character.x+offset.x,
                        character.y+offset.y+character.h-drawHeight,
                        character.w,drawHeight);
  auto* renderer = app.renderer();
  const auto drawLayer = [&](SDL_Texture* texture) {
   drawSpriteLayer(texture, src, dst, character.patrolReverse, opacity, tint);
  };
  drawLayer(character.art.body);
  if (character.art.eyes) {
   Uint8 red=255, green=255, blue=255;
   if (!showEyes) {
    SDL_GetTextureColorMod(character.art.eyes, &red, &green, &blue);
    SDL_SetTextureColorMod(character.art.eyes, 0, 0, 0);
   }
   drawLayer(character.art.eyes);
   if (!showEyes) SDL_SetTextureColorMod(character.art.eyes, red, green, blue);
  }
  if (legendary || (character.combat && room_miniboss(character.combat->kind) && character.combat->alerted)) {
   const auto& combat = *character.combat;
   if (combat.health == 0) return;
   const float left = character.x + character.w / 2.f - 2.f * combat.maxHealth;
   const float top = character.y;
   for (int i = 0; i < combat.maxHealth; ++i) {
    const auto notch = screen(left + 4.f*i, top, 3.f, 2.f);
    if (i < combat.health) SDL_SetRenderDrawColor(renderer, 224, 66, 63, 255);
    else SDL_SetRenderDrawColor(renderer, 87, 64, 59, 255);
    SDL_RenderFillRect(renderer, &notch);
   }
  }
 }
 void tile(unsigned gid,float px,float py,float w=0,float h=0){if(!gid)return;if(w<=0)w=float(map.tile);if(h<=0)h=float(map.tile);auto it=std::upper_bound(map.tiles.begin(),map.tiles.end(),gid,[](unsigned v,const Tileset&s){return v<s.first;});if(it==map.tiles.begin())return;--it;unsigned n=gid-it->first;SDL_FRect src{float(it->margin+(n%it->columns)*(it->tw+it->spacing)),float(it->margin+(n/it->columns)*(it->th+it->spacing)),float(it->tw),float(it->th)};auto dst=screen(px,py,w,h);SDL_RenderTexture(app.renderer(),it->texture,&src,&dst);}
 void tiles(Layer& l){for(int i=0;i<int(l.data.size());i++)tile(l.data[i],float(i%map.w*map.tile),float(i/map.w*map.tile));}
 void drawDoor(const Object& door) {
  if (property(door, "hidden_fixture", false)) return;
  const bool opened = doorOpen(door);
  const auto path = property(door, opened ? "sprite_open" : "sprite_closed", std::string());
  if (path.empty()) {
   tile(opened ? 11 : 12, door.x, door.y, door.w, door.h);
   return;
  }
  auto* texture = assets.texture("Mansion/" + path);
  if (!texture) return;
  const float rise = property(door, "sprite_rise", 0.f);
  const auto dst = screen(door.x, door.y-rise, door.w, door.h+rise);
  SDL_RenderTexture(app.renderer(), texture, nullptr, &dst);
  if (door.lock) {
   const auto& lock = *door.lock;
   const int frame = lock.frame();
   if (frame < lock.frames) {
    const SDL_FRect source{door.w * frame, 0.f, door.w, door.h};
    SDL_RenderTexture(app.renderer(), lock.texture, &source, &dst);
   }
  }
 }
 void drawProp(const Object& prop) {
  if (!lighting && property(prop, "light_overlay", false)) return;
  const bool unlit = prop.props.contains("sprite_unlit") &&
                     !courtyard().litSections.contains(property(prop, "lit_section", std::string()));
  auto* texture = assets.texture("Mansion/" + property(prop, unlit ? "sprite_unlit" : "sprite", std::string()));
  if (!texture) return;
  const bool slidingCabinet = prop.props.contains("slide_x") && courtyard().cabinetMoved;
  const float slide = slidingCabinet ? std::clamp((cabinetSlideTime - cabinetSlide - cabinetWindup) /
      (cabinetSlideTime - cabinetWindup - cabinetSettle), 0.f, 1.f) : 0.f;
  const float moved = slide * slide * (3.f - 2.f * slide);
  const auto dst = screen(prop.x + moved * property(prop, "slide_x", 0.f),
                          prop.y + moved * property(prop, "slide_y", 0.f), prop.w, prop.h);
  const int panel = property(prop, "power_panel", 0);
  const int frames = property(prop, "sprite_frames", 1);
  const bool animatedPanel = panel >= 1 && panel <= static_cast<int>(powerLeverPosition.size()) && frames > 1;
  const int frame = animatedPanel ? int(std::lround(powerLeverPosition[panel-1] * (frames-1)))
                                  : repairs.frame(prop.repair);
  const SDL_FRect cell{prop.w * frame, 0, prop.w, prop.h};
  const bool worn = prop.props.contains("repair_section") &&
                    !courtyard().litSections.contains(property(prop, "repair_section", std::string()));
  if (worn) SDL_SetTextureColorMod(texture, 105, 107, 118);
  SDL_RenderTexture(app.renderer(), texture, animatedPanel || prop.repair != RepairProp::None ? &cell : nullptr, &dst);
  if (worn) SDL_SetTextureColorMod(texture, 255, 255, 255);
  if (slidingCabinet && cabinetSlide > 0.f && slide > 0.f) {
   auto* renderer = app.renderer();
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   for (int i = 0; i < 7; ++i) {
    const float release = .08f + .11f * i;
    const float age = slide - release;
    if (age <= 0.f || age >= .34f) continue;
    const float trail = release * release * (3.f - 2.f * release);
    const auto dust = screen(prop.x + prop.w - 8.f + trail * property(prop, "slide_x", 0.f) + age * 10.f,
                             prop.y + prop.h - 4.f - age * (12.f + 2.f * (i % 3)), i % 2 ? 1.f : 2.f, 1.f);
    SDL_SetRenderDrawColor(renderer, 176, 151, 118, static_cast<Uint8>(165.f * (1.f - age / .34f)));
    SDL_RenderFillRect(renderer, &dust);
   }
  }
  if (prop.props.contains("overlay_sprite")) {
   const auto path = property(prop, "overlay_sprite", std::string());
   if (auto* overlay = assets.texture("Mansion/" + path))
    SDL_RenderTexture(app.renderer(), overlay, nullptr, &dst);
  }
 }
 void drawPowerCable(SDL_Renderer* renderer) {
  const auto* atmosphere = layer("atmosphere");
  if (!atmosphere || !storyCondition("first_power")) return;
  constexpr std::array<SDL_FPoint, 4> directions{{{1,0},{-1,0},{0,1},{0,-1}}};
  for (const auto& cable : atmosphere->objects) {
   if (cable.type != "cable" || !objectActive(cable)) continue;
   const auto from = screen(cable.x, cable.y, 0.f, 0.f);
   const auto ports = property(cable, "ports", 0);
   SDL_SetRenderDrawColor(renderer, 101, 225, 251, 255);
   for (std::size_t i = 0; i < directions.size(); ++i) {
    if (!(ports & (1 << i))) continue;
    const auto to = screen(cable.x + directions[i].x * map.tile * .5f,
                           cable.y + directions[i].y * map.tile * .5f, 0.f, 0.f);
    SDL_RenderLine(renderer, from.x, from.y, to.x, to.y);
   }
  }
 }
 void drawStoryFixtures(SDL_Renderer* renderer) {
  if (!courtyardMode()) return;
  const auto fill = [&](float x, float y, float w, float h, SDL_Color color) {
   const auto rect = screen(x, y, w, h);
   SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
   SDL_RenderFillRect(renderer, &rect);
  };
  constexpr SDL_Color housing{23, 30, 36, 255}, edge{82, 98, 103, 255};
  constexpr SDL_Color red{236, 65, 64, 255}, green{96, 235, 138, 255};
  for (const auto& item : layer("entities")->objects) {
   if (!item.props.contains("story_fixture") || vacated(item)) continue;
   const float x = item.x + item.w / 2, y = item.y + item.h / 2;
   const auto fixture = property(item, "story_fixture", std::string());
   if (fixture == "switch") {
    const bool active = item.name == "panel_1" ? courtyard().power != MansionPower::Off :
                        item.name == "panel_2" ? courtyard().power == MansionPower::BothPanels :
                        courtyard().cabinetMoved;
    fill(x-7, y-15, 14, 14, housing);
    fill(x-6, y-14, 12, 11, edge);
    fill(x-4, y-12, 8, 8, housing);
    const bool disabled = item.name == "panel_2" && courtyard().power == MansionPower::Off;
    fill(x-1, y-(active ? 11 : 7), 3, 4, active ? green : (disabled ? edge : red));
   } else if (fixture == "lamp") {
    const bool lit = courtyard().litSections.contains(item.name);
    fill(x-4, y-8, 8, 8, housing);
    fill(x-3, y-7, 6, 5, lit ? SDL_Color{255, 213, 135, 255} : edge);
   } else if (fixture == "lamp_switch") {
    const bool lit = courtyard().litSections.contains(item.name);
    fill(x-5, y-8, 10, 8, housing);
    fill(x-4, y-7, 8, 6, {112, 90, 65, 255});
    fill(x-3, y-6, 6, 4, {61, 48, 39, 255});
    fill(x-1, y-(lit ? 6 : 5), 3, 3, lit ? SDL_Color{255, 213, 135, 255} : SDL_Color{152, 126, 91, 255});
   }
  }
 }
 void drawCampaignStage(SDL_Renderer* renderer) {
  if (!plot("built_stage") || map.name != courtyardRoom) return;
  for (const auto& item : layer("entities")->objects) {
   if (item.name != "hall_stage") continue;
   const auto block = [&](float dx, float dy, float w, float h, Color color) {
    const auto rect = screen(item.x + dx, item.y + dy, w, h);
    ui::fill(renderer, {rect.x, rect.y, rect.w, rect.h}, color);
   };
   block(-42, -31, 84, 31, {53, 32, 34});
   for (int i = 0; i < 6; ++i) block(-40, -30 + float(i * 5), 80, 4, {111, 73, 62});
   block(-42, -1, 84, 4, {151, 99, 65});
   block(-35, -31, 70, 5, {78, 35, 44});
   block(3, -24, 2, 14, {192, 166, 147});
   block(2, -25, 4, 3, {210, 192, 157});
   if (campaignDialogue && campaignDialogue->node == "mari_show") {
    const auto& actors = layer("entities")->objects;
    const auto singer = std::find_if(actors.begin(), actors.end(), [](const auto& actor) {
     return actor.name == "mari_bartender";
    });
    if (singer != actors.end()) {
     auto onStage = *singer;
     onStage.x = item.x - onStage.w / 2.f;
     onStage.y = item.y - onStage.h - 17.f;
     block(-18, -33, 40, 31, {193, 148, 97, 90});
     drawCharacter(onStage);
    }
    constexpr std::array<SDL_FPoint, 7> seats{{{-27, 11}, {-9, 15}, {12, 12}, {28, 17}, {-31, 26}, {3, 29}, {23, 31}}};
    const auto audience = dialogueIndex < 2 ? std::size_t(3) : seats.size();
    for (std::size_t i = 0; i < audience; ++i) {
     const auto seat = seats[i];
     block(seat.x, seat.y, 9, 7, {34, 29, 48});
     block(seat.x + 2, seat.y - 5, 5, 5, {83, 68, 84});
    }
   }
   break;
  }
 }
 void drawCampaignMarkers(SDL_Renderer* renderer) {
  if (!campaignMode()) return;
  for (const auto& item : layer("entities")->objects) {
   if (item.type != "campaign_action" || !objectActive(item)) continue;
   if (item.name != "altar" && std::hypot(item.x - x, item.y - y) > 85.f) continue;
   const bool note = campaignScript.at("notes").contains(item.name);
   const auto marker = screen(item.x - 3, item.y - 5, 6, 5);
   ui::fill(renderer, {marker.x, marker.y, marker.w, marker.h},
            note ? Color{201, 188, 148, 230} : Color{154, 127, 204, 230});
   const auto highlight = screen(item.x - 2, item.y - 5, 4, 1);
   ui::fill(renderer, {highlight.x, highlight.y, highlight.w, highlight.h}, {238, 215, 187, 240});
  }
 }
 int ringFrame(const Object& effect) const {
  if (!storyCondition(property(effect, "ring_condition", std::string()))) return 0;
  const float phase = std::fmod(idleTime, 2.4f);
  for (const float start : {.03f, .32f}) {
   const float age = phase - start;
   if (age >= 0.f && age < .24f) return 1 + std::min(int(age / .06f), 3);
  }
  return 0;
 }
 void drawRingVfx(SDL_Renderer* renderer) {
  const auto* effects = layer("ring_vfx");
  if (!effects || !effects->visible) return;
  const SDL_FRect viewport{0.f, 0.f, float(canvasW), float(canvasH)};
  for (const auto& effect : effects->objects) {
   if (!objectActive(effect) || !effect.art.body) continue;
   const auto dst = screen(effect.x, effect.y, effect.w, effect.h);
   if (!SDL_HasRectIntersectionFloat(&dst, &viewport)) continue;
   const SDL_FRect cell{effect.w * ringFrame(effect), 0.f, effect.w, effect.h};
   SDL_RenderTexture(renderer, effect.art.body, &cell, &dst);
  }
 }
 void drawDoorIndicators(SDL_Renderer* renderer) {
  const auto* lights = layer("lights");
  if (lights && lights->visible) for (const auto& lamp : lights->objects) {
   if (lamp.type != "entrance_indicator" || mapLightBrightness(lamp) <= 0.f) continue;
   const auto fill = [&](float dx, float dy, float w, float h, Color color) {
    const auto rect = screen(lamp.x + dx, lamp.y + dy, w, h);
    ui::fill(renderer, {rect.x, rect.y, rect.w, rect.h}, color);
   };
   const unsigned color = mapLightColor(lamp);
   const Color lens{Uint8(color >> 16), Uint8(color >> 8), Uint8(color)};
   fill(-5, -5, 10, 10, {23, 25, 27, 255});
   fill(-4, -4, 8, 8, {75, 68, 61, 255});
   fill(-3, -3, 6, 6, {35, 29, 27, 255});
   fill(-2, -2, 4, 4, lens);
   fill(-1, -2, 2, 1, {Uint8((lens.r + 255) / 2), Uint8((lens.g + 255) / 2),
                        Uint8((lens.b + 255) / 2), 255});
  }
  const auto* entities = layer("entities");
  if (!entities) return;
  for (const auto& door : entities->objects) {
   if (door.type != "door" || !objectActive(door) || !property(door, "electronic_indicator", false)) continue;
   const auto light = screen(door.x + door.w * (2.f / 32.f), door.y + door.h * (15.f / 32.f),
                             door.w / 32.f, door.h * (2.f / 32.f));
   const Color color = doorOpen(door) ? Color{102, 255, 146, 255} : Color{255, 102, 91, 255};
   ui::fill(renderer, {light.x, light.y, light.w, light.h}, color);
  }
 }
 void drawDarkness(SDL_Renderer* renderer) {
  if (!darknessChase) return;
  const auto& bounds = map.darkness->bounds;
  const float front = std::min(bounds.x + bounds.w, darknessFront());
  const float progress = darknessProgress();
  const float edge = std::min(bounds.x + bounds.w, front + std::lerp(3.2f, 5.3f, progress) * map.tile);
  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  const SDL_FColor opaque{.025f,.02f,.06f,.97f};
  const SDL_FColor transparent{.08f,.055f,.14f,0.f};
  const auto strip = [&](float left, float right, SDL_FColor start, SDL_FColor end) {
   if (right <= left) return;
   const auto rect = screen(left, bounds.y, right - left, bounds.h);
   const SDL_Vertex vertices[]{
       {{rect.x,rect.y}, start, {}}, {{rect.x+rect.w,rect.y}, end, {}},
       {{rect.x+rect.w,rect.y+rect.h}, end, {}}, {{rect.x,rect.y+rect.h}, start, {}}};
   constexpr int indices[]{0,1,2,0,2,3};
   SDL_RenderGeometry(renderer, nullptr, vertices, 4, indices, 6);
  };
  strip(bounds.x, front, opaque, opaque);
  strip(front, edge, opaque, transparent);
  auto* texture = map.darkness->tendrils;
  const float root = front - 2.f * map.tile;
  const float left = std::max(bounds.x, root);
  for (const auto& lane : tendrilLanes) {
   const auto pose = darknessTendril(lane, front, progress);
   if (pose.emergence <= 0.f || pose.tip.x <= left) continue;
   const float crop = (left - root) / (pose.tip.x - root) * tendrilWidth;
   const SDL_FRect src{float(tendrilWidth * pose.frame) + crop, 0.f, tendrilWidth - crop, float(tendrilHeight)};
   const auto dst = screen(left, pose.tip.y - tendrilHeight * .5f, pose.tip.x - left, float(tendrilHeight));
   SDL_SetTextureAlphaMod(texture, Uint8(std::lround(pose.emergence * 255.f)));
   SDL_RenderTexture(renderer, texture, &src, &dst);
  }
  SDL_SetTextureAlphaMod(texture, 255);
 }
 void outline(float a,float b,float w,float h,Uint8 r,Uint8 g,Uint8 bl){SDL_SetRenderDrawColor(app.renderer(),r,g,bl,255);auto d=screen(a,b,w,h);SDL_RenderRect(app.renderer(),&d);}
 float propDepth(const Object& prop) const {
  if (property(prop, "mount", std::string()) == "ceiling") return INFINITY;
  const bool sprite = prop.type == "sprite" || prop.type == "atlas_sprite";
  return prop.y + (sprite ? prop.h : 0.f) + property(prop, "depth_offset", 0.f);
 }
 void drawSpriteRoomFloor(SDL_Renderer* renderer) {
  const auto centered = [&](std::string_view label, float x, float y, Color color, TTF_Font* font) {
   const auto pos = screen(x, y, 0, 0);
   const auto width = text.measure(font, label);
   text.draw_line(renderer, font, label, std::round(pos.x - width / 2), pos.y, color);
  };
  if (const auto* signs = layer("signs")) for (const auto& sign : signs->objects) {
   if (!sign.visible) continue;
   const bool heading = sign.type == "heading";
   centered(localized(sign.name), sign.x, sign.y, heading ? pixel_ui::paper : pixel_ui::mutedPaper,
            heading ? text.body() : text.small());
  }
  for (const auto& trigger : layer("triggers")->objects) {
   if (trigger.type != "story_radio" || !trigger.visible) continue;
   const auto color = mapLightColor(trigger);
   const Color edge{Uint8(color >> 16), Uint8(color >> 8), Uint8(color)};
   const Color fill{Uint8(edge.r / 3), Uint8(edge.g / 3), Uint8(edge.b / 3)};
   const auto box = screen(trigger.x, trigger.y, trigger.w, trigger.h);
   const bool active = radio && radio->id == trigger.name;
   pixel_ui::panel(renderer, {box.x, box.y, box.w, box.h}, fill, active ? pixel_ui::paper : edge);
   centered(localized(property(trigger, "label", std::string())), trigger.x + trigger.w / 2,
            trigger.y + 8, pixel_ui::paper, text.small());
  }
 }
 void drawSpriteRoomComparisonHint(SDL_Renderer* renderer) {
  const auto label = localized(source_text("Compare heights"));
  auto* font = text.small();
  const float width = text.measure(font, label) + 32.f;
  const Rect box{std::floor((canvasW - width) / 2.f), 6.f, width, 18.f};
  pixel_ui::panel(renderer, box);
  pixel_ui::keycap(renderer, text, {box.x + 5.f, box.y + 2.f, 14.f, 14.f}, "C");
  text.draw_line(renderer, font, label, box.x + 23.f, box.y + 3.f, pixel_ui::paper);
 }
 void drawSpriteRoomComparison(SDL_Renderer* renderer) {
  constexpr std::array poses{
   std::pair{"Alpina", "Visual-Novel/characters/alpina/poses/thigh-up-n01-neutral.png"},
   std::pair{"Mari", "Visual-Novel/characters/mari/poses/thigh-up-n01-neutral.png"},
   std::pair{"Hoshi", "Visual-Novel/characters/hoshi/poses/thigh-up-n01-neutral.png"},
  };
  const float baseline = float(canvasH) - 19.f;
  const float columnWidth = float(canvasW) / poses.size();
  ui::fill(renderer, {0, 0, float(canvasW), float(canvasH)}, {29, 30, 39});
  for (float y = baseline - 30.f; y > 0.f; y -= 30.f)
   ui::fill(renderer, {0, y, float(canvasW), 1}, {40, 41, 52});
  ui::fill(renderer, {0, baseline, float(canvasW), 1}, {133, 119, 106});
  pixel_ui::keycap(renderer, text, {8, 8, 27, 14}, "Esc");

  auto* font = text.body();
  for (std::size_t i = 0; i < poses.size(); ++i) {
   const auto& [name, path] = poses[i];
   auto* texture = assets.texture(path);
   float width = 0, height = 0;
   if (!texture || !SDL_GetTextureSize(texture, &width, &height)) continue;
   const float center = std::round(columnWidth * (float(i) + .5f));
   const SDL_FRect destination{std::round(center - width / 2.f), baseline - height, width, height};
   SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
   SDL_RenderTexture(renderer, texture, nullptr, &destination);
   const auto label = std::string(localized(name)) + " · " + std::to_string(int(height)) + " px";
   text.draw_line(renderer, font, label, std::round(center - text.measure(font, label) / 2.f),
                  baseline + 3.f, pixel_ui::paper);
  }
 }
 void drawHoshiFarewell(SDL_Renderer* renderer) {
  const auto& scene = *hoshiFarewell;
  const SDL_FRect viewport{0.f, 0.f, float(canvasW), float(canvasH)};
  if (scene.artReady)
   hoshiFarewellArt.draw(renderer, viewport, scene.tick, scene.phase == FarewellPhase::Opening);
  if (campaignDialogue) {
   if (campaignDialogue->choosing) drawCampaignChoices(renderer);
   else drawPixelDialogue(renderer, dialogue[dialogueIndex]);
  } else if (scene.phase == FarewellPhase::Save) {
   drawNotice(renderer);
   pixel_ui::keycap(renderer, text, {float(canvasW) - 56.f, float(canvasH) - 28.f, 38.f, 14.f}, "Enter");
  }
 }
 bool toggleDarkness() {
  darknessEnabled = !darknessEnabled;
  return darknessEnabled;
 }
 void draw(bool showInterface = true){
  auto r=app.renderer();if(!canvas)return;
  const bool renderLighting = lighting && darknessEnabled;
  const bool useSceneLighting = renderLighting && !showInterface;
  cameraShake = darknessEnabled ? darknessShake() : SDL_FPoint{};
  SDL_Texture* previous=SDL_GetRenderTarget(r);
  SDL_SetRenderTarget(r,canvas);
  SDL_SetRenderDrawColor(r,0,0,0,255);
  SDL_RenderClear(r);
  if (hoshiFarewell) {
   drawHoshiFarewell(r);
   SDL_SetRenderTarget(r, previous);
   return;
  }
  for(auto& l:map.layers){if(!l.visible)continue;if(l.name=="props_depth"){if(spriteRoomMode())drawSpriteRoomFloor(r);drawCampaignStage(r);struct Item{float y;const Object* o;};std::vector<Item> items{{y,nullptr}};for(auto&o:l.objects)if((o.gid||o.type=="sprite"||o.type=="atlas_sprite")&&objectActive(o))items.push_back({propDepth(o),&o});if(auto e=layer("entities"))for(auto& o:e->objects)if(objectActive(o)&&(o.type=="door"||o.type=="pickup"||o.type=="character")&&!picked.count(key(o))&&!((dialogueBottomPortrait||!dialogueFullPortrait.empty())&&!dialogue.empty()&&o.name==dialogueActor))items.push_back({o.y+o.h+property(o,"depth_offset",0.f),&o});std::stable_sort(items.begin(),items.end(),[](auto&a,auto&b){return a.y<b.y;});for(auto& i:items)if(i.o){if(i.o->type=="door")drawDoor(*i.o);else if(i.o->type=="pickup") {auto path=property(*i.o,"sprite",std::string());if(path.empty())tile(26,i.o->x+(map.tile==16?4:8),i.o->y+4,float(map.tile/2),float(map.tile/2));else {auto tex=assets.texture("Mansion/"+path);float w=0,h=0;if(tex&&SDL_GetTextureSize(tex,&w,&h)){auto dst=screen(i.o->x+(i.o->w-w)/2,i.o->y+(i.o->h-h)/2,w,h);SDL_RenderTexture(r,tex,nullptr,&dst);}}}else if(i.o->type=="atlas_sprite") {auto& o=*i.o;unsigned first=property(o,"tileset_firstgid",0u);auto ts=std::find_if(map.tiles.begin(),map.tiles.end(),[&](const Tileset& t){return t.first==first;});if(ts!=map.tiles.end()){SDL_FRect src{property(o,"source_x",0.f),property(o,"source_y",0.f),property(o,"source_width",0.f),property(o,"source_height",0.f)};auto dst=screen(o.x,o.y,o.w,o.h);SDL_RenderTexture(r,ts->texture,&src,&dst);}}else if(i.o->type=="sprite")drawProp(*i.o);else if(i.o->type=="character")drawCharacter(*i.o);else tile(i.o->gid,i.o->x,i.o->y-i.o->h,i.o->w,i.o->h);}else if(showInterface)drawPlayer();} else if(l.type=="tilelayer"&&(l.name=="floor"||l.name=="carpets"||l.name=="walls"||l.name=="props_back"||l.name=="props_front"||l.name=="overhead")) {tiles(l); if (l.name == "props_back") drawPowerCable(r);} }
  drawCombatScene(r);
  drawEnemyShots(r);
  if(useSceneLighting){SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(r,0,0,0,75);auto d=screen(0,0,map.w*map.tile,map.h*map.tile);SDL_RenderFillRect(r,&d);if(auto l=layer("lights")) { for(auto&o:l->objects) {
   const float brightness = mapLightBrightness(o);
   if (brightness <= 0.f) continue;
   if(property(o,"window_beam",false)) {
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    for(int row=0;row<2;row++)for(int col=0;col<2;col++) {
     float bx=o.x-15+col*18-row*6, by=o.y+4+row*25;
     auto a=screen(bx,by,1,1),b=screen(bx+14,by,1,1),c=screen(bx+9,by+21,1,1),d=screen(bx-5,by+21,1,1);
     SDL_Vertex v[4]={{{a.x,a.y},{0.25f,0.45f,0.7f,0.30f},{0,0}},{{b.x,b.y},{0.25f,0.45f,0.7f,0.30f},{0,0}},{{c.x,c.y},{0.25f,0.45f,0.7f,0.30f},{0,0}},{{d.x,d.y},{0.25f,0.45f,0.7f,0.30f},{0,0}}};
     const int ix[6]={0,1,2,0,2,3};SDL_RenderGeometry(r,nullptr,v,4,ix,6);
    }
   }
   const unsigned color=mapLightColor(o);float radius=property(o,"radius",100.f),intensity=property(o,"intensity",0.5f)*brightness;SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_ADD);for(int j=8;j>0;--j){float rad=radius*j/8;SDL_SetRenderDrawColor(r,(color>>16)&255,(color>>8)&255,color&255,Uint8(std::clamp(int(intensity*5),0,255)));for(int yy=-int(rad);yy<=int(rad);yy+=2){float half=std::sqrt(std::max(0.f,rad*rad-yy*yy));auto a=screen(o.x-half,o.y+yy,half*2,2);SDL_RenderFillRect(r,&a);}}} } SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);}
  drawMemoryDrops(r);
  drawStoryFixtures(r);
  if (useSceneLighting) drawVignette(r);
  if (darknessEnabled) drawDarkness(r);
  if (renderLighting && showInterface) {
   if (rgbLighting && !drawRgbLighting(r)) {
    SDL_LogWarn(SDL_LOG_CATEGORY_RENDER, "Cannot apply RGB lighting: %s", SDL_GetError());
    rgbLighting = false;
   }
   if (!rgbLighting) drawPlayerLight(r);
  }
  drawRingVfx(r);
  drawDoorIndicators(r);
  if (!showInterface) {
   SDL_SetRenderTarget(r, previous);
   return;
  }
  if (spriteRoomComparison) {
   drawSpriteRoomComparison(r);
   SDL_SetRenderTarget(r, previous);
   return;
  }
  if (artwork) {
   drawArtwork(r);
   SDL_SetRenderTarget(r, previous);
   return;
  }
  const bool interactionVisible = dialogue.empty() && !repairs.active() && !shop && !inventoryPanel &&
                                  !darknessChase && !stairTransition;
  if (interactionVisible) {
   drawCampaignMarkers(r);
   if (spriteRoomMode()) drawSpriteRoomComparisonHint(r);
  }
  const auto* dialogueHint = interactionVisible ? nearbyDialogue() : nullptr;
  if (dialogueHint) drawDialogueHint(r, *dialogueHint);
  if(grid)for(int yy=0;yy<map.h;yy++)for(int xx=0;xx<map.w;xx++)outline(xx*map.tile,yy*map.tile,float(map.tile),float(map.tile),100,100,100);if(coll){if(auto l=layer("collision"))for(auto&o:l->objects)if(collisionActive(o))outline(o.x,o.y,o.w,o.h,255,50,50);outline(x-map.footW/2.f,y-map.footH,float(map.footW),float(map.footH),255,255,0);}if(debug)for(auto n:{"entities","triggers","spawns"})if(auto l=layer(n))for(auto&o:l->objects)outline(o.x-3,o.y-3,std::max(o.w,6.f),std::max(o.h,6.f),50,220,255);
  if(stats)text.draw_line(r,text.small(),map.name+"  x="+std::to_string(int(x))+" y="+std::to_string(int(y))+" FPS="+std::to_string(int(fps))+" mouse="+std::to_string(int(app.frame().mouseX))+","+std::to_string(int(app.frame().mouseY))+" cam="+std::to_string(int(camx()))+","+std::to_string(int(camy())),5,5,{255,255,255,255});
  if (mansionInspection()) drawMansionInspection(r, dialogueHint != nullptr);
  else if (messageTime > 0 && !message.empty() && dialogue.empty() && !shop) drawNotice(r);
  drawDialogue(r);
  drawCombatHud(r);
  drawStairUi(r);
  drawProgressHud(r);
  if (progressHudVisible()) {
   auto label = localizedFormat(source_text("Stars {0}"), {std::to_string(repairs.memory_stars())});
   if (courtyardMode() && courtyard().hasTea) label += localized(source_text("  ·  Tea [T]"));
   auto* font = text.small();
   const float width = text.measure(font, label) + 10.f;
   const Rect box{float(canvasW) - width - 8.f, 45.f, width, 16.f};
   pixel_ui::panel(r, box);
   text.draw_line(r, font, label, box.x + 5, box.y + 1, {250, 212, 148, 255});
  }
  drawProvisionsHud(r);
  drawRadio(r);
  drawShop(r);
  drawLanguageMenu(r);
  if (inventoryPanel) inventoryPanel->draw(r, text, locale, app.frame(), repairs.inventory());
  if (campaignMode()) {
   if (campaignJournal) drawCampaignJournal(r);
   else if (const auto ending = campaignEnding(); !ending.empty()) drawCampaignEnding(r, ending);
   else if (dialogue.empty() && !shop && !inventoryPanel && !languageMenu) {
    const auto hint = courtyard().has_radio() && !plot("radio_intro") ? source_text("C · Radio       J · Journal") : source_text("J · Journal");
    text.draw_line(r, text.small(), localized(hint), 8, float(canvasH) - 15, pixel_ui::amber);
   }
  }
  if (hoshiReveal > 0.f)
   ui::fill(r, {0, 0, float(canvasW), float(canvasH)}, {0, 0, 0, Uint8(hoshiReveal / .65f * 255.f)});
  SDL_SetRenderTarget(r,previous);
 }
};
Exploration::Exploration(App& app, Assets& assets, TextRenderer& text, Audio& audio,
                         Localization& locale, std::string_view windowTitle, int width, int height,
                         bool hoshiFullBody)
    : p_(std::make_unique<Impl>(app, assets, text, audio, locale, windowTitle, width, height, hoshiFullBody)) {}
Exploration::~Exploration() = default;
bool Exploration::init(const std::string& spawn, MansionLayout layout) {
 p_->groundRoom = layout == MansionLayout::Courtyard ? courtyardRoom : mansionRoom;
 p_->repairs.load(save_path(layout), p_->courtyardMode());
 p_->repairsLoaded = true;
 const bool upstairsHall = p_->courtyardMode() && spawn == "upper_landing";
 return p_->canvas && p_->load(upstairsHall ? "mansion_courtyard_attic_320" : p_->groundRoom, spawn);
}
bool Exploration::init_sprite_room() {
 p_->groundRoom = spriteRoom;
 p_->repairs.open_empty({}, false);
 p_->repairsLoaded = false;
 p_->lighting = false;
 return p_->canvas && p_->load(spriteRoom, "start");
}
bool Exploration::self_test_sprite_room(const std::string& screenshots) {
 const auto fail = [](std::string_view step) {
  std::cerr << "Sprite room: " << step << '\n';
  return false;
 };
 if (!p_->spriteRoomMode()) return fail("room did not load");
 if (!screenshots.empty()) {
  std::error_code error;
  fs::create_directories(screenshots, error);
  if (error) return fail("could not create screenshot directory");
 }
 const auto capture = [&](std::string_view label) {
  if (screenshots.empty()) return true;
  p_->app.begin_frame();
  draw();
  p_->app.end_frame();
  return p_->app.screenshot((fs::path(screenshots) / (std::string(label) + ".png")).string());
 };
 std::array<bool, SDL_SCANCODE_COUNT> keys{};
 const auto press = [&](SDL_Scancode key, float duration = .03f) {
  keys[key] = true;
  p_->update(duration, keys.data());
  keys[key] = false;
  p_->update(0.f, keys.data());
 };

 if (!capture("room")) return fail("room screenshot");
 const SDL_FPoint start{p_->x, p_->y};
 press(SDL_SCANCODE_C);
 if (!p_->spriteRoomComparison || !has_open_panel()) return fail("open the height comparison with C");
 press(SDL_SCANCODE_RIGHT, .14f);
 if (p_->x != start.x || p_->y != start.y) return fail("walking while comparing heights");
 if (!capture("comparison")) return fail("height comparison screenshot");
 press(SDL_SCANCODE_ESCAPE);
 if (p_->spriteRoomComparison || has_open_panel()) return fail("close the height comparison with Escape");
 const auto& actors = p_->layer("entities")->objects;
 if (actors.size() != 7) return fail("expected seven character stations");
 const std::map<std::string_view, float> thighUpHeights{
   {"hoshi_thigh_up", 210.f}, {"mari_thigh_up", 230.f}, {"alpina_thigh_up", 240.f},
 };
 std::size_t thighUpStations = 0;
 std::set<std::string> seen;
 for (const auto& actor : actors) {
  const auto feet = p_->characterFeet(actor);
  p_->x = feet.x;
  p_->y = feet.y + 26.f;
  if (p_->blocked(p_->x, p_->y)) return fail(actor.name);
  press(SDL_SCANCODE_UP, .14f);
  press(SDL_SCANCODE_RETURN);
  if (p_->dialogueActor != actor.name || p_->dialogue.size() < 2) return fail(actor.name);
  const auto expectedHeight = thighUpHeights.find(actor.name);
  const bool thighUp = expectedHeight != thighUpHeights.end();
  if (thighUp) {
   ++thighUpStations;
   if (p_->dialogue.size() != 5) return fail(actor.name + ": expected five thigh-up poses");
  }
  if (!capture(actor.name)) return fail("dialogue screenshot");
  while (!p_->dialogue.empty()) {
   const auto& line = p_->dialogue.at(p_->dialogueIndex);
   const auto& path = line.pose.empty() ? line.portrait : line.pose;
   auto* texture = p_->dialogueTexture(path);
   if (!texture || (!line.pose.empty() && p_->dialoguePoseTexture(path) != texture)) return fail(path);
   const bool firstUse = seen.insert(path).second;
   if (thighUp) {
    float width = 0, height = 0;
    if (!firstUse || line.pose.find("/poses/thigh-up-") == std::string::npos ||
        !SDL_GetTextureSize(texture, &width, &height) || width > 224.f || height != expectedHeight->second)
     return fail(path + ": invalid thigh-up pose");
    if (p_->dialogueIndex > 0 && !capture(actor.name + "-" + std::to_string(p_->dialogueIndex + 1)))
     return fail("thigh-up pose screenshot");
   }
   press(SDL_SCANCODE_RETURN);
  }
 }
 if (thighUpStations != thighUpHeights.size()) return fail("expected a thigh-up station for each character");

 if (p_->radioScripts.size() != 11) return fail("expected eleven radio zones");
 for (const auto& zone : p_->layer("triggers")->objects) {
  p_->x = zone.x + zone.w / 2;
  p_->y = zone.y - 3;
  p_->update(0.f, keys.data());
  press(SDL_SCANCODE_DOWN, .14f);
  if (!p_->radio || p_->radio->id != zone.name) return fail(zone.name);
  const auto& card = p_->radioScripts.at(zone.name);
  if (!p_->dialogueTexture(card.portrait)) return fail(card.portrait);
  seen.insert(card.portrait);
  if (zone.name.ends_with("_01") && !capture(zone.name)) return fail("radio screenshot");
  p_->update(card.seconds + .01f, keys.data());
  p_->update(0.f, keys.data());
  if (p_->radio) return fail("standing on a pad restarted its broadcast");
  press(SDL_SCANCODE_UP, .14f);
  press(SDL_SCANCODE_DOWN, .14f);
  if (!p_->radio || p_->radio->id != zone.name) return fail("re-entering a pad did not replay it");
 }
 if (seen.size() != 59) return fail("expected all 59 dialogue textures");
 return true;
}
bool Exploration::start_campaign(MansionLayout layout, const fs::path& save, bool newGame, bool withPrologue) {
 p_->groundRoom = layout == MansionLayout::Courtyard ? courtyardRoom : mansionRoom;
 if (newGame) p_->repairs.open_empty(save, p_->courtyardMode());
 else if (p_->repairs.load(save, p_->courtyardMode()) != SaveStatus::Ready) return false;
 p_->repairsLoaded = true;
 if (p_->courtyardMode() && (newGame || p_->courtyard().storyCampaign)) {
  if (!p_->loadCampaignScript()) return false;
  if (!p_->courtyard().storyCampaign) {
   auto next = p_->courtyard();
   next.storyCampaign = true;
   if (withPrologue && p_->novelScenes.is_object()) next.novel = NovelPosition{"prologue", 0};
   if (!p_->commitCourtyard(std::move(next))) return false;
  }
 }
 const auto spawn = p_->courtyardMode() ? (newGame ? "start" : "") : "mari_wing_entrance";
 if (!p_->canvas || !p_->load(p_->groundRoom, spawn)) return false;
 return !newGame || p_->repairs.save();
}
bool Exploration::init_preview(MansionLayout layout) {
 p_->groundRoom = layout == MansionLayout::Courtyard ? courtyardRoom : mansionRoom;
 p_->repairs.open_empty({}, p_->courtyardMode());
 return p_->canvas && p_->load(p_->groundRoom, p_->courtyardMode() ? "yard" : "mari_wing_entrance");
}
void Exploration::update(float dt) {
 p_->refreshMap();
 p_->update(dt, SDL_GetKeyboardState(nullptr));
}
void Exploration::draw(bool showInterface) { p_->draw(showInterface); }
bool Exploration::toggle_darkness() { return p_->toggleDarkness(); }
bool Exploration::has_open_panel() const {
 return p_->languageMenu || !p_->dialogue.empty() || p_->shop || p_->inventoryPanel ||
        p_->artwork || p_->hoshiFarewell || p_->spriteRoomComparison || p_->campaignJournal || !p_->campaignEnding().empty();
}
bool Exploration::campaign_exit_requested() const { return p_->campaignExit; }
std::optional<NovelScene> Exploration::novel_scene(std::optional<NovelPosition> position) const {
 if (!p_->campaignMode() || p_->campaignDialogue) return {};
 const auto& scenes = p_->novelScenes;
 if (!scenes.is_object()) return {};
 if (!position) position = p_->courtyard().novel;
 if (!position) {
  const auto ending = p_->campaignEnding();
  if (ending.empty()) return {};
  const auto& node = p_->campaignScript.at("scenes").at(ending);
  if (!node.contains("epilogue")) return {};
  position = NovelPosition{node.at("epilogue").get<std::string>(), 0};
 }
 const auto node = scenes.find(position->scene);
 if (node == scenes.end()) return {};
 const auto hasFlag = [&](std::string_view flag) { return p_->plot(flag); };
 NovelScene scene;
 scene.lines = story_lines(*node, hasFlag);
 if (scene.lines.empty()) return {};
 position->line = std::min(position->line, scene.lines.size() - 1);
 scene.position = std::move(*position);
 scene.background = node->value("background", std::string());
 scene.next = node->value("next", std::string());
 scene.exit = node->value("exit", std::string("title")) == "mansion" ? NovelScene::Exit::Mansion : NovelScene::Exit::Title;
 scene.choices = story_choices(*node, hasFlag);
 return scene;
}

bool Exploration::save_novel_position(std::optional<NovelPosition> position) {
 if (!p_->campaignMode()) return false;
 auto next = p_->courtyard();
 next.novel = std::move(position);
 return p_->commitCourtyard(std::move(next));
}

std::string_view Exploration::map_name() const { return p_->map.name; }
bool Exploration::reload_map() { return p_->refreshMap(true); }
void Exploration::sync_keys() {
 int count = 0;
 const auto* keys = SDL_GetKeyboardState(&count);
 std::copy_n(keys, std::min(count, int(SDL_SCANCODE_COUNT)), p_->keys);
}
bool Exploration::Impl::selfTestHallShadows() {
 idleTime=0.f;
 if(!load(map.name,"start"))return false;

 auto renderer=app.renderer();
 using Surface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>;
 auto renderActor=[&](const Object& actor) {
  const auto dst=screen(actor.x-6,actor.y-6,actor.w+12,actor.h+12);
  const SDL_Rect sample{int(dst.x),int(dst.y),int(dst.w),int(dst.h)};
  auto target=SDL_GetRenderTarget(renderer);
  SDL_SetRenderTarget(renderer,canvas);
  SDL_SetRenderDrawColor(renderer,0,0,0,0);
  SDL_RenderClear(renderer);
  drawCharacter(actor);
  Surface raw(SDL_RenderReadPixels(renderer,&sample),SDL_DestroySurface);
  SDL_SetRenderTarget(renderer,target);
  return Surface(raw?SDL_ConvertSurface(raw.get(),SDL_PIXELFORMAT_RGBA32):nullptr,SDL_DestroySurface);
 };
 auto maxAlpha=[](const Surface& image) {
  if(!image)return -1;
  const auto* pixels=static_cast<const Uint8*>(image->pixels);
  int alpha=0;
  for(int row=0;row<image->h;++row)for(int col=0;col<image->w;++col)
   alpha=std::max(alpha,int(pixels[row*image->pitch+col*4+3]));
  return alpha;
 };
 const auto hasRedEyes = [](const Surface& image) {
  if (!image) return false;
  const auto* pixels = static_cast<const Uint8*>(image->pixels);
  for (int row = 0; row < image->h; ++row) for (int col = 0; col < image->w; ++col) {
   const auto* pixel = pixels + row * image->pitch + col * 4;
   if (pixel[3] && pixel[0] > 100 && pixel[0] > 2 * pixel[1]) return true;
  }
  return false;
 };

 int shadows=0;
 for(const auto& actor:layer("entities")->objects) {
  if(actor.combat)return false;
  if(!property(actor,"mansion_patrol",false))continue;
  ++shadows;
  const auto feet=characterFeet(actor);
  if(!actor.visible||property(actor,"solid",true)||
     property(actor,"patrol_min_x",0.f)<256.f||
     property(actor,"patrol_max_x",0.f)+actor.w>512.f||
     actor.y<192.f||actor.y+actor.h>368.f)return false;

  y=feet.y;
  x=feet.x+78.f;resetCamera();
  if(maxAlpha(renderActor(actor))!=255 || !actor.art.eyes || !hasRedEyes(renderActor(actor)))return false;
  auto masked = actor;
  masked.props["eyes_visible"] = false;
  if (maxAlpha(renderActor(masked)) != 255 || hasRedEyes(renderActor(masked))) return false;
  x=feet.x+48.f;
  const int partial=maxAlpha(renderActor(actor));
  if(partial<120||partial>136)return false;
  x=feet.x;resetCamera();
  if(maxAlpha(renderActor(actor))!=0)return false;

  const float before=actor.x;
  idleTime+=.1f;
  updatePatrols();
  if(actor.x==before||maxAlpha(renderActor(actor))!=0)return false;
  x=characterFeet(actor).x+78.f;resetCamera();
  if(maxAlpha(renderActor(actor))!=255)return false;
 }
 return shadows==10;
}
bool Exploration::self_test_strike() {
 // Keep the player sprite pixel probes clear of actors drawn in front of Max.
 for(auto& actor:p_->layer("entities")->objects)
  if(property(actor,"mansion_patrol",false))actor.visible=false;
 const std::array directions={SDL_SCANCODE_DOWN,SDL_SCANCODE_UP,SDL_SCANCODE_LEFT,SDL_SCANCODE_RIGHT};
 const std::array<SDL_Point,4> highlights={{{41,51},{29,9},{8,23},{56,23}}};
 const std::array times={0.f,0.08f,0.15f,0.22f,0.30f,0.36f};
 const float x=p_->x,y=p_->y;
 auto renderer=p_->app.renderer();
 p_->lighting=false;
 for(int dir=0;dir<4;++dir) {
  bool keys[SDL_SCANCODE_COUNT]{};
  keys[directions[dir]]=true;
  keys[SDL_SCANCODE_SPACE]=true;
  p_->update(0.01f,keys);
  if(p_->dir!=dir||p_->strikeFrame()!=0||p_->moving||p_->x!=x||p_->y!=y)return false;
  keys[directions[dir]]=false;
  keys[directions[dir^1]]=true;
  for(size_t frame=1;frame<times.size();++frame) {
   p_->update(times[frame]-times[frame-1],keys);
   if(p_->dir!=dir||p_->strikeFrame()!=int(frame)||p_->x!=x||p_->y!=y)return false;
   if(frame!=2)continue;
   p_->app.begin_frame();
   p_->draw();
   auto target=SDL_GetRenderTarget(renderer);
   SDL_SetRenderTarget(renderer,p_->canvas);
   std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(
       SDL_RenderReadPixels(renderer,nullptr),SDL_DestroySurface);
   SDL_SetRenderTarget(renderer,target);
   if(!image)return false;
   const float unit=p_->map.tile==32?2.f:1.f;
   const auto dst=p_->screen(std::round(x)-32*unit,std::round(y)-45*unit,64*unit,64*unit);
   auto pixelMatches=[&](SDL_Point pos,SDL_Color colour) {
    SDL_Color actual{};
    return SDL_ReadSurfacePixel(image.get(),int(dst.x+pos.x*unit),int(dst.y+pos.y*unit),
                                &actual.r,&actual.g,&actual.b,&actual.a)
        &&actual.r==colour.r&&actual.g==colour.g&&actual.b==colour.b;
   };
   if(!pixelMatches(highlights[dir],{224,245,255,255}))return false;
   if(p_->map.playerMana&&dir==3&&!pixelMatches({46,26},{210,152,106,255}))return false;
  }
  keys[directions[dir^1]]=false;
  p_->update(0.06f,keys);
  p_->update(0.03f,keys);
  if(p_->strikeFrame()!=-1||p_->moving)return false;
  keys[SDL_SCANCODE_SPACE]=false;
  p_->update(0.f,keys);
 }
 bool keys[SDL_SCANCODE_COUNT]{};
 keys[SDL_SCANCODE_RIGHT]=true;
 p_->update(0.02f,keys);
 if(p_->strikeFrame()!=-1||!p_->moving||p_->x<=x)return false;
 if(!p_->selfTestHallShadows()) {
  std::cerr<<"Hall shadows self-test failed\n";
  return false;
 }
 return true;
}
namespace {
struct TestRepairSave {
 fs::path directory = fs::temp_directory_path() / ("locked-hoshi-test-" + std::to_string(SDL_GetPerformanceCounter()));
 TestRepairSave() {
  if (!fs::create_directory(directory)) directory.clear();
 }
 ~TestRepairSave() {
  if (directory.empty()) return;
  std::error_code error;
  fs::remove_all(directory, error);
 }
};
}

bool Exploration::self_test_stairs(const std::string& screenshots) {
 const TestRepairSave save;
 if (p_->map.name != courtyardRoom || save.directory.empty()) return false;
 p_->repairs.load(save.directory / "campaign.json", true);
 constexpr auto upperFloor = "mansion_courtyard_attic_320";
 constexpr float dt = 1.f / 30.f;
 std::array<bool, SDL_SCANCODE_COUNT> keys{};
 if (!p_->load(courtyardRoom, "from_attic_west")) return false;
 const auto* locked = p_->stairAt(14.f);
 if (!locked || !p_->stairLocked(*locked)) return false;
 keys[SDL_SCANCODE_A] = true;
 for (int i = 0; i < 20 && !p_->stairTransition; ++i) p_->update(dt, keys.data());
 keys[SDL_SCANCODE_A] = false;
 if (p_->stairTransition || p_->x < locked->x + locked->w - 10.f || p_->messageTime <= 0.f) return false;
 auto progress = p_->courtyard();
 progress.litSections.insert("west_stairs_landing");
 if (!p_->commitCourtyard(std::move(progress))) return false;
 p_->message.clear();
 p_->messageTime = 0.f;

 const auto flight = [&](const char* clip, const char* destination, const char* arrival, bool reverse) {
  const auto* stair = p_->stairAt(14.f);
  const auto profile = p_->stairFlight(stair);
  if (!profile || p_->stairLocked(*stair) || p_->blocked(p_->x, p_->y)) return false;
  const int direction = property(*stair, "direction", 0);
  const auto forward = direction < 0 ? SDL_SCANCODE_A : SDL_SCANCODE_D;
  const auto backward = direction < 0 ? SDL_SCANCODE_D : SDL_SCANCODE_A;
  const auto directory = fs::path(screenshots) / clip;
  if (!screenshots.empty()) fs::create_directories(directory);
  int frame = 1000;
  const auto capture = [&] {
   if (screenshots.empty()) return true;
   p_->app.begin_frame();
   draw();
   auto* renderer = p_->app.renderer();
   auto* target = SDL_GetRenderTarget(renderer);
   SDL_SetRenderTarget(renderer, p_->canvas);
   std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(
       SDL_RenderReadPixels(renderer, nullptr), SDL_DestroySurface);
   SDL_SetRenderTarget(renderer, target);
   if (!image) return false;
   std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> rgba(
       SDL_ConvertSurface(image.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
   return rgba && stbi_write_png((directory / (std::to_string(frame++) + ".png")).string().c_str(),
                                 rgba->w, rgba->h, 4, rgba->pixels, rgba->pitch);
  };
  p_->floorNotice = 0.f;
  for (int i = 0; i < 10; ++i) if (!capture()) return false;
  const float baseY = p_->y;
  const float rise = float(profile->steps * profile->stepHeight);
  float height = 0.f;
  for (int i = 0; i < 100 && !p_->stairTransition; ++i) {
   keys[forward] = true;
   p_->update(dt, keys.data());
   const float next = p_->stairSurfaceOffset(*stair, *profile);
   if (p_->y != baseY || p_->blocked(p_->x, p_->y) || (next-height)*direction < 0.f ||
       !capture()) return false;
   height = next;
   if (reverse && std::abs(height) >= rise/2.f) {
    keys[forward] = false;
    const float stoppedX = p_->x;
    if (!p_->blocked(stoppedX, stair->y + p_->map.footH) ||
        !p_->blocked(stoppedX, stair->y + stair->h)) return false;
    for (int pause = 0; pause < 5; ++pause) {
     p_->update(dt, keys.data());
     if (p_->moving || p_->x != stoppedX || !capture()) return false;
    }
    keys[backward] = true;
    for (int step = 0; step < 8; ++step) {
     p_->update(dt, keys.data());
     if (p_->stairTransition || !capture()) return false;
    }
    keys[backward] = false;
    if ((stoppedX-p_->x)*direction < profile->pitch() ||
        std::abs(p_->stairSurfaceOffset(*stair, *profile)) >= std::abs(height)) return false;
    height = p_->stairSurfaceOffset(*stair, *profile);
    reverse = false;
   }
  }
  keys[forward] = false;
  if (!p_->stairTransition || !p_->stairTransition->walk || height != direction*rise) return false;
  for (int i = 0; p_->stairTransition && i < 30; ++i) {
   p_->update(dt, keys.data());
   if (p_->blocked(p_->x, p_->y) || !capture()) return false;
  }
  if (p_->stairTransition || p_->map.name != destination || p_->dir != (direction < 0 ? 2 : 3)) return false;
  const auto& spawns = p_->layer("spawns")->objects;
  const auto spawn = std::find_if(spawns.begin(), spawns.end(), [&](const Object& o) { return o.name == arrival; });
  if (spawn == spawns.end() || p_->x != spawn->x || p_->y != spawn->y || p_->stairAt(0.f)) return false;
  for (int i = 0; i < 14; ++i) if (!capture()) return false;
  return true;
 };
 if (p_->load(courtyardRoom, "from_attic") && flight("walnut-up", upperFloor, "from_living", false) &&
     flight("walnut-down", courtyardRoom, "from_attic", false) &&
     p_->load(courtyardRoom, "from_attic_west") && flight("stone-up", upperFloor, "from_west", false) &&
     flight("stone-down", courtyardRoom, "from_attic_west", true)) return true;
 std::cerr << "Stair test failed at " << p_->map.name << " (" << p_->x << ", " << p_->y << ")\n";
 return false;
}

bool Exploration::self_test_story() {
 const TestRepairSave save;
 const auto path = save.directory / "story.json";
 const auto fail = [](std::string_view step) {
  std::cerr << "Campaign story: " << step << '\n';
  return false;
 };
 if (save.directory.empty() || !start_campaign(MansionLayout::Courtyard, path, true)) return fail("new game");

 std::array<bool, SDL_SCANCODE_COUNT> keys{};
 const auto press = [&](SDL_Scancode key) {
  keys[key] = true;
  p_->update(.03f, keys.data());
  keys[key] = false;
  p_->update(0.f, keys.data());
 };
 const auto finish = [&](std::initializer_list<std::string_view> branches = {}) {
  auto branch = branches.begin();
  for (int step = 0; p_->campaignDialogue && step < 80; ++step) {
   if (const auto& session = *p_->campaignDialogue; session.choosing) {
    if (branch == branches.end()) return false;
    const auto selected = std::find_if(session.options.begin(), session.options.end(),
        [&](const auto& option) { return option.second == *branch; });
    if (selected == session.options.end()) return false;
    const auto index = std::size_t(selected - session.options.begin());
    while (p_->campaignDialogue->selected != index) press(SDL_SCANCODE_DOWN);
    ++branch;
   }
   press(SDL_SCANCODE_RETURN);
  }
  return !p_->campaignDialogue && branch == branches.end();
 };
 const auto find = [&](std::string_view id) -> Object* {
  auto& entities = p_->layer("entities")->objects;
  const auto object = std::find_if(entities.begin(), entities.end(), [&](const auto& entry) { return entry.name == id; });
  return object == entities.end() ? nullptr : &*object;
 };
 const auto use = [&](std::string_view id) {
  const auto* object = find(id);
  if (!object || !p_->objectActive(*object)) return false;
  const float cx = object->x + object->w / 2.f, cy = object->y + object->h / 2.f;
  for (const auto offset : {SDL_FPoint{0, 0}, SDL_FPoint{0, 8}, SDL_FPoint{-8, 0}, SDL_FPoint{8, 0}, SDL_FPoint{0, -8}}) {
   p_->x = cx + offset.x;
   p_->y = cy + offset.y;
   if (p_->inspectionTarget() != object) continue;
   press(SDL_SCANCODE_E);
   return true;
  }
  return false;
 };
 const auto talk = [&](std::string_view id) {
  auto* actor = find(id);
  if (!actor || !p_->objectActive(*actor)) return false;
  p_->beginDialogue(*actor);
  return bool(p_->campaignDialogue);
 };
 for (const auto* id : {"operating_payphone", "library_radio"}) {
  const auto* station = find(id);
  if (!station || p_->blocked(station->x + station->w / 2.f, station->y + station->h / 2.f))
   return fail("reach both call stations on the floor");
 }
 const auto* operatingDoor = find("operating_anteroom");
 if (!operatingDoor || p_->doorOpen(*operatingDoor) || !p_->storyCondition("payphone_call_pending") ||
     !use("operating_payphone") || p_->dialogue.empty() || p_->storyCondition("payphone_call_pending"))
  return fail("answer the ringing payphone while the operating room door is closed");
 press(SDL_SCANCODE_ESCAPE);
 if (p_->doorOpen(*operatingDoor) || !p_->storyCondition("payphone_call_pending") || !use("operating_payphone"))
  return fail("keep the door closed and retry the interrupted payphone call");
 press(SDL_SCANCODE_RETURN);
 HoshiRepairs restored;
 if (!p_->dialogue.empty() || !p_->doorOpen(*operatingDoor) || p_->storyCondition("payphone_call_pending") ||
     !p_->storyCondition("library_call_pending") || restored.load(path, true) != SaveStatus::Ready ||
     !restored.courtyard_progress().completedScenes.contains(payphoneCall))
  return fail("save the answered phone while leaving the library call available");
 if (!use("library_radio") || !p_->campaignDialogue || !p_->campaignDialogue->radio ||
     !finish({"radio_question"}) || !p_->plot("questioned_alpina")) return fail("radio answer");
 if (!talk("npc_redhead") || !finish() || !p_->courtyard().metHoshi) return fail("unexpected meeting");
 if (!use("panel_1") || !use("panel_2") || p_->courtyard().power != MansionPower::BothPanels)
  return fail("existing switches and front door");
 if (!talk("npc_alpina") || !finish({"hut_refuse"}) || !p_->plot("altar_open") || !p_->plot("refused_hut"))
  return fail("hut branch");
 if (!use("alpina_note") || !finish() || !p_->plot("read_alpina_note")) return fail("note and journal");
 press(SDL_SCANCODE_J);
 if (!p_->campaignJournal || p_->campaignNotes().size() != 1) return fail("journal");
 press(SDL_SCANCODE_ESCAPE);

 auto next = p_->courtyard();
 next.cabinetMoved = true;
 next.litSections = {"kitchen_preparation", "kitchen_center", "kitchen_passage", "west_stairs_landing",
                     "upper_west_stairs_landing", "hoshi_workbench", "hoshi_bed"};
 if (!p_->commitCourtyard(next) || !p_->load(courtyardUpstairs, "start")) return fail("upstairs");
 p_->update(.03f, keys.data());
 if (p_->hoshiFarewell) return fail("leave Hoshi's room intact before the sacrifice");
 if (!talk("hoshi_upstairs") || !finish({"hoshi_refuse"}) || !p_->plot("plan_hoshi") ||
     !use("artifact_hoshi") || !finish({"leave_hoshi"}) || !p_->plot("know_hoshi")) return fail("Hoshi history and proposal");
 if (!talk("npc_mari") || !finish() || !p_->courtyard().hasMariKey) return fail("Mari introduction");
 p_->repairs.set_memory_orbs(5);
 if (!use("mari_bed_station") || !finish({"room_mari_bed_done"}) ||
     !use("mari_music_station") || !finish({"room_mari_music_done"}) ||
     !p_->mariRoomReady() || p_->repairs.memory_orbs() != 3 ||
     !use("artifact_mari") || !finish({"leave_mari"})) return fail("Mari restoration and history");
 if (!p_->load(courtyardRoom, "hall") || !talk("mari_bartender") || !finish({"mari_refuse"}))
  return fail("Mari proposal");
 p_->repairs.set_memory_orbs(5);
 if (!use("hall_studio") || !finish({"build_hoshi_done"}) ||
     !use("hall_studio") || !finish({"hoshi_memory_wait"}) || p_->plot("memory_hoshi") ||
     !use("hall_studio") || !finish({"hoshi_memory_done"}) || !use("hall_studio") || !finish() || !p_->plot("date_hoshi"))
  return fail("photo studio, refusal to rewrite and Hoshi date");
 p_->repairs.set_memory_orbs(5);
 if (!use("hall_stage") || !finish({"build_stage_done"}) || !use("hall_bar") || !finish({"build_bar_done"}) ||
     !use("hall_stage") || !finish({"mari_memory_done"}) || !use("hall_stage") || !finish() ||
     !use("hall_bar") || !finish() || !p_->plot("date_mari") || !p_->plot("date_hoshi"))
  return fail("stage, bar, concert and Mari date");
 draw();
 const auto bothDates = p_->courtyard();
 for (const auto& [vow, ending] : {std::pair{"hoshi_vow", "ending_hoshi"}, std::pair{"mari_vow", "ending_mari"}}) {
  if (!p_->commitCourtyard(bothDates) || !use("altar") || !finish({vow, ending}) ||
      p_->campaignEnding() != ending) return fail("romantic ending");
 }
 if (!p_->commitCourtyard(bothDates) || !p_->load(courtyardUpstairs, "start") ||
     !use("artifact_hoshi") || !finish({"take_hoshi"}) ||
     !use("artifact_mari") || !finish({"take_mari"}) ||
     !p_->load(courtyardRoom, "altar")) return fail("bring both artifacts to the altar");
 const auto beforeOfferings = p_->courtyard();
 if (!use("altar") || !finish({"confirm_offer_hoshi", "defer_offering"}) ||
     !p_->plot("has_hoshi") || p_->plot("offered_hoshi") || find("haunt_hoshi"))
  return fail("back out of the ritual with Hoshi's artifact");
 if (!use("altar") || !finish({"confirm_offer_mari", "offer_mari"}) || !p_->plot("offered_mari") ||
     !p_->radioCurrent("after_mari") || !p_->storyCondition("hoshi_at_shop") || p_->storyCondition("mari_at_bar"))
  return fail("Mari can be offered first and Alpina redirects Max to the survivor");

 if (!p_->commitCourtyard(beforeOfferings) || !p_->load(courtyardRoom, "altar") || !use("altar") ||
     finish({"confirm_offer_hoshi"}) || !p_->campaignDialogue || !p_->campaignDialogue->choosing ||
     p_->campaignDialogue->node != "confirm_offer_hoshi") return fail("show Hoshi's confirmation");
 press(SDL_SCANCODE_DOWN);
 press(SDL_SCANCODE_RETURN);
 if (!p_->campaignDialogue || p_->campaignDialogue->node != "offer_hoshi" ||
     restored.load(path, true) != SaveStatus::Ready ||
     !restored.courtyard_progress().storyFlags.contains("offered_hoshi"))
  return fail("commit Hoshi's sacrifice before showing the aftermath");
 press(SDL_SCANCODE_ESCAPE);
 if (!p_->plot("offered_hoshi") || p_->plot("has_hoshi") || !p_->radioCurrent("after_hoshi") ||
     p_->storyCondition("hoshi_at_shop") || !p_->storyCondition("mari_at_bar") ||
     !use("altar") || !finish({"confirm_offer_mari", "offer_mari"}) ||
     !find("haunt_hoshi") || !find("haunt_mari") || !p_->plot("offered_mari") || p_->plot("has_mari"))
  return fail("irreversible offerings and haunted wings");

 const auto checkHaunt = [&](const char* id, const char* companion, float warning) {
  auto* shadow = find(id);
  const auto* ghost = find(companion);
  if (!shadow || !shadow->haunt || !ghost || ghost->visible) return false;
  const auto feet = p_->characterFeet(*shadow);
  const auto approach = [&](float distance) {
   for (const SDL_FPoint offset : {SDL_FPoint{distance, 0}, {-distance, 0}, {0, distance}, {0, -distance}}) {
    const SDL_FPoint player{feet.x + offset.x, feet.y + offset.y};
    if (!p_->arenaContains(player, shadow) || !p_->campaignWalkable(player) ||
        !p_->clearCombatPath(feet, player, true)) continue;
    p_->x = player.x;
    p_->y = player.y;
    return true;
   }
   return false;
  };
  if (!approach(28.f) || !p_->campaignWingDark({p_->x, p_->y}) || p_->pointLit({p_->x, p_->y})) return false;
  if (shadow->haunt->hoshi) {
   if (p_->inspectionTarget() != shadow) return false;
   press(SDL_SCANCODE_E);
   if (!p_->artwork || !p_->artwork->fullscreen) return false;
   draw();
   press(SDL_SCANCODE_ESCAPE);
   if (p_->artwork) return false;
  }
  p_->updateCampaignShadows(.03f);
  if (shadow->haunt->warningTime != warning || shadow->haunt->pursuing || ghost->visible) return false;
  p_->updateCampaignShadows(warning - .1f);
  if (shadow->haunt->pursuing || ghost->visible) return false;
  p_->updateCampaignShadows(.12f);
  const auto followed = p_->characterFeet(*shadow);
  return shadow->haunt->pursuing && ghost->visible &&
      std::hypot(p_->x - followed.x, p_->y - followed.y) < 28.f;
 };
 if (!checkHaunt("haunt_hoshi", "haunt_hoshi_1", .55f)) return fail("keep the ground-floor haunt");
 const auto pendingFarewell = p_->courtyard();
 const auto tick = [&](int steps) {
  for (int step = 0; step < steps; ++step) p_->update(.04f, keys.data());
 };
 const auto roomShadows = [&] {
  return std::count_if(p_->layer("entities")->objects.begin(), p_->layer("entities")->objects.end(), [&](const Object& o) {
   return o.name.starts_with("hoshi_room_shadow_") && o.combat && p_->objectActive(o) &&
          p_->inHoshiRoom(p_->characterFeet(o)) && p_->campaignWalkable(p_->characterFeet(o));
  });
 };
 const auto roomState = [&](bool dark) {
  const auto* bed = find("hoshi_bed");
  const auto* exit = find("upper_workshop_west_room");
  if (!bed || !exit || !p_->objectActive(*exit) || p_->objectActive(*bed) == dark) return false;
  const auto checkProps = [&](const char* layer, auto active) {
   bool found = false;
   for (const auto& object : p_->layer(layer)->objects) {
    if (property(object, "vacated_after", std::string()) != hoshiFarewellComplete) continue;
    if (active(object) == dark && property(object, "story_condition", std::string()).empty()) return false;
    found = true;
   }
   return found;
  };
  const auto bedside = center(SDL_FRect{bed->x, bed->y, bed->w, bed->h});
  return p_->pointLit(bedside) != dark && p_->campaignWingDark(bedside) == dark &&
         !p_->campaignWingDark(p_->campaignAnchor("upper_gallery")) &&
         checkProps("props_depth", [&](const Object& o) { return p_->objectActive(o); }) &&
         checkProps("collision", [&](const Object& o) { return p_->collisionActive(o); }) &&
         checkProps("lights", [&](const Object& o) { return p_->mapLightBrightness(o) > 0.f; });
 };
 for (const bool stairs : {true, false}) {
  if (!p_->commitCourtyard(pendingFarewell)) return fail("restore the offered-but-unvisited save");
  if (stairs) {
   if (!p_->load(courtyardRoom, "from_attic_west")) return fail("approach the west staircase");
   const auto& triggers = p_->layer("triggers")->objects;
   const auto west = std::find_if(triggers.begin(), triggers.end(), [](const Object& o) { return o.name == "Stairs up"; });
   if (west == triggers.end()) return fail("find the west staircase");
   p_->x = west->x + 25.f;
   p_->y = west->y + west->h / 2.f;
   keys[SDL_SCANCODE_A] = true;
   for (int step = 0; step < 20 && !p_->stairTransition; ++step) tick(1);
   keys[SDL_SCANCODE_A] = false;
   if (!p_->stairTransition || p_->hoshiFarewell) return fail("wait for the stair transition");
   tick(40);
  } else {
   if (!p_->load(courtyardUpstairs, "upper_gallery")) return fail("approach Hoshi's room from the corridor");
   p_->x = 504.f;
   p_->y = 796.f;
   if (!p_->campaignWalkable({p_->x, p_->y})) return fail("stand in the workshop doorway");
   tick(1);
   if (p_->hoshiFarewell) return fail("leave the corridor outside the farewell trigger");
   keys[SDL_SCANCODE_S] = true;
   tick(5);
   keys[SDL_SCANCODE_S] = false;
  }
  if (!p_->hoshiFarewell || p_->stairTransition || !p_->hoshiFarewell->artReady || !roomState(false) ||
      find("haunt_hoshi") || roomShadows() || p_->campaignDialogue->node != "hoshi_farewell_open")
   return fail(stairs ? "begin the layered farewell after climbing the west stairs" :
                        "begin the layered farewell while walking in from the corridor");
  draw();
  press(SDL_SCANCODE_ESCAPE);
  if (!p_->campaignDialogue || !finish()) return fail("advance the idle dialogue without skipping it");
  tick(60);
  if (!p_->campaignDialogue || p_->campaignDialogue->node != "hoshi_farewell_question" ||
      p_->hoshiFarewell->tick != p_->hoshiFarewellArt.question_tick())
   return fail("pause the rising ink for Hoshi's question");
  const char* reply = stairs ? "hoshi_farewell_admit" : "hoshi_farewell_hope";
  if (!finish({reply})) return fail("answer Hoshi's question");
  tick(50);
  if (!p_->campaignDialogue || p_->campaignDialogue->node != "hoshi_farewell_silhouette" || !finish())
   return fail("pause on the silhouette before it collapses");
  draw();
  tick(120);
  if (!p_->campaignDialogue || p_->campaignDialogue->node != "hoshi_farewell_empty" ||
      p_->plot(hoshiFarewellComplete) || !finish()) return fail("pause on the empty room before the corner spread");
  tick(165);
  if (p_->plot(hoshiFarewellComplete) || !roomState(false) || roomShadows())
   return fail("keep the map intact while the shadows spread and the light flickers");
  draw();
  tick(30);
  const auto receipt = stairs ? "hoshi_farewell_admitted" : "hoshi_farewell_hoped";
  if (p_->hoshiFarewell || !p_->plot(receipt) || !p_->plot(hoshiFarewellComplete) || !roomState(true) || roomShadows() != 6 ||
      restored.load(path, true) != SaveStatus::Ready || !restored.courtyard_progress().storyFlags.contains(receipt))
   return fail("save the answer and exchange the furniture and lights for six room shadows");
  if (p_->repairs.load(path, true) != SaveStatus::Ready || !p_->load(courtyardUpstairs, "from_west"))
   return fail("load the extinguished room from disk");
  tick(1);
  if (p_->hoshiFarewell || !roomState(true) || roomShadows() != 6)
   return fail("keep the new room state on revisits without replaying the farewell");
  draw();
 }
 if (!checkHaunt("haunt_mari", "haunt_mari_1", 2.45f)) return fail("keep Mari's warning cue and delayed pursuit");
 if (!p_->load(courtyardRoom, "altar")) return fail("return to the altar after encountering the shadows");

 p_->updateRadio(.01f);
 for (int i = 0; i < 10 && (!p_->radio || p_->radio->id != "third_call"); ++i) p_->updateRadio(10.f);
 if (!p_->radio || p_->radio->id != "third_call") return fail("final radio call");
 p_->updateRadio(10.f);
 if (!p_->radio || p_->radio->line != 1) return fail("multi-line radio");
 const auto offerings = p_->courtyard();
 if (!use("altar") || !finish({"ending_death"}) || p_->campaignEnding() != "ending_death")
  return fail("death ending");
 const auto deathEpilogue = novel_scene();
 if (!deathEpilogue || deathEpilogue->position.scene != "hospital_epilogue") return fail("death epilogue");

 if (!p_->commitCourtyard(offerings) || !p_->load("mansion_basement_320", "from_hall"))
  return fail("enter basement");
 for (std::uint64_t depth = 1; depth < finalDepth; ++depth) {
  const auto& triggers = p_->layer("triggers")->objects;
  const auto descent = std::find_if(triggers.begin(), triggers.end(), [](const auto& trigger) {
   return property(trigger, "dungeon_descent", false);
  });
  if (descent == triggers.end()) return fail("regular descent");
  const auto room = property(*descent, "target_room", std::string());
  const auto spawn = property(*descent, "target_spawn", std::string("from_hall"));
  if (!p_->load(room, spawn, false, true) || p_->dungeonDepth != depth + 1) return fail("depth progression");
  p_->recordDescent();
 }
 if (p_->map.name != alpinaDepthRoom || p_->enemiesRemaining() || !use("alpina_artifact") ||
     !finish({"take_alpina"}) || !p_->plot("has_alpina") || !use("depth_exit") || !p_->stairTransition)
  return fail("Alpina's room at depth 100");
 for (int i = 0; i < 60 && p_->stairTransition; ++i) p_->update(.05f, keys.data());
 if (p_->map.name != courtyardRoom || !use("altar") || !finish({"ending_wake"}) ||
     p_->campaignEnding() != "ending_wake") return fail("wake ending");
 draw();
 if (!start_campaign(MansionLayout::Courtyard, path, false) || p_->campaignEnding() != "ending_wake" ||
     p_->courtyard().deepestDescent != finalDepth) return fail("saved ending and checkpoint");
 const auto wakeEpilogue = novel_scene();
 if (!wakeEpilogue || wakeEpilogue->position.scene != "awakening") return fail("saved wake epilogue");
 std::cout << "Campaign story: radio, notes, both romances, offerings, depth 100 and four endings passed.\n";
 return true;
}

bool Exploration::self_test_courtyard(const std::string& screenshots) {
 const TestRepairSave save;
 if (p_->map.name != courtyardRoom || save.directory.empty()) return false;
 const auto campaignSave = save.directory / "campaign.json";

 using Point = std::pair<int, int>;
 std::array<bool, SDL_SCANCODE_COUNT> keys{};
 const auto press = [&](SDL_Scancode key) {
  keys[key] = true;
  p_->update(.03f, keys.data());
  keys[key] = false;
  p_->update(0.f, keys.data());
 };
 const auto fail = [](std::string_view stage) {
  std::cerr << "Courtyard walkthrough: " << stage << '\n';
  return false;
 };
 const auto captureFrame = [&](const char* name, std::optional<SDL_FPoint> focus = std::nullopt) {
  if (screenshots.empty()) return true;
  fs::create_directories(screenshots);
  p_->resetCamera();
  const auto playerCamera = p_->camera;
  if (focus) p_->camera.reset(focus->x, focus->y);
  p_->app.begin_frame();
  draw();
  p_->app.end_frame();
  p_->camera = playerCamera;
  return p_->app.screenshot((fs::path(screenshots) / (std::string(name) + ".png")).string());
 };
 const auto seek = [&](auto goal, bool follow, bool advanceWorld = false) {
  const Point start{std::lround(p_->x), std::lround(p_->y)};
  std::vector<Point> queue{start};
  constexpr std::array<Point, 4> moves{{{4, 0}, {-4, 0}, {0, 4}, {0, -4}}};
  const int width = p_->map.w * p_->map.tile;
  const int height = p_->map.h * p_->map.tile;
  const int columns = width / 4 + 1;
  std::vector<int> previous(columns * (height / 4 + 1), -1);
  const auto cell = [&](Point point) { return (point.second / 4) * columns + point.first / 4; };
  previous[cell(start)] = 0;
  for (std::size_t i = 0; i < queue.size(); ++i) {
   const auto [x, y] = queue[i];
   p_->x = float(x);
   p_->y = float(y);
   if (goal()) {
    p_->x = float(start.first);
    p_->y = float(start.second);
    if (!follow) return true;
    std::vector<Point> route;
    for (int step = int(i); step != 0; step = previous[cell(queue[step])]) route.push_back(queue[step]);
    for (auto it = route.rbegin(); it != route.rend(); ++it) {
     p_->move(float(it->first) - p_->x, float(it->second) - p_->y);
     if (p_->x != float(it->first) || p_->y != float(it->second)) {
      std::cerr << "Route from " << start.first << ',' << start.second << " stopped at "
                << p_->x << ',' << p_->y << " before " << it->first << ',' << it->second << '\n';
      return false;
     }
     if (advanceWorld) p_->update(4.f / p_->walkingSpeed(), keys.data());
    }
    return true;
   }
   for (const auto& [dx, dy] : moves) {
    const Point next{x+dx, y+dy};
    if (next.first < 0 || next.first > width || next.second < 0 || next.second > height) continue;
    auto& parent = previous[cell(next)];
    if (parent != -1) continue;
    if (p_->blocked(float(next.first), float(next.second))) {
     parent = -2;
     continue;
    }
    if (p_->blocked(float(x+dx/2), float(y+dy/2))) continue;
    parent = int(i);
    queue.push_back(next);
   }
  }
  p_->x = float(start.first);
  p_->y = float(start.second);
  return false;
 };
 const auto find = [&](const char* layer, std::string_view name) -> const Object* {
  const auto* group = p_->layer(layer);
  if (!group) return nullptr;
  const auto it = std::find_if(group->objects.begin(), group->objects.end(),
                              [&](const Object& o) { return o.name == name; });
  return it == group->objects.end() ? nullptr : &*it;
 };
 const auto reach = [&](std::string_view spawn, bool follow = true, bool advanceWorld = false) {
  const auto* point = find("spawns", spawn);
  return point && seek([&] { return std::hypot(p_->x-point->x, p_->y-point->y) < 4.f; }, follow, advanceWorld);
 };
 const auto action = [&](std::string_view name, std::string_view side = {}) {
  const auto* expected = find("entities", name);
  if (!expected) expected = find("triggers", name);
  if (!expected) return false;
  const float range = property(*expected, "interaction_distance", 48.f);
  if (!seek([&] {
       const float targetX = std::clamp(p_->x, expected->x, expected->x + expected->w);
       const float targetY = std::clamp(p_->y, expected->y, expected->y + expected->h);
       if (std::hypot(p_->x - targetX, p_->y - targetY) > range) return false;
       const auto* target = p_->inspectionTarget();
       return target == expected && p_->onCourtyardDoorSide(*target, side);
      }, true)) return false;
  press(SDL_SCANCODE_E);
  return true;
 };
 const auto wait = [&] {
  for (int i = 0; p_->stairTransition && i < 30; ++i) p_->update(.035f, keys.data());
  return !p_->stairTransition;
 };
 const auto stair = [&](std::string_view name, std::string_view destination, std::string_view arrival = {}) {
  const auto* trigger = find("triggers", name);
  if (!trigger) {
   std::cerr << "Missing stair: " << name << '\n';
   return false;
  }
  const int direction = property(*trigger, "direction", 0);
  const bool horizontal = p_->horizontalStair(*trigger);
  const float x = trigger->x + (horizontal ? (direction < 0 ? trigger->w+7 : -7) : trigger->w/2);
  const float y = trigger->y + (horizontal ? trigger->h/2 : (direction < 0 ? trigger->h+4 : -3));
  if (!seek([&] { return std::hypot(p_->x-x, p_->y-y) < 4.f; }, true)) {
   std::cerr << "Cannot reach the approach to " << name << " at " << x << ", " << y << '\n';
   return false;
  }
  p_->move(x-p_->x, y-p_->y);
  const auto key = horizontal ? (direction < 0 ? SDL_SCANCODE_A : SDL_SCANCODE_D)
                              : (direction < 0 ? SDL_SCANCODE_W : SDL_SCANCODE_S);
  constexpr float stepSeconds = .035f;
  const float distance = horizontal ? trigger->w : trigger->h;
  const float speed = p_->playerSpeed() * (p_->stairFlight(trigger) ? stairWalkingFactor : 1.f);
  const int maxSteps = std::max(55, int(std::ceil((distance + p_->map.tile) / (speed * stepSeconds))));
  keys[key] = true;
  for (int i = 0; !p_->stairTransition && i < maxSteps; ++i) p_->update(stepSeconds, keys.data());
  keys[key] = false;
  if (wait() && p_->map.name == destination) {
   if (arrival.empty()) return true;
   const auto* spawn = find("spawns", arrival);
   if (spawn && p_->x == spawn->x && p_->y == spawn->y && !p_->blocked(p_->x, p_->y)) return true;
  }
  std::cerr << "Stair " << name << " stopped in " << p_->map.name << " at " << p_->x << ", " << p_->y << '\n';
  return false;
 };
 const auto clear = [&] {
  for (auto& object : p_->layer("entities")->objects)
   if (object.combat) object.combat->health = 0;
  p_->update(.02f, keys.data());
 };
 const auto memoryTrip = [&](MemoryDropKind kind, bool drinkTea = false) {
  if (!stair("To the basement", "mansion_basement_320")) return false;
  if (drinkTea) {
   p_->dungeonHealth = dungeonMaxHealth-1;
   if (p_->vignetteDamageOpacity(heavyVignette.opacity) <= 0.f) return false;
   press(SDL_SCANCODE_T);
   if (p_->dungeonHealth != dungeonMaxHealth || p_->courtyard().hasTea ||
       p_->vignetteDamageOpacity(heavyVignette.opacity) != 0.f) return false;
  }
  clear();
  const int before = p_->repairs.memory_orbs();
  p_->memoryDrops.push_back({kind, {p_->x, p_->y}, p_->idleTime});
  p_->update(.02f, keys.data());
  return p_->repairs.memory_orbs() == before + static_cast<int>(kind) &&
      stair("Up to the foyer", courtyardRoom, "from_basement");
 };
 const auto doorState = [&](std::string_view id, bool opened) {
  const auto* door = find("entities", id);
  return door && p_->doorOpen(*door) == opened &&
         p_->blocked(door->x + door->w/2, door->y + door->h/2) != opened;
 };
 const auto exerciseDoor = [&](const char* name, bool initiallyOpen = true, std::string_view side = "n") {
  const auto* door = find("entities", name);
  if (!door) return false;
  const float centerX = door->x + door->w/2;
  const float centerY = door->y + door->h/2;
  const auto hasState = [&](bool opened) {
   return p_->doorOpen(*door) == opened && p_->blocked(centerX, centerY) == !opened;
  };
  if (!hasState(initiallyOpen)) return false;
  if (!initiallyOpen && (!action(name, "s") || !hasState(true))) return false;
  if (!seek([&] { return std::hypot(p_->x-centerX, p_->y-centerY) < 4.f; }, true)) return false;
  press(SDL_SCANCODE_E);
  return hasState(true) && action(name, side) && hasState(false) && action(name, side) && hasState(true);
 };

 const auto lightSave = save.directory / "room-lights.json";
 p_->repairs.load(lightSave, true);
 constexpr std::array roomLights{"veranda_bench_light", "darkroom_safelight", "darkroom_mirror_light"};
 if (!p_->load(courtyardRoom, "veranda")) return fail("enter the entryway to test its sconce");
 p_->repairs.set_memory_orbs(0);
 if (!action(roomLights.front()) || p_->courtyard().litSections.contains(roomLights.front()) ||
     p_->repairs.memory_orbs() != 0)
  return fail("refuse to light the entryway sconce without memory");
 p_->repairs.set_memory_orbs(int(roomLights.size()));
 for (std::size_t i = 0; i < roomLights.size(); ++i) {
  const auto* station = find("entities", roomLights[i]);
  const auto* light = find("lights", roomLights[i]);
  if (!station || !light || p_->mapLightBrightness(*light) != 0.f || !action(roomLights[i]) ||
      !p_->courtyard().litSections.contains(roomLights[i]) || p_->mapLightBrightness(*light) <= 0.f ||
      p_->repairs.memory_orbs() != int(roomLights.size() - i - 1) || p_->inspectionTarget() == station)
   return fail("light each entryway or darkroom fixture independently for one memory orb");
 }
 if (p_->repairs.load(lightSave, true) != SaveStatus::Ready || !p_->load(courtyardRoom, "darkroom") ||
     p_->repairs.memory_orbs() != 0 || !p_->roomRestored("veranda") || !p_->roomRestored("darkroom"))
  return fail("keep all three fixtures lit and their cost paid after reloading");

 p_->repairs.load(campaignSave, true);
 p_->hallRandom.seed(2027);
 if (!p_->load("mansion_courtyard_attic_320", "start")) return fail("load Hoshi's room");
 if (find("entities", "darkroom_hatch") || find("spawns", "from_darkroom"))
  return fail("remove the workshop hatch and its upstairs arrival point");
 if (!p_->load(courtyardRoom, "start")) return fail("load the courtyard start");
 if (find("entities", "attic_hatch") || find("spawns", "from_hatch"))
  return fail("remove the darkroom hatch and its downstairs arrival point");
 std::cout << "Entryway and darkroom: light controls, memory costs, save reload and hatch removal passed." << std::endl;
 const float tile = float(p_->map.tile);
 const auto* front = find("entities", "front");
 const auto* operatingRoom = find("spawns", "operating_room");
 const auto* operatingTable = find("props_depth", "Операционный стол");
 if (!front || !operatingRoom || !operatingTable || p_->x != operatingRoom->x ||
     p_->y != operatingRoom->y || p_->blocked(p_->x, p_->y))
  return fail("start beside the table in the operating room");
 for (const auto* id : {"mari_bartender", "bar_shop", "bar_shop_south", "hoshi_merchant", "dining_shop"}) {
  const auto* merchant = find("entities", id);
  if (!merchant || p_->objectActive(*merchant)) return fail("hide shops before their story milestones");
 }
 const float frontX = front->x + front->w/2;
 const auto* basementHatch = find("triggers", "To the basement");
 if (!doorState("operating_anteroom", false) || !doorState("living_wardrobe", false) ||
     !basementHatch || !p_->stairLocked(*basementHatch) || reach("preop", false) || reach("living", false))
  return fail("keep the two operating room doors and the basement hatch closed at the start");
 if (!action("operating_payphone") || p_->dialogue.empty()) return fail("reach and answer the operating room phone");
 while (!p_->dialogue.empty()) press(SDL_SCANCODE_RETURN);
 if (!doorState("operating_anteroom", true) || !reach("preop", false))
  return fail("walk through the operating room door after the call");
 if (!reach("library", false)) return fail("reach the library from the operating room after the call");
 if (!p_->load(courtyardRoom, "hall") || !reach("electrical", false) || !reach("electrical_2", false))
  return fail("reach both electrical rooms from the hall");
 const auto cablePowered = [&](std::string_view condition) {
  const auto& fixtures = p_->layer("atmosphere")->objects;
  const auto cable = std::find_if(fixtures.begin(), fixtures.end(), [&](const auto& fixture) {
   return fixture.type == "cable" && property(fixture, "story_condition", std::string()) == condition;
  });
  return cable != fixtures.end() && p_->objectActive(*cable);
 };
 const auto entranceLights = [&](bool rightOn, bool leftOn, const char* shot) {
  const auto* door = find("entities", "front");
  const bool powered = rightOn && leftOn;
  const auto* threshold = find("lights", "entrance_threshold");
  const auto* stripOff = find("props_depth", "entrance_threshold_off");
  const auto* stripOn = find("props_depth", "entrance_threshold_on");
  if (!door || !doorState("front", powered) || !threshold || !stripOff || !stripOn ||
      (p_->mapLightBrightness(*threshold) > 0.f) != powered ||
      p_->objectActive(*stripOff) == powered || p_->objectActive(*stripOn) != powered)
   return false;
  for (const auto& [panel, powered] : {std::pair{1, rightOn}, std::pair{2, leftOn}}) {
   const auto name = "indicator_" + std::to_string(panel);
   const auto* off = find("lights", name + "_off");
   const auto* on = find("lights", name + "_on");
   if (!off || !on || off->type != "entrance_indicator" || on->type != off->type ||
       off->x != on->x || off->y != on->y ||
       (panel == 1 ? on->x <= door->x + door->w : on->x >= door->x) ||
       property(*on, "shadow_origin_y", on->y) <= door->y + door->h ||
       (p_->mapLightBrightness(*off) > 0.f) == powered ||
       (p_->mapLightBrightness(*on) > 0.f) != powered)
    return false;
  }
  if (screenshots.empty()) return true;
  const SDL_FPoint player{p_->x, p_->y};
  p_->x = door->x + door->w + tile;
  p_->y = door->y + door->h + tile * 1.5f;
  const bool captured = captureFrame(shot, SDL_FPoint{door->x + door->w / 2.f, p_->y});
  p_->x = player.x;
  p_->y = player.y;
  p_->resetCamera();
  return captured;
 };
 const auto leverTravel = [&](std::size_t panel) {
  if (p_->powerLeverPosition[panel] != 0.f) return false;
  p_->update(powerLeverDuration / 2.f, keys.data());
  if (p_->powerLeverPosition[panel] <= 0.f || p_->powerLeverPosition[panel] >= 1.f) return false;
  p_->update(powerLeverDuration, keys.data());
  return p_->powerLeverPosition[panel] == 1.f;
 };
 if (!action("panel_2") || p_->courtyard().power != MansionPower::Off ||
     cablePowered("first_power") || cablePowered("entrance_power") || !captureFrame("electrical-2-off"))
  return fail("keep the unpowered second panel off");
 if (!entranceLights(false, false, "entrance-panels-off"))
  return fail("show two red lights outside the locked entrance");
 if (!action("panel_1") || p_->courtyard().power != MansionPower::FirstPanel ||
     !cablePowered("first_power") || cablePowered("entrance_power") ||
     !leverTravel(0) || !captureFrame("electrical-1-on"))
  return fail("play the first panel animation when switching on");
 if (!entranceLights(true, false, "entrance-panel-1-on"))
  return fail("light only the right lamp green after panel 1");
 if (!action("panel_2") || p_->courtyard().power != MansionPower::BothPanels ||
     !cablePowered("first_power") || !cablePowered("entrance_power") ||
     !leverTravel(1) || !captureFrame("electrical-2-on"))
  return fail("play the second panel animation when switching on");
 if (!entranceLights(true, true, "entrance-panels-on"))
  return fail("light both lamps and the threshold and open the entrance after panel 2");
 if (!doorState("hall_library", false))
  return fail("keep the hall door locked without the radio even after powering both panels");
 p_->resetCamera();
 if (!p_->resetProgress() || p_->progressResetDelay <= 0.f)
  return fail("delay the checkpoint return while the lever is visible");
 p_->update(powerLeverDuration / 2.f, keys.data());
 if (p_->powerLeverPosition[1] <= 0.f || p_->powerLeverPosition[1] >= 1.f ||
     !captureFrame("electrical-2-switching-off"))
  return fail("play the panel frames in reverse when resetting power");
 p_->update(powerLeverDuration, keys.data());
 const auto* start = find("spawns", "start");
 if (!start || p_->x != start->x || p_->y != start->y || p_->powerLeverPosition[1] != 0.f)
  return fail("return to the starting checkpoint with the panel off");
 if (!entranceLights(false, false, "entrance-panels-reset"))
  return fail("restore both red lights after the power reset");
 std::cout << "Electrical panels: activation and reset animations passed.\n";
 constexpr std::array cemeteryEnemies{"west_crawler_north", "west_crawler_south"};
 if (!p_->load(courtyardRoom, "dining") || p_->courtyard().metHoshi)
  return fail("check the west cemetery before meeting Hoshi");
 for (const auto* id : cemeteryEnemies) {
  const auto* enemy = find("entities", id);
  if (!enemy || !enemy->encounter || !enemy->combat || !p_->objectActive(*enemy) ||
      enemy->combat->kind != dungeon_roster(1).front() || enemy->combat->tier != EnemyTier::Normal ||
      !p_->arenaSpaceFree(p_->characterFeet(*enemy), enemy))
   return fail("place the first-floor crawlers on clear ground in the west cemetery");
 }
 const int cemeteryHealth = p_->dungeonHealth;
 if (!reach("west_path", true, true) || !reach("veranda", true, true) || p_->dungeonHealth != cemeteryHealth ||
     !p_->load(courtyardRoom, "start"))
  return fail("walk from the dining room through the west cemetery without fighting or taking damage");
 for (const auto& object : p_->layer("entities")->objects) {
  if (object.type != "door" || object.props.contains("story_condition")) continue;
  const bool serviceGate = property(object, "service_gate", false);
  const bool startsClosed = serviceGate || object.props.contains("courtyard_gate");
  if (p_->doorOpen(object) == startsClosed ||
      p_->blocked(object.x + object.w/2, object.y + object.h/2) != startsClosed)
   return fail("incorrect initial door state: " + object.name);
 }
 if (!p_->map.roomGhostSpawns.empty()) return fail("keep the two named ghosts out of random spawns");
 const auto countMinibosses = [&] {
  return std::count_if(p_->layer("entities")->objects.begin(),p_->layer("entities")->objects.end(),[](const Object& actor) {
   return actor.combat && room_miniboss(actor.combat->kind);
  });
 };
 if (countMinibosses() != 2) return fail("place exactly two unique room ghosts");
 const auto ghostProgress = p_->courtyard();
 const std::array encounters{std::pair{"kitchen_braid_ghost", "kitchen"},
                             std::pair{"living_sleeves_ghost", "living"}};
 for (const auto& [id,room] : encounters) {
  if (!p_->load(courtyardRoom,room)) return fail("load the room for the unique ghost");
  const auto* ghost = find("entities",id);
  if (!ghost || !ghost->combat || !ghost->visible || ghost->flight ||
      property(*ghost,"miniboss_room",std::string()) != room || !inMinibossRoom(*ghost,p_->characterFeet(*ghost)))
   return fail("place the unique ghost in its designated room");
  const auto origin = p_->characterFeet(*ghost);
  bool foundPosition = false;
  for (int facing = 0; facing < int(strikeDirections.size()); ++facing) {
   const auto dir = strikeDirections[facing];
   p_->x = origin.x - dir.x*16.f;
   p_->y = origin.y - dir.y*16.f;
   if (!p_->blocked(p_->x,p_->y) && inMinibossRoom(*ghost,{p_->x,p_->y}) && p_->strikeReaches(*ghost,dir)) {
    p_->dir = facing;
    foundPosition = true;
    break;
   }
  }
  if (!foundPosition) return fail("reach the unique ghost with a melee strike");
  const int fullHealth = ghost->combat->health;
  p_->updateCombat(.5f);
  if (ghost->combat->alerted || ghost->combat->health != fullHealth || ghost->combat->phase != AttackPhase::Ready)
   return fail("keep the unique ghost quiet until Max initiates combat");
  p_->applyStrike();
  if (!ghost->combat->alerted || ghost->combat->health != fullHealth - 1)
   return fail("activate the unique ghost with a strike");
  p_->idleTime += .4f;
  p_->updatePatrols();
  p_->updateCombat(.3f);
  if (ghost->combat->phase != AttackPhase::Windup)
   return fail("telegraph the unique ghost's attack inside its room");
  for (int i = 1; i < fullHealth; ++i) {
   p_->idleTime += .4f;
   p_->updatePatrols();
   p_->applyStrike();
  }
  HoshiRepairs persisted;
  persisted.load(campaignSave, true);
  if (ghost->combat->health != 0 || !persisted.courtyard_progress().defeatedGhosts.contains(id))
   return fail("save the miniboss defeat");
  if (!p_->load("mansion_courtyard_attic_320","start") || countMinibosses() != 0 ||
      !p_->load(courtyardRoom,room)) return fail("return from the attic without duplicating unique ghosts");
  ghost = find("entities",id);
  if (!ghost || ghost->visible || ghost->combat->health != 0)
   return fail("preserve the unique ghost's defeat after floor return");
 }
 if (!p_->commitCourtyard(ghostProgress) || !p_->load(courtyardRoom,"start"))
  return fail("restore the normal route after checking both unique ghosts");

 const auto doorLockFrame = [&](std::string_view id) {
  const auto* door = find("entities", id);
  return door && door->lock ? door->lock->frame() : -1;
 };
 const auto openLevelDoor = [&](std::string_view id) {
  return doorState(id, true) ||
         (doorLockFrame(id) == 0 && action(id) && doorState(id, true) && doorLockFrame(id) == 1);
 };
 const auto dieAt = [&](const char* location, const char* checkpoint) {
  if (!p_->load(courtyardRoom, location)) return false;
  p_->dungeonHealth = 1;
  p_->dungeonGrace = 0.f;
  p_->damageInCombat(1);
  if (!p_->stairTransition || p_->stairTransition->spawn != checkpoint || !wait()) return false;
  const auto* point = find("spawns", checkpoint);
  return point && p_->x == point->x && p_->y == point->y && !p_->blocked(p_->x,p_->y);
 };
 if (!dieAt("hall", "start")) return fail("use the operating room checkpoint before restoring power");
 const auto* phoneEffect = find("ring_vfx", "operating_payphone");
 const auto* radioEffect = find("ring_vfx", "library_radio");
 const auto* emptyDock = find("props_depth", "Пустое крепление рации");
 const auto ringAt = [&](float time, const char* shot, const Object& effect) {
  const float savedTime = p_->idleTime;
  p_->idleTime = time;
  const int frame = p_->ringFrame(effect);
  const bool captured = !shot || captureFrame(shot, SDL_FPoint{effect.x + effect.w / 2, effect.y + effect.h / 2 + 18.f});
  p_->idleTime = savedTime;
  return captured ? frame : -1;
 };
 if (!phoneEffect || !radioEffect || !emptyDock || p_->objectActive(*emptyDock) ||
     ringAt(.08f, "operating-payphone-ringing", *phoneEffect) != 1 ||
     ringAt(.39f, nullptr, *phoneEffect) != 2 || ringAt(.8f, nullptr, *phoneEffect) != 0)
  return fail("animate two visible pulses on the operating room payphone");
 if (!action("operating_payphone") || p_->dialogue.empty()) return fail("answer the operating room phone after respawning");
 while (!p_->dialogue.empty()) press(SDL_SCANCODE_RETURN);
 if (p_->repairs.load(campaignSave, true) != SaveStatus::Ready ||
     !doorState("operating_anteroom", true) || !reach("start"))
  return fail("keep the operating room door open after reloading the save");
 const float radioAtSpawn = p_->libraryRadioGain();
 const auto* libraryDoor = find("entities", "hall_library");
 const auto* dock = find("props_depth", "Рация в креплении");
 if (!libraryDoor || !property(*libraryDoor, "electronic_indicator", false) ||
     !dock || !p_->objectActive(*dock) || radioAtSpawn <= 0.f ||
     !doorState("hall_library", false) || !action("hall_library", "n") ||
     p_->message.find("radio") == std::string::npos || p_->radio)
  return fail("hear the radio from the start and find the locked library door without a handheld radio");
 const SDL_FPoint hallDoorFocus{libraryDoor->x + libraryDoor->w / 2.f, libraryDoor->y + libraryDoor->h / 2.f};
 if (!captureFrame("hall-door-locked", hallDoorFocus)) return fail("capture the red hall door indicator");
 int squarePaintings = 0, widePaintings = 0;
 for (const auto& target : p_->layer("entities")->objects) {
  if (!target.name.starts_with("library_beach_")) continue;
  const auto* frame = find("props_depth", property(target, "title", std::string()));
  if (target.type != "artwork" || !frame || frame->h != 2 * p_->map.tile ||
      (frame->w != 2 * p_->map.tile && frame->w != 3 * p_->map.tile))
   return fail("mount each beach painting in a 2×2 or 3×2 frame");
  if (!action(target.name) || !p_->artwork || !has_open_panel() ||
      p_->artwork->title != property(target, "title", std::string()) ||
      p_->artwork->caption != property(target, "message", std::string())) {
   std::cerr << "Could not view painting " << target.name << '\n';
   return fail("walk up to and open every beach painting with E");
  }
  const SDL_FPoint feet{p_->x, p_->y};
  press(SDL_SCANCODE_D);
  if (p_->x != feet.x || p_->y != feet.y)
   return fail("pause player movement while viewing a painting");
  if (frame->w == 2 * p_->map.tile) ++squarePaintings;
  else ++widePaintings;
  if ((target.name == "library_beach_crab" || target.name == "library_beach_kite") &&
      !captureFrame(target.name.c_str())) return fail("capture the painting and its caption");
  press(frame->w == 2 * p_->map.tile ? SDL_SCANCODE_ESCAPE : SDL_SCANCODE_E);
  if (p_->artwork || has_open_panel()) return fail("close the painting with Escape or E");
 }
 if (squarePaintings != 3 || widePaintings != 1) return fail("hang three square paintings and one wide painting");
 if (!p_->libraryRadioAt || !seek([&] {
       return std::hypot(p_->x - p_->libraryRadioAt->x, p_->y - p_->libraryRadioAt->y) < 14.f;
      }, true) || p_->libraryRadioGain() <= radioAtSpawn)
  return fail("hear a louder radio ring near the library wall");
 if (ringAt(.14f, "library-radio-ringing", *radioEffect) != 2 || !action("library_radio"))
  return fail("take the ringing library radio");
 if (!p_->courtyard().tookLibraryRadio || p_->libraryRadioGain() != 0.f || p_->objectActive(*dock) ||
     !p_->objectActive(*emptyDock) || ringAt(.08f, "library-radio-dock-empty", *radioEffect) != 0 ||
     ringAt(.08f, nullptr, *phoneEffect) != 0)
  return fail("silence both call stations after the calls");
 if (!p_->radio || p_->radio->id != "alpina_contact" || !p_->dialogue.empty() || !captureFrame("alpina-first-call"))
  return fail("answer Alpina on the radio without opening a dialogue");
 if (!doorState("hall_library", true) || !doorState("front", false) ||
     p_->courtyard().power != MansionPower::Off || !captureFrame("hall-door-unlocked", hallDoorFocus))
  return fail("unlock the hall door with the radio while the front door and both panels remain off");
 p_->radio.reset();
 p_->repairs.load(campaignSave, true);
 if (!p_->courtyard().tookLibraryRadio || !p_->load(courtyardRoom, "start") || !doorState("hall_library", true))
  return fail("save the portable radio and keep the hall door unlocked");
 p_->update(.03f, keys.data());
 if (!p_->radio || p_->radio->id != "alpina_contact" || p_->libraryRadioGain() != 0.f)
  return fail("resume the interrupted introduction after reloading");
 libraryDoor = find("entities", "hall_library");
 if (!libraryDoor || !seek([&] {
       const float x = std::clamp(p_->x, libraryDoor->x, libraryDoor->x + libraryDoor->w);
       return p_->y <= libraryDoor->y && std::hypot(p_->x - x, p_->y - libraryDoor->y) < 16.f &&
              p_->clearInspectionPath(x, libraryDoor->y);
      }, true)) return fail("walk from the operating room to the open hall door");
 p_->update(.03f, keys.data());
 if (std::find(p_->pendingRadio.begin(), p_->pendingRadio.end(), "alpina_power") == p_->pendingRadio.end())
  return fail("request Alpina's directions automatically while the first call is still showing");
 p_->updateRadio(p_->radio->remaining + .01f);
 if (!p_->radio || p_->radio->id != "alpina_power" || !p_->courtyard().completedScenes.contains("alpina_contact") ||
     !captureFrame("alpina-power-call"))
  return fail("show the second call after the introduction");
 p_->updateRadio(p_->radio->remaining + .01f);
 if (p_->radio || !p_->courtyard().completedScenes.contains("alpina_power") ||
     !doorState("front", false) || !action("front", "n") ||
     !p_->courtyard().inspectedFront || p_->storyCondition("first_power") ||
     !action("panel_2") || p_->courtyard().power != MansionPower::Off)
  return fail("inspect the locked entrance and reject the second panel without power");
 const auto hallHasNoLights = [&] {
  const auto* lights = p_->layer("lights");
  return std::none_of(lights->objects.begin(), lights->objects.end(), [&](const Object& light) {
   return p_->hallArenaContains({light.x, light.y}) && p_->mapLightBrightness(light) > 0.f;
  });
 };
 if (!p_->ghostPackProfile() || !p_->ghostPackProfile()->retreat || !hallHasNoLights())
  return fail("load a dark hall with retreating shadows before power");
 {
  const SDL_FPoint before{p_->x, p_->y};
  auto& actors = p_->layer("entities")->objects;
  auto ghost = p_->map.combatArea->ghostTypes.at(EnemyKind::Crawler);
  ghost.packGhost = true;
  const auto feet = p_->characterFeet(ghost);
  const float tile = float(p_->map.tile);
  const auto opacityAt = [&](float distance) {
   p_->x = feet.x + distance * tile;
   p_->y = feet.y;
   return p_->characterOpacity(ghost);
  };
  if (opacityAt(0.f) != 0.f || opacityAt(3.f) != .5f || opacityAt(6.f) != 1.f)
   return fail("fade the weak shadows as Max approaches");
  const std::array<SDL_FPoint, 4> directions{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
  const auto direction = std::find_if(directions.begin(), directions.end(), [&](SDL_FPoint axis) {
   const SDL_FPoint player{feet.x + axis.x * (3.f * tile + 1.f), feet.y + axis.y * (3.f * tile + 1.f)};
   return p_->hallArenaContains(player) && p_->clearCombatPath(player, feet, true);
  });
  if (direction == directions.end()) return fail("find clear floor for the retreat test");
  actors.push_back(std::move(ghost));
  auto& shadow = actors.back();
  p_->x = feet.x + direction->x * (3.f * tile + 1.f);
  p_->y = feet.y + direction->y * (3.f * tile + 1.f);
  const int health = p_->dungeonHealth;
  p_->updateCombat(.05f);
  if (shadow.combat->phase != AttackPhase::Ready) return fail("wait until Max reaches three tiles");
  p_->x -= direction->x;
  p_->y -= direction->y;
  p_->updateCombat(.10f);
  const auto flight = p_->characterFeet(shadow);
  if (shadow.combat->phase != AttackPhase::Flee || std::hypot(p_->x - flight.x, p_->y - flight.y) <= 3.f * tile ||
      p_->dungeonHealth != health)
   return fail("flee at three tiles without attacking");
  for (int i = 0; i < 30 && shadow.visible; ++i) p_->updateCombat(.05f);
  if (shadow.visible) return fail("despawn the retreating shadow beyond seven tiles");
  actors.pop_back();
  p_->x = before.x;
  p_->y = before.y;
 }
 if (!action("panel_1") || p_->courtyard().power != MansionPower::FirstPanel ||
     !p_->storyCondition("first_power") || !p_->radio || p_->radio->id != "alpina_second_panel" ||
     !p_->ghostPackProfile() || !p_->ghostPackProfile()->retreat || !hallHasNoLights() ||
     !doorState("hall_library", true) || !doorState("front", false) || !dieAt("hall", "start"))
  return fail("power the cable and keep the first checkpoint until the second panel");
 p_->repairs.load(campaignSave, true);
 if (p_->courtyard().power != MansionPower::FirstPanel) return fail("reload the first panel before powering the second");
 if (!action("panel_2") || p_->courtyard().power != MansionPower::BothPanels ||
     !p_->ghostPackProfile() || p_->ghostPackProfile()->retreat || !hallHasNoLights())
  return fail("reach and power the second panel after reloading");
 if (!doorState("front", true) || !doorState("hall_library", true) || !doorState("hall_electrical_2", false))
  return fail("open the front door and seal the hall-side door after powering the second panel");
 if (!reach("dining")) {
  std::cerr << "Panel room route failed at " << p_->x << ',' << p_->y << '\n';
  return fail("walk from the powered panel room to the dining checkpoint");
 }
 const auto startTalk = [&](std::string_view id) {
  const auto* actor = find("entities", id);
  if (!actor || !p_->objectActive(*actor)) return false;
  const auto feet = p_->characterFeet(*actor);
  const auto range = property(*actor, "interaction_distance", 28.f);
  const bool vendor = actor->props.contains("shop_vendor");
  if (!seek([&] {
       return (vendor || std::hypot(p_->x - feet.x, p_->y - feet.y) <= range) && p_->nearbyDialogue() == actor;
      }, true)) return false;
  press(SDL_SCANCODE_RETURN);
  return !p_->dialogue.empty() && p_->dialogueActor == id;
 };
 const auto finishTalk = [&] {
  while (!p_->dialogue.empty()) press(SDL_SCANCODE_RETURN);
 };
 const auto talkTo = [&](std::string_view id) {
  if (!startTalk(id)) return false;
  finishTalk();
  return true;
 };
 const auto sceneContains = [&](std::string_view fragment) {
  return std::any_of(p_->dialogue.begin(), p_->dialogue.end(), [&](const DialogueLine& line) {
   return line.text.find(fragment) != std::string::npos;
  });
 };
 const auto hoshiPoseIs = [&](const char* name) {
  const auto& line = p_->dialogue[p_->dialogueIndex];
  const auto& path = line.pose.empty() ? p_->dialogueFullPortrait : line.pose;
  const std::string crop = p_->hoshiFullBody ? "full-body" : "thigh-up";
  auto* expected = p_->dialogueTexture("Visual-Novel/characters/hoshi/poses/" + crop + "-" + name);
  float height = 0.f;
  return expected && p_->dialoguePoseTexture(path) == expected &&
         SDL_GetTextureSize(expected, nullptr, &height) && height == 250.f;
 };
 const auto radioPortraitIs = [&](const char* name) {
  if (!p_->radio) return false;
  const auto& portrait = p_->radioScripts.at(p_->radio->id).portrait;
  const std::string path = std::string("Visual-Novel/characters/hoshi/portraits/") + name;
  auto* texture = p_->dialogueTexture(portrait);
  float width = 0.f, height = 0.f;
  return portrait == path && texture && SDL_GetTextureSize(texture, &width, &height) &&
         width == 64.f && height == 64.f;
 };
 if (!startTalk("npc_redhead") || !sceneContains("Keep your radio on") ||
     !hoshiPoseIs("a01-guarded-cuff.png") || !captureFrame("dialogue-hoshi"))
  return fail("open the first Hoshi scene with the selected 250-pixel pose");
 const auto worldTimeBeforeTalk = p_->idleTime;
 const auto positionBeforeTalk = SDL_FPoint{p_->x, p_->y};
 keys[SDL_SCANCODE_W] = true;
 press(SDL_SCANCODE_SPACE);
 keys[SDL_SCANCODE_W] = false;
 if (p_->idleTime != worldTimeBeforeTalk || p_->x != positionBeforeTalk.x || p_->y != positionBeforeTalk.y ||
     p_->strikeTime >= 0.f) return fail("pause world time, movement and combat in a close dialogue");
 while (!p_->dialogue.empty() && !hoshiPoseIs("a03-point-route.png")) press(SDL_SCANCODE_RETURN);
 if (p_->dialogue.empty() || !captureFrame("dialogue-hoshi-showing-route"))
  return fail("switch Hoshi's pose when she points out the route");
 press(SDL_SCANCODE_ESCAPE);
 if (p_->courtyard().metHoshi || !p_->dialogue.empty()) return fail("cancel Hoshi's request without accepting it");
 if (!p_->load(courtyardRoom, "kitchen") || !action("cabinet_lever") || p_->courtyard().cabinetMoved ||
     !p_->load(courtyardRoom, "dining")) return fail("reject the kitchen lever before the Hoshi scene");
 if (!doorState("dining_kitchen", false) || !doorState("start_medical", false) ||
     !action("dining_kitchen") || p_->message.find("grooves") == std::string::npos ||
     !talkTo("npc_redhead") || !p_->courtyard().metHoshi || !startTalk("npc_redhead") ||
     !sceneContains("The lever is by the door") || sceneContains("Keep your radio on"))
  return fail("give the request once and use a reminder before the cabinet");
 finishTalk();
 const auto* kitchenDoorway = find("entities", "dining_kitchen");
 if (!kitchenDoorway) return fail("find the kitchen doorway");
 const SDL_FPoint cabinetFocus{kitchenDoorway->x + kitchenDoorway->w / 2.f - 34.f, kitchenDoorway->y + 22.f};
 const auto captureCabinet = [&](int frame) {
  return captureFrame(("cabinet-" + std::to_string(100 + frame)).c_str(), cabinetFocus);
 };
 if (!captureCabinet(0)) return fail("capture the cabinet covering the doorway");
 if (!reach("veranda") ||
     !reach("darkroom") || !action("cabinet_lever") || !p_->courtyard().cabinetMoved)
  return fail("take Hoshi's request and reach the lever through the outside route");
 constexpr int cabinetFrames = 26;
 constexpr float frameTime = cabinetSlideTime / cabinetFrames;
 for (int frame = 1; frame < cabinetFrames; ++frame) {
  p_->update(frameTime, keys.data());
  if (!doorState("dining_kitchen", false) || !captureCabinet(frame))
   return fail("keep the kitchen doorway blocked while the cabinet moves");
 }
 p_->update(frameTime + .01f, keys.data());
 if (!p_->radio || p_->radio->id != "kitchen_radio" || !p_->dialogue.empty() ||
     !radioPortraitIs("c03-radio-anxiety.png") || !doorState("dining_kitchen", true) ||
     !captureCabinet(cabinetFrames) || !captureFrame("hoshi-radio"))
  return fail("show the kitchen call in the exploration HUD");
 const auto positionBeforeRadio = SDL_FPoint{p_->x, p_->y};
 for (const auto direction : {SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D}) {
  press(direction);
  if (p_->x != positionBeforeRadio.x || p_->y != positionBeforeRadio.y) break;
 }
 if (p_->x == positionBeforeRadio.x && p_->y == positionBeforeRadio.y)
  return fail("allow movement while the call is visible");
 const auto liveTimeBeforeRadio = p_->idleTime;
 press(SDL_SCANCODE_SPACE);
 if (p_->strikeTime < 0.f || p_->idleTime <= liveTimeBeforeRadio || p_->courtyard().heardRadio)
  return fail("allow combat input and advance world time during the call");
 // An incomplete call can replay after a restart. The kitchen is already repairable.
 p_->radio.reset();
 p_->repairs.load(campaignSave, true);
 if (p_->courtyard().heardRadio || !p_->load(courtyardRoom, "kitchen"))
  return fail("keep the unfinished radio call pending");
 p_->update(.03f, keys.data());
 if (!p_->radio || p_->radio->id != "kitchen_radio") return fail("resume the radio call");
 const auto pendingKitchen = p_->courtyard();
 p_->repairs.set_memory_orbs(1);
 if (!action("kitchen_center") || !p_->courtyard().litSections.contains("kitchen_center") ||
     p_->courtyard().heardRadio || !startTalk("npc_redhead") || !sceneContains("brighter"))
  return fail("restore one section while the call is running and update Hoshi's next line");
 finishTalk();
 if (!p_->commitCourtyard(pendingKitchen) || !startTalk("npc_redhead") || !sceneContains("three places"))
  return fail("offer the dark-kitchen hint after the cabinet has moved");
 finishTalk();
 if (!dieAt("kitchen", "dining") || !dieAt("west_path", "dining"))
  return fail("respawn in the dining room from both combat locations");
 p_->update(8.f, keys.data());
 p_->repairs.load(campaignSave, true);
 if (!p_->courtyard().heardRadio || p_->radio) return fail("expire the radio call without confirmation and save delivery");
 if (!action("kitchen_center") || p_->courtyard().litSections.contains("kitchen_center"))
  return fail("require memory to restore a kitchen section");
 const auto takeEncounterMemory = [&](std::string_view id) {
  const auto* enemy = find("entities", id);
  if (!enemy || !enemy->encounter || !p_->objectActive(*enemy)) return false;
  const auto feet = p_->characterFeet(*enemy);
  for (int facing = 0; facing < int(strikeDirections.size()); ++facing) {
   const auto dir = strikeDirections[facing];
   p_->x = feet.x - dir.x*16.f;
   p_->y = feet.y - dir.y*16.f;
   if (p_->blocked(p_->x,p_->y) || !p_->strikeReaches(*enemy,dir)) continue;
   p_->dir = facing;
   const int health = enemy->combat->health;
   const int balance = p_->repairs.memory_orbs();
   for (int hit = 0; hit < health; ++hit) {
    p_->applyStrike();
    p_->idleTime += .4f;
    p_->updatePatrols();
   }
   p_->x = feet.x;
   p_->y = feet.y;
   p_->idleTime += memoryDropDelay + .01f;
   p_->collectMemoryDrops(.6f);
   return enemy->combat->health == 0 && p_->repairs.memory_orbs() == balance + 1;
  }
  return false;
 };
 for (const auto* enemy : {cemeteryEnemies[0], cemeteryEnemies[1], "kitchen_wisp", "kitchen_crawler"})
  if (!takeEncounterMemory(enemy)) return fail(enemy);
 const auto* shadow = find("entities", "kitchen_braid_ghost");
 if (!shadow || !action("kitchen_center") || !p_->pointLit({p_->x,p_->y}) ||
     p_->repairs.memory_orbs() != 3 || p_->campaignCheckpoint() != "dining")
  return fail("buy the first light and keep the dining checkpoint");
 const int safeHealth = p_->dungeonHealth;
 p_->dungeonGrace = 0.f;
 p_->damageInCombat(1);
 p_->x = p_->characterFeet(*shadow).x;
 p_->y = p_->characterFeet(*shadow).y;
 p_->updateCombat(.15f);
 if (p_->dungeonHealth != safeHealth || p_->characterOpacity(*shadow) >= 1.f ||
     p_->characterOpacity(*shadow) <= 0.f) return fail("protect the player and fade a shadow in restored light");
 p_->updateCombat(lightFadeTime);
 if (shadow->visible) return fail("despawn the faded shadow");
 p_->repairs.load(campaignSave, true);
 if (!p_->load(courtyardRoom, "dining") || !p_->courtyard().litSections.contains("kitchen_center") ||
     p_->repairs.memory_orbs() != 3 || !action("kitchen_preparation") || !action("kitchen_passage") ||
     !p_->roomRestored("kitchen") || p_->campaignCheckpoint() != "kitchen" || doorLockFrame("start_medical") != 1 ||
     !p_->radio || p_->radio->id != "kitchen_ready" || !radioPortraitIs("c04-relief.png") || !talkTo("hoshi_kitchen") ||
     p_->objectActive(*find("entities", "npc_redhead")) || p_->radio)
  return fail("resume partial restoration and move Hoshi to the finished kitchen");
 if (!action("brew") || p_->message.find("level 2 key") == std::string::npos)
  return fail("explain the greenhouse key before offering to collect herbs");
 const auto* westStair = find("triggers", "Stairs up");
 if (!westStair || !p_->stairLocked(*westStair) || !action("west_stairs_landing") ||
     p_->stairLocked(*westStair) || p_->repairs.memory_orbs() != 0 || !dieAt("west_path", "kitchen"))
  return fail("restore the west stair room and use the new checkpoint");
 if (!doorState("start_medical", true) || !stair("To the basement", "mansion_basement_320", "from_hall"))
  return fail("reach the basement without a star after restoring the kitchen");
 p_->x = 160.f;
 p_->y = (arenaTop + arenaBottom) / 2.f;
 p_->repairs.set_memory_orbs(1);
 p_->dungeonHealth = 1;
 p_->dungeonGrace = 0.f;
 p_->damageInCombat(1);
 if (!p_->stairTransition || p_->stairTransition->spawn != "kitchen" || !wait() || p_->repairs.memory_orbs() != 0)
  return fail("apply the basement death penalty and return to the campaign checkpoint");

 if (!action("living_electrical") || !doorState("living_electrical", false))
  return fail("keep the first-level door closed before meeting Mari");
 p_->repairs.set_memory_orbs(3);
 constexpr auto upperFloor = "mansion_courtyard_attic_320";
 if (!stair("Stairs up", upperFloor, "from_west") || p_->hoshiUpstairs() ||
     !action("upper_west_stairs_landing") || !p_->hoshiUpstairs() ||
     !p_->radio || p_->radio->id != "hoshi_moved" || !radioPortraitIs("c02-quiet-reply.png") ||
     !action("hoshi_workbench") || !startTalk("hoshi_upstairs") || !sceneContains("tools"))
  return fail("show the upstairs call and react to the repaired workbench");
 press(SDL_SCANCODE_ESCAPE);
 if (p_->courtyard().completedScenes.contains("hoshi_room") ||
     !action("hoshi_bed") || p_->repairs.memory_orbs() != 0 ||
     !startTalk("hoshi_upstairs") || !sceneContains("whole room"))
  return fail("move Hoshi upstairs after lighting both landings and restore her furniture");
 finishTalk();
 if (!p_->courtyard().completedScenes.contains("hoshi_room") ||
     !p_->courtyard().completedScenes.contains("hoshi_restored") || p_->radio ||
     !startTalk("hoshi_upstairs") || sceneContains("whole room"))
  return fail("remember the completed room scenes and discard the superseded radio card");
 finishTalk();

 const auto enterChase = [&] {
  const auto* gallery = find("spawns", "upper_gallery");
  if (!gallery || !p_->map.darkness) return false;
  const auto& bounds = p_->map.darkness->bounds;
  const float x = bounds.x + 5.5f * tile, y = bounds.y + bounds.h + 12.f;
  if (!seek([&] { return std::hypot(p_->x-x, p_->y-y) < 3.f; }, true)) return false;
  keys[SDL_SCANCODE_W] = true;
  for (int step = 0; step < 80 && p_->y > gallery->y && !p_->stairTransition; ++step)
   p_->update(.025f, keys.data());
  keys[SDL_SCANCODE_W] = false;
  return p_->darknessChase && p_->y <= gallery->y && !p_->stairTransition;
 };
 if (!enterChase()) return fail("start the darkness when entering the corridor from Hoshi's side");
 const float frontAtEntry = p_->darknessFront();
 p_->update(.3f, keys.data());
 const float frontAfterFirstStep = p_->darknessFront();
 p_->update(.3f, keys.data());
 if (p_->darknessFront() - frontAfterFirstStep <= frontAfterFirstStep - frontAtEntry)
  return fail("accelerate the darkness toward the east");
 const float entryVignette = p_->darknessVignetteStrength;
 if (!captureFrame("upper-darkness-entry")) return fail("capture the moving darkness at the entrance");
 for (int step = 0; step < 100 && !p_->stairTransition; ++step) p_->update(.05f, keys.data());
 if (!p_->stairTransition || p_->stairTransition->spawn != "from_west" || !wait() ||
     p_->courtyard().escapedDarkness || !enterChase())
  return fail("retry from the western landing after being caught");
 const auto runEast = [&](float destination) {
  constexpr float stepSeconds = .05f;
  const auto maxSteps = int(std::ceil(p_->map.darkness->bounds.w / (p_->walkingSpeed() * stepSeconds))) + 10;
  keys[SDL_SCANCODE_D] = true;
  for (int step = 0; step < maxSteps && p_->darknessChase && !p_->stairTransition && p_->x < destination; ++step)
   p_->update(stepSeconds, keys.data());
  keys[SDL_SCANCODE_D] = false;
  return p_->darknessChase && !p_->stairTransition && p_->x >= destination;
 };
 const auto& corridor = *p_->map.darkness;
 if (!runEast(std::lerp(corridor.entryEnd, corridor.escapeX, .50f)) ||
     !captureFrame("upper-darkness-prints") ||
     !runEast(std::lerp(corridor.entryEnd, corridor.escapeX, .91f)) ||
     p_->darknessVignetteStrength <= entryVignette + .20f ||
     !captureFrame("upper-darkness-tendrils"))
  return fail("increase chase pressure as the photographs deteriorate");
 const auto lateLane = p_->darknessTendril(tendrilLanes.back(), p_->darknessFront(), p_->darknessProgress());
 const float latePhase = p_->darknessChase->pulsePhase;
 const auto shake = p_->darknessShake();
 for (int step = 0; step < 2; ++step) p_->update(.05f, keys.data());
 const auto nextPose = p_->darknessTendril(tendrilLanes.back(), p_->darknessFront(), p_->darknessProgress());
 if (lateLane.emergence != 1.f || lateLane.frame == nextPose.frame || p_->darknessChase->pulsePhase <= latePhase ||
     std::hypot(shake.x, shake.y) < .1f)
  return fail("add more animated tendrils, a pulse and camera shake near the exit");
 for (int step = 0; step < 100 && !p_->stairTransition; ++step) p_->update(.025f, keys.data());
 if (!p_->stairTransition || p_->darknessFront() >= p_->x ||
     !captureFrame("upper-darkness-caught") || !wait() || p_->darknessChase || !enterChase())
  return fail("let a tentacle catch Max before the solid darkness and reset the encounter");
 runEast(INFINITY);
 if (!p_->courtyard().escapedDarkness || p_->stairTransition) {
  std::cerr << "Darkness route ended at " << p_->x << ", " << p_->y << " (exit " << corridor.escapeX << ")\n";
  return fail("outrun the darkness through the east end of the gallery");
 }
 if (!startTalk("npc_mari")) return fail("reach Mari from the east end of the gallery");
 if (!sceneContains("glass in my cabinet started shaking") || !captureFrame("dialogue-mari"))
  return fail("use Mari's chase opening after a successful escape");
 press(SDL_SCANCODE_ESCAPE);
 if (p_->courtyard().door_key_level() != 0) return fail("cancel Mari's key scene without moving her");
 const auto afterChase = p_->courtyard();
 auto alternateArrival = afterChase;
 alternateArrival.escapedDarkness = false;
 if (!p_->commitCourtyard(std::move(alternateArrival)) || !startTalk("npc_mari") ||
     sceneContains("glass in my cabinet started shaking") || !sceneContains("Come closer"))
  return fail("offer Mari's neutral opening on an arrival without a chase");
 press(SDL_SCANCODE_ESCAPE);
 if (!p_->commitCourtyard(afterChase) || !talkTo("npc_mari") ||
     p_->courtyard().door_key_level() != 1 || !openLevelDoor("upper_mari_bridge") ||
     !action("mari_room_note"))
  return fail("outrun the darkness at normal speed and receive Mari's first-level key");
 if (!action("mari_upstairs_cards") || !p_->courtyard().readClues.contains("mari_upstairs_cards"))
  return fail("remember the card table clue from Mari's upstairs room");
 if (!stair("To the living room", courtyardRoom, "from_attic")) return fail("descend the east stair into the living room");
 if (!openLevelDoor("living_electrical")) return fail("open the first-level living room door from the north side");
 const int chainFrames = find("entities", "living_electrical")->lock->frames;
 p_->updateDoorLocks(DoorLock::frameSeconds * chainFrames);
 if (doorLockFrame("living_electrical") != chainFrames) return fail("clear the broken chain after its animation");
 if (!reach("hall")) return fail("walk from the electrical room into the hall");
 if (!action("corridor_west_darkroom") || !doorState("corridor_west_darkroom", false))
  return fail("keep the armory closed with only Mari's key");
 if (!reach("yard")) return fail("walk from the hall out of the front door");
 if (!action("greenhouse_yard") || !doorState("greenhouse_yard", false) || doorLockFrame("greenhouse_yard") != 0)
  return fail("keep the greenhouse door closed with only Mari's key");
 if (!reach("cemetery_south") || !reach("cemetery_east") || !openLevelDoor("yard_alpina"))
  return fail("walk through the cemeteries and open Alpina's south door with Mari's key");
 if (!action("alpina_tape_recorder") || !p_->courtyard().readClues.contains("alpina_tape_recorder") ||
     !startTalk("npc_alpina") || !sceneContains("You’ve been down there") ||
     !captureFrame("dialogue-alpina"))
  return fail("receive Alpina's expedition quest in her house");
 press(SDL_SCANCODE_ESCAPE);
 if (p_->courtyard().alpinaQuest != AlpinaQuest::NotStarted || !talkTo("npc_alpina") ||
     p_->courtyard().alpinaQuest != AlpinaQuest::ReachTenthFloor)
  return fail("accept Alpina's quest only after the scene completes");
 if (!stair("To the basement", "mansion_basement_320", "from_hall"))
  return fail("start Alpina's expedition from the operating room");
 for (std::uint64_t depth = 1; depth < alpinaTargetDepth; ++depth) {
  if (p_->dungeonDepth != depth || p_->courtyard().alpinaQuest != AlpinaQuest::ReachTenthFloor)
   return fail("keep Alpina's objective pending on floors one through nine");
  clear();
  const auto* descent = find("triggers", "Deeper into the basement");
  if (!descent || !stair("Deeper into the basement", property(*descent, "target_room", std::string())))
   return fail("take the actual stairs to the next dungeon floor");
 }
 p_->repairs.load(campaignSave, true);
 if (p_->dungeonDepth != alpinaTargetDepth || p_->courtyard().deepestDescent != alpinaTargetDepth ||
     p_->courtyard().alpinaQuest != AlpinaQuest::ReturnToAlpina || p_->courtyard().door_key_level() != 1 ||
     p_->courtyard().defeatedTenthGuardian)
  return fail("save arrival at floor ten independently of the guardian");
 p_->x = 160.f;
 p_->y = (arenaTop + arenaBottom) / 2.f;
 p_->dungeonHealth = 1;
 p_->dungeonGrace = 0.f;
 p_->damageInCombat(1);
 if (!p_->stairTransition || !wait() || p_->map.name != courtyardRoom ||
     p_->courtyard().alpinaQuest != AlpinaQuest::ReturnToAlpina)
  return fail("keep Alpina's objective after dying on the tenth floor");
 const auto expeditionComplete = p_->courtyard();
 auto earlyDescent = expeditionComplete;
 earlyDescent.alpinaQuest = AlpinaQuest::NotStarted;
 if (!p_->commitCourtyard(std::move(earlyDescent)) || !startTalk("npc_alpina") ||
     !sceneContains("I’ve already reached") || sceneContains("beat it"))
  return fail("recognize a descent made before accepting the quest");
 finishTalk();
 if (p_->courtyard().door_key_level() != 2 || !p_->commitCourtyard(expeditionComplete) ||
     !startTalk("npc_alpina") || !sceneContains("reached a landing") || sceneContains("beat it"))
  return fail("reward an early descent and distinguish it from the ordinary return");
 press(SDL_SCANCODE_ESCAPE);
 if (p_->courtyard().door_key_level() != 1 || !talkTo("npc_alpina") ||
     p_->courtyard().door_key_level() != 2 || p_->objectActive(*find("entities", "npc_alpina")) ||
     !action("alpina_moved_note"))
  return fail("persist floor ten before clearing it and redeem the second key with Alpina");

 // The east fence reaches the penultimate yard column, leaving one playable tile outside.
 constexpr float lawnInset = 7.f;
 const float leftLawn = lawnInset * tile, rightLawn = (p_->map.w - 2.5f) * tile;
 const float northLawn = lawnInset * tile, southLawn = (p_->map.h - lawnInset) * tile;
 if (!seek([&] { return std::hypot(p_->x-frontX, p_->y-southLawn) < 4.f; }, true))
  return fail("reach the lawn south of the fountain");
 p_->move(frontX-p_->x, southLawn-p_->y);
 for (const auto [x, y] : {SDL_FPoint{leftLawn, southLawn}, SDL_FPoint{leftLawn, northLawn},
                          SDL_FPoint{rightLawn, northLawn}, SDL_FPoint{rightLawn, southLawn},
                          SDL_FPoint{frontX, southLawn}}) {
  p_->move(x-p_->x, y-p_->y);
  if (std::hypot(p_->x-x, p_->y-y) >= .25f) return fail("walk around the mansion on the lawn");
 }
 if (!doorState("living_electrical", true) || doorLockFrame("living_electrical") != chainFrames ||
     !openLevelDoor("greenhouse_yard") || !openLevelDoor("living_wardrobe") || !openLevelDoor("alpina_north") ||
     !openLevelDoor("corridor_darkroom") || !openLevelDoor("corridor_west_darkroom"))
  return fail("open the first-floor doors with their keys");
 for (const auto* spawn : {"yard", "hall", "library", "upper_corridor", "upper_corridor_west", "rear_yard",
                           "cemetery", "cemetery_south", "cemetery_east", "cemetery_west", "alpina_ritual",
                           "archive", "alpina_yard", "alpina", "altar", "bar", "west_stairs", "storage",
                           "darkroom", "kitchen", "dining", "toilet", "gallery",
                           "greenhouse", "living", "wardrobe", "veranda"}) {
  if (!reach(spawn)) return fail("cannot reach open room or yard: " + std::string(spawn));
 }
 const auto* redmoonPoster = find("entities", "redmoon_summer_poster");
 const auto* redmoonFrame = find("props_depth", "Redmoon-chan at the Beach");
 float posterWidth = 0.f, posterHeight = 0.f;
 if (!redmoonPoster || !redmoonFrame || redmoonFrame->w != 2 * p_->map.tile ||
     redmoonFrame->h != 2 * p_->map.tile || !action(redmoonPoster->name) ||
     !p_->artwork || !p_->artwork->fullscreen ||
     !SDL_GetTextureSize(p_->artwork->image, &posterWidth, &posterHeight) ||
     posterHeight != p_->canvasH || 3 * posterWidth != 2 * posterHeight ||
     !captureFrame("redmoon-poster-open"))
  return fail("view the Redmoon-chan poster at the full native height from a 2×2 wall mount");
 press(SDL_SCANCODE_ESCAPE);
 if (p_->artwork || !captureFrame("redmoon-poster-wall",
     SDL_FPoint{redmoonFrame->x + redmoonFrame->w / 2, redmoonFrame->y + 22.f}))
  return fail("return to the Redmoon-chan wall mount");
 if (!exerciseDoor("yard_iron_gate") ||
     !exerciseDoor("yard_veranda_gate", true, "e"))
  return fail("initially open doors can close and reopen without trapping the player");

 const auto* redmoon = find("entities", "redmoon_chan");
 if (!redmoon) return fail("find Redmoon-chan on the courtyard map");
 const auto redmoonFeet = p_->characterFeet(*redmoon);
 const SDL_FPoint redmoonApproach{redmoonFeet.x + 17.f, redmoonFeet.y + 18.f};
 if (!seek([&] { return std::hypot(p_->x - redmoonApproach.x, p_->y - redmoonApproach.y) < 3.f; }, true) ||
     !captureFrame("redmoon-corner", SDL_FPoint{redmoonFeet.x, redmoonFeet.y - 12.f}) ||
     !startTalk("redmoon_chan") || !sceneContains("only shadows wander") ||
     !captureFrame("redmoon-dialogue", SDL_FPoint{redmoonFeet.x, redmoonFeet.y - 12.f}))
  return fail("reach and talk to Redmoon-chan from the yard");
 std::set<std::string> redmoonPoses;
 const auto selectRedmoonBranch = [&](std::size_t row, std::string_view node, std::size_t lineCount) {
  if (!p_->campaignDialogue || !p_->campaignDialogue->choosing || p_->campaignDialogue->options.size() != 5)
   return false;
  for (std::size_t i = 0; i < row; ++i) press(SDL_SCANCODE_DOWN);
  press(SDL_SCANCODE_RETURN);
  if (!p_->campaignDialogue || p_->campaignDialogue->node != node || p_->dialogue.size() != lineCount)
   return false;
  for (const auto& line : p_->dialogue) {
   const auto& path = line.pose.empty() ? p_->dialogueFullPortrait : line.pose;
   float height = 0.f;
   auto* pose = p_->dialoguePoseTexture(path);
   if (!pose || !SDL_GetTextureSize(pose, nullptr, &height) || height != 250.f) return false;
   redmoonPoses.insert(path);
  }
  return true;
 };
 press(SDL_SCANCODE_RETURN);
 if (!captureFrame("redmoon-choices")) return fail("capture Redmoon-chan's topics");
 constexpr std::array<std::pair<std::string_view, std::size_t>, 3> redmoonTopics{{
     {"redmoon_identity", 3}, {"redmoon_mansion", 3}, {"redmoon_history", 2}}};
 for (std::size_t row = 0; row < redmoonTopics.size(); ++row) {
  const auto [node, lines] = redmoonTopics[row];
  if (!selectRedmoonBranch(row, node, lines)) return fail("choose and read a Redmoon-chan topic");
  for (std::size_t i = 0; i < lines; ++i) press(SDL_SCANCODE_RETURN);
 }
 constexpr std::string_view posterFlag = "redmoon_beach_poster";
 if (!selectRedmoonBranch(3, "redmoon_gift", 3) || p_->storyCondition(posterFlag))
  return fail("offer Redmoon-chan's gift before unlocking the poster");
 press(SDL_SCANCODE_RETURN);
 press(SDL_SCANCODE_RETURN);
 press(SDL_SCANCODE_ESCAPE);
 if (p_->campaignDialogue || p_->storyCondition(posterFlag) || !startTalk("redmoon_chan"))
  return fail("cancel Redmoon-chan's gift before the final line");
 press(SDL_SCANCODE_RETURN);
 if (!selectRedmoonBranch(3, "redmoon_gift", 3)) return fail("ask Redmoon-chan for the poster");
 for (int i = 0; i < 3; ++i) press(SDL_SCANCODE_RETURN);
 if (!p_->storyCondition(posterFlag) || !selectRedmoonBranch(4, "redmoon_bye", 1) || redmoonPoses.size() != 3)
  return fail("unlock the poster and choose farewell");
 press(SDL_SCANCODE_RETURN);
 if (p_->campaignDialogue || p_->repairs.load(campaignSave, true) != SaveStatus::Ready ||
     !p_->storyCondition(posterFlag))
  return fail("close Redmoon-chan's conversation and keep the gift after reloading");

 if (!exerciseDoor("bar_service_gate", false))
  return fail("open, cross, close and reopen the bar service gate");
 if (!stair("Upstairs from the living room", "mansion_courtyard_attic_320", "from_living"))
  return fail("reach the second floor from the living room");
 const auto* beachPoster = find("props_depth", "hoshi_beach_poster");
 if (!beachPoster || !p_->objectActive(*beachPoster) ||
     !p_->assets.texture("Mansion/" + property(*beachPoster, "sprite", std::string())))
  return fail("display the unlocked Hoshi beach poster in the mansion");
 if (!openLevelDoor("upper_mari_bridge") || !reach("upper_southeast") ||
     !openLevelDoor("upper_landing_southwest") || !talkTo("alpina_upstairs") ||
     !startTalk("alpina_upstairs") || !sceneContains("my voice on both tapes"))
  return fail("open the second-floor doors with their keys");
 finishTalk();
 for (const auto* spawn : {"start", "upper_gallery",
                           "upper_landing", "upper_bedroom", "upper_east_landing", "upper_southeast",
                           "upper_west_room", "upper_south_corridor", "upper_gallery_entry", "upper_southwest"}) {
  if (!reach(spawn)) return fail("cannot reach second-floor room: " + std::string(spawn));
 }
 const auto* mari = find("entities", "npc_mari");
 if (!mari || p_->objectActive(*mari)) return fail("move Mari from the east wing to the bar after her dialogue");
 if (!stair("To the living room", courtyardRoom, "from_attic"))
  return fail("return to the living room by the second-floor stairs");
 if (!stair("Stairs up", "mansion_courtyard_attic_320", "from_west") ||
     !stair("To the west wing", courtyardRoom, "from_attic_west"))
  return fail("use the west-wing stairs in both directions");
 if (!action("mari_rose_journal") || !p_->courtyard().readClues.contains("mari_rose_journal") ||
     !action("herbs") || !p_->courtyard().hasHerbs || !action("brew") || !p_->courtyard().hasTea)
  return fail("harvest and tea");
 if (!p_->courtyard().introduced || p_->objectActive(*find("entities", "hoshi_kitchen")))
  return fail("keep Hoshi upstairs after visiting the restored kitchen again");
 if (!action("hoshi_kitchen_note")) return fail("find where Hoshi moved when returning to the kitchen");
 if (!find("entities", "cellar_stair_room") || find("entities", "darkroom_max") ||
     find("props_depth", "darkroom_max"))
  return fail("the western stair room connects to the workshop through its north door");
 if (!memoryTrip(MemoryDropKind::Medium, true) || !p_->courtyard().herbsReady || p_->repairs.memory_stars() != 0)
  return fail("first dungeon trip, tea and herb regrowth");
 const auto openVendor = [&](std::string_view station, ShopVendor vendor) {
  return action(station) && p_->shop && p_->shop->vendor == vendor && p_->shop->selected == 0;
 };
 if (!openVendor("bar_shop_south", ShopVendor::Mari)) return fail("shop from the customer side of the bar");
 press(SDL_SCANCODE_ESCAPE);
 press(SDL_SCANCODE_RETURN);
 if (p_->dialogue.empty() || !sceneContains("if you decide to head back down"))
  return fail("talk to Mari from the shop station without opening the sales menu");
 finishTalk();
 if (!startTalk("mari_bartender") || !sceneContains("October sixteenth"))
  return fail("discuss the matching card and rose journal entries");
 finishTalk();
 const auto barBuy = [&](int row = 0) {
  if (!openVendor("bar_shop", ShopVendor::Mari)) return false;
  while (row-- > 0) press(SDL_SCANCODE_DOWN);
  press(SDL_SCANCODE_RETURN);
  press(SDL_SCANCODE_ESCAPE);
  return !p_->shop;
 };
 if (!barBuy() || p_->repairs.courtyard_unlocked("heart") || p_->repairs.memory_orbs() != 2)
  return fail("refuse an unaffordable upgrade at Mari's bar");
 if (!memoryTrip(MemoryDropKind::Small) || !barBuy() || !p_->repairs.courtyard_unlocked("heart") ||
     p_->repairs.memory_orbs() != 0 || !barBuy() || p_->repairs.memory_orbs() != 0 ||
     !stair("To the basement", "mansion_basement_320") || p_->dungeonHealth != dungeonMaxHealth + 1 ||
     !stair("Up to the foyer", courtyardRoom)) return fail("health upgrade and next dungeon entrance");
 p_->repairs.load(campaignSave, true);
 const auto& persisted = p_->courtyard();
 if (!persisted.introduced || !persisted.herbsReady || persisted.hasTea ||
     !persisted.escapedDarkness || !p_->hoshiUpstairs() || persisted.door_key_level() != 2 ||
     !persisted.litSections.contains("hoshi_workbench") || !persisted.litSections.contains("hoshi_bed") ||
     !p_->repairs.courtyard_unlocked("heart") || p_->repairs.memory_stars() != 0)
  return fail("save both chapters, the keys, and the health upgrade");

 HoshiRepairs migrated;
 const auto migratedPath = save.directory / "migrated.json";
 auto oldRoutesPath = migratedPath;
 oldRoutesPath += ".routes.json";
 std::ofstream(oldRoutesPath) << R"({"version":1,"medium":3,"large":2,"introduced":true,"bought_heart":true,"passages":["hall_mari"]})";
 migrated.load(migratedPath, true);
 if (migrated.memory_orbs() != 6 || migrated.memory_stars() != 2 ||
     !migrated.courtyard_unlocked("hall_mari") || !migrated.courtyard_unlocked("heart") ||
     !migrated.courtyard_progress().introduced || migrated.courtyard_progress().metHoshi ||
     !migrated.buy_courtyard_unlock("archive_alpina", 0, 1)) return fail("migrating old courtyard saves");
 migrated.load(migratedPath, true);
 if (migrated.memory_orbs() != 6 || migrated.memory_stars() != 1 ||
     !migrated.courtyard_unlocked("archive_alpina")) return fail("migrating each balance once");
 HoshiRepairs unwritable;
 unwritable.load(save.directory / "missing" / "campaign.json", true);
 unwritable.set_memory_orbs(1);
 auto next = unwritable.courtyard_progress();
 next.litSections.insert("kitchen_center");
 if (unwritable.commit_courtyard(std::move(next), 1) || unwritable.memory_orbs() != 1 ||
     !unwritable.courtyard_progress().litSections.empty())
  return fail("keep memory and light consistent when the save fails");

 p_->hallRandom.seed(42027);
 const auto enterCourtyardFloor = [&] {
  return p_->load("mansion_courtyard_attic_320", "start") && p_->load(courtyardRoom, "start");
 };
 if (!enterCourtyardFloor() || !p_->ghostPackProfile() || p_->ghostPackProfile()->retreat ||
     p_->map.combatArea->packs.empty())
  return fail("spawning groups across the hall and the entire corridor");
 const auto packActors = [&](std::size_t packIndex) {
  const auto& pack = p_->map.combatArea->packs[packIndex];
  auto first = p_->layer("entities")->objects.begin() + pack.firstGhost;
  return std::pair{first, first + pack.capacity};
 };
 const auto livingInPack = [&](std::size_t packIndex) {
  const auto [first, last] = packActors(packIndex);
  return std::count_if(first, last, [](const Object& ghost) { return ghost.visible && ghost.combat->health > 0; });
 };
 std::vector<SDL_FPoint> firstAnchors;
 for (std::size_t i = 0; i < p_->map.combatArea->packs.size(); ++i) {
  const auto& pack = p_->map.combatArea->packs[i];
  const auto [first, last] = packActors(i);
  const auto count = livingInPack(i);
  if (!pack.anchor || count < 2 || count > pack.capacity || first->combat->kind != EnemyKind::Crawler)
   return fail("placing a melee-led group in each sector");
  if (pack.ambush && (first + count - 1)->combat->kind != EnemyKind::Lurker)
   return fail("placing a lurker in the ambush sectors");
  for (auto ghost = first; ghost != last && ghost->visible; ++ghost) {
   const auto feet = p_->characterFeet(*ghost);
   const auto kind = ghost->combat->kind;
   if (!SDL_PointInRectFloat(&feet, &pack.bounds) || p_->blocked(feet.x, feet.y) ||
       std::hypot(feet.x - p_->x, feet.y - p_->y) <= 7.f * tile ||
       (kind != EnemyKind::Crawler && kind != EnemyKind::Lurker && kind != EnemyKind::Bat && kind != EnemyKind::Blob) ||
       ghost->combat->tier != EnemyTier::Normal)
    return fail("forming groups on clear tiles outside view");
  }
  firstAnchors.push_back(*pack.anchor);
 }
 const auto refreshPacks = [&] { p_->nextHallSpawnCheck = p_->idleTime; p_->updateHallGhostPacks(); };
 const auto beforeClear = livingInPack(0);
 packActors(0).first->combat->health = 0;
 const auto oldAnchor = firstAnchors.front();
 p_->x = oldAnchor.x;
 p_->y = oldAnchor.y + 32.f * tile;
 refreshPacks();
 if (livingInPack(0) != beforeClear - 1) return fail("keeping survivors when Max leaves the sector");
 {
  const auto [first, last] = packActors(0);
  for (auto ghost = first; ghost != last; ++ghost) ghost->combat->health = 0;
 }
 p_->y = oldAnchor.y + 20.f * tile;
 refreshPacks();
 if (!p_->load(courtyardRoom, "", true) || livingInPack(0) != 0)
  return fail("leaving a cleared sector empty at twenty tiles and after a same-floor reload");
 p_->y = oldAnchor.y + 32.f * tile;
 refreshPacks();
 if (livingInPack(0) < 2) return fail("repopulating a cleared sector beyond twenty tiles");
 if (!enterCourtyardFloor()) return fail("returning to repopulate the floor");
 bool rerolled = false;
 for (std::size_t i = 0; i < firstAnchors.size(); ++i) {
  const auto& anchor = p_->map.combatArea->packs[i].anchor;
  if (!anchor || livingInPack(i) < 2) return fail("restocking the groups when Max returns to the floor");
  rerolled |= anchor->x != firstAnchors[i].x || anchor->y != firstAnchors[i].y;
 }
 if (!rerolled) return fail("rerolling group positions on floor return");
 if (!p_->load("mansion_courtyard_attic_320", "start") || !p_->load(courtyardRoom, "from_attic"))
  return fail("returning to the living room by the attic stairs");
 for (const auto& actor : p_->layer("entities")->objects) {
  if (!actor.combat || !actor.visible || actor.encounter || room_miniboss(actor.combat->kind)) continue;
  const auto feet = p_->characterFeet(actor);
  if (std::hypot(feet.x - p_->x, feet.y - p_->y) <= 7.f * tile)
   return fail("keeping new groups away from the floor arrival point");
 }

 if (!p_->load(courtyardRoom, "yard") || p_->playerInArena() ||
     p_->vignette.opacity != mediumVignette.opacity || p_->vignette.pulseAmplitude != 0.f)
  return fail("use the steady hall vignette in the safe yard");
 p_->nextHallSpawnCheck = INFINITY;
 auto& hallActors = p_->layer("entities")->objects;
 for (auto& actor : hallActors) if (actor.combat) actor.visible = false;
 const auto fixture = packActors(0).first;
 *fixture = p_->map.combatArea->ghostTypes.at(EnemyKind::Crawler);
 const auto& batTemplate = p_->map.combatArea->ghostTypes.at(EnemyKind::Bat);
 p_->placeHallGhost(*(fixture+1), *fixture, p_->characterFeet(batTemplate),p_->map.combatArea->bounds);
 fixture->combat->patrolDelay = (fixture + 1)->combat->patrolDelay = p_->idleTime;
 (fixture+1)->combat->alerted = true;
 (fixture+1)->combat->phase = AttackPhase::Recover;
 (fixture+1)->combat->attackTime = 60.f;
 const auto* crawler = &*fixture;
 const auto* secondCrawler = &*(fixture + 1);
 if (!reach("hall")) return fail("entering the hall encounter");
 p_->update(.25f, keys.data());
 if (!p_->playerInArena() || p_->targetVignette().opacity != mediumVignette.opacity ||
     p_->vignette.opacity != mediumVignette.opacity ||
     p_->vignette.pulseAmplitude != 0.f)
  return fail("keep the steady vignette when entering the hall from the yard");
 const SDL_FPoint hallPosition{p_->x, p_->y};
 const auto secondCrawlerFeet = p_->characterFeet(*secondCrawler);
 p_->y = secondCrawlerFeet.y;
 for (const float tiles : {1.f, 3.f, 6.f}) {
  p_->x = secondCrawlerFeet.x + tiles * p_->map.tile;
  if (p_->characterOpacity(*secondCrawler) != 1.f) return fail("keep powered hall shadows opaque at any distance");
 }
 p_->x = hallPosition.x;
 p_->y = hallPosition.y;
 const auto standByCrawler = [&] {
  const auto feet = p_->characterFeet(*crawler);
  p_->x = feet.x + 14.f;
  p_->y = feet.y;
  p_->dir = 2;
 };
 standByCrawler();
 const int health = p_->dungeonHealth;
 for (int i = 0; i < 50 && p_->dungeonHealth == health; ++i) p_->update(.03f, keys.data());
 if (p_->dungeonHealth != health - 1) return fail("taking damage from a hall monster");
 for (int i = 0; i < 2; ++i) {
  standByCrawler();
  press(SDL_SCANCODE_SPACE);
  for (int j = 0; j < (i == 0 ? 17 : 5); ++j) p_->update(.03f, keys.data());
 }
 if (crawler->combat->health != 0 || !secondCrawler->visible ||
     secondCrawler->combat->phase == AttackPhase::Flee || p_->enemiesRemaining() != 1)
  return fail("keep nearby shadows in combat after one is killed");
 if (!p_->load(courtyardRoom, "", true) || p_->enemiesRemaining() != 1)
  return fail("keep the surviving shadow after reloading the current map");
 if (!reach("yard")) return fail("leaving the hall after the encounter");
 p_->update(.6f, keys.data());
 if (p_->playerInArena() || p_->vignette.opacity != mediumVignette.opacity)
  return fail("keep the hall vignette outside after the encounter");
 if (!reach("hall")) return fail("reentering the hall");
 p_->repairs.set_memory_orbs(2);
 p_->dungeonHealth = 1;
 p_->dungeonGrace = 0.f;
 p_->damageInCombat(1);
 if (!p_->stairTransition || p_->stairTransition->spawn != "kitchen" || !wait() ||
     p_->message != "Max woke up in the kitchen." || p_->repairs.memory_orbs() != 2)
  return fail("returning to the restored kitchen after defeat in the hall");
 for (const auto* spawn : {"living", "alpina", "wardrobe"}) {
  if (!p_->load(courtyardRoom, spawn) || p_->vignette.opacity != weakVignette.opacity ||
      p_->vignette.pulseAmplitude != 0.f)
   return fail("using a steady weak vignette in the occupied rooms");
 }
 if (!p_->load(courtyardRoom, "greenhouse") || p_->vignette.opacity != mediumVignette.opacity ||
     p_->vignette.pulseAmplitude != 0.f)
  return fail("using a steady medium vignette in the greenhouse");
 const SDL_FPoint greenhouseView{p_->x, p_->y};
 const auto* station = find("entities", "greenhouse_repair");
 const auto* shards = find("props_depth", "Керамические осколки");
 if (!station || !shards || !p_->objectActive(*shards) ||
     !captureFrame("greenhouse-damaged", greenhouseView))
  return fail("show the greenhouse damage on an existing save");
 const int greenhouseCost = property(*station, "memory_cost", 0);
 if (greenhouseCost < 1) return fail("set a memory cost for greenhouse restoration");
 p_->repairs.set_memory_orbs(greenhouseCost - 1);
 if (!action("greenhouse_repair") || p_->roomRestored("greenhouse") ||
     p_->repairs.memory_orbs() != greenhouseCost - 1 || !p_->objectActive(*shards))
  return fail("refuse greenhouse restoration without enough memory");
 p_->repairs.set_memory_orbs(greenhouseCost + 1);
 if (!action("greenhouse_repair") || !p_->roomRestored("greenhouse") ||
     p_->repairs.memory_orbs() != 1 || p_->objectActive(*shards) || p_->inspectionTarget() == station ||
     !captureFrame("greenhouse-restored", greenhouseView))
  return fail("charge once and clear the greenhouse damage immediately");
 if (p_->repairs.load(campaignSave, true) != SaveStatus::Ready ||
     !p_->load(courtyardRoom, "greenhouse") || !p_->roomRestored("greenhouse") ||
     p_->repairs.memory_orbs() != 1 || !action("herbs") || !p_->courtyard().hasHerbs)
  return fail("keep the greenhouse restored and still let the player harvest after reloading");

 p_->repairs.set_memory_orbs(5);
 if (!p_->load(courtyardRoom, "dining") || !openVendor("dining_shop", ShopVendor::Hoshi) ||
     !p_->objectActive(*find("entities", "hoshi_merchant")) || !captureFrame("hoshi-shop"))
  return fail("meet Hoshi and open the dining room shop after her move upstairs");
 for (int i = 0; i < provisionLimit + 1; ++i) press(SDL_SCANCODE_RETURN);
 if (p_->courtyard().count(Provision::Meal) != provisionLimit || p_->repairs.memory_orbs() != 2)
  return fail("charge once per meal and refuse a purchase above the stock limit");
 press(SDL_SCANCODE_DOWN);
 press(SDL_SCANCODE_RETURN);
 press(SDL_SCANCODE_RETURN);
 press(SDL_SCANCODE_ESCAPE);
 p_->repairs.load(campaignSave, true);
 if (p_->shop || p_->repairs.memory_orbs() != 0 || p_->courtyard().count(Provision::Meal) != provisionLimit ||
     p_->courtyard().count(Provision::SpeedDrink) != 2)
  return fail("restore both purchased provisions and the resulting balance from disk");
 press(SDL_SCANCODE_H);
 if (p_->courtyard().count(Provision::Meal) != provisionLimit)
  return fail("keep the meal when health is already full");
 p_->dungeonHealth = p_->maxDungeonHealth() - 3;
 press(SDL_SCANCODE_H);
 if (p_->courtyard().count(Provision::Meal) != provisionLimit - 1 || p_->dungeonHealth != p_->maxDungeonHealth() - 1)
  return fail("spend one meal to restore two hearts");
 const float beforeDrink = p_->walkingSpeed();
 press(SDL_SCANCODE_R);
 press(SDL_SCANCODE_R);
 if (p_->courtyard().count(Provision::SpeedDrink) != 1 ||
     std::abs(p_->walkingSpeed() - beforeDrink * 1.25f) > .01f)
  return fail("use one drink and preserve the second while the speed effect is active");
 if (!p_->load(upperFloor, "from_west") || p_->speedBoost <= 0.f)
  return fail("keep the running effect when changing floors");
 p_->update(speedDrinkSeconds + .01f, keys.data());
 if (p_->speedBoost != 0.f || p_->walkingSpeed() != p_->playerSpeed())
  return fail("expire the speed effect with gameplay time");

 p_->repairs.set_memory_orbs(5);
 if (!p_->load(courtyardRoom, "bar") || !openVendor("bar_shop_south", ShopVendor::Mari) ||
     !p_->objectActive(*find("entities", "mari_bartender")) || !captureFrame("mari-shop"))
  return fail("meet Mari at the bar and open her catalog from the customer side");
 press(SDL_SCANCODE_RETURN);
 if (p_->repairs.memory_orbs() != 5) return fail("never charge again for a purchased upgrade");
 press(SDL_SCANCODE_ESCAPE);
 if (!barBuy(1) || p_->repairs.memory_orbs() != 1 || !p_->playerUpgrade("strike_power"))
  return fail("buy the permanent attack upgrade from Mari");
 p_->repairs.set_memory_orbs(3);
 if (!barBuy(2) || p_->repairs.memory_orbs() != 0) return fail("buy the permanent walking upgrade from Mari");
 p_->repairs.load(campaignSave, true);
 if (!p_->load("mansion_basement_320", "from_hall") ||
     std::abs(p_->walkingSpeed() - p_->playerSpeed() * 1.10f) > .01f ||
     p_->courtyard().count(Provision::Meal) != provisionLimit - 1 || p_->courtyard().count(Provision::SpeedDrink) != 1)
  return fail("apply the saved permanent speed upgrade and keep used provisions spent");
 auto& dungeonActors = p_->layer("entities")->objects;
 const auto target = std::find_if(dungeonActors.begin(), dungeonActors.end(), [](const auto& actor) {
  return actor.visible && actor.combat && actor.combat->health >= 3;
 });
 if (target == dungeonActors.end()) return fail("find an enemy to verify the permanent attack upgrade");
 const auto targetFeet = p_->characterFeet(*target);
 const int originalHealth = target->combat->health;
 for (int facing = 0; facing < int(strikeDirections.size()); ++facing) {
  const auto direction = strikeDirections[facing];
  p_->x = targetFeet.x - direction.x * 16;
  p_->y = targetFeet.y - direction.y * 16;
  if (p_->blocked(p_->x, p_->y) || !p_->strikeReaches(*target, direction)) continue;
  p_->dir = facing;
  p_->applyStrike();
  break;
 }
 if (target->combat->health != originalHealth - 2) return fail("deal an extra point of damage after buying the upgrade");

 if (!screenshots.empty()) {
  fs::create_directories(screenshots);
  constexpr std::array rooms{
    "yard", "hall", "bar", "library", "rear_yard", "cemetery", "operating_room", "alpina", "gallery", "kitchen", "greenhouse",
    "darkroom", "dining", "west_stairs", "storage", "living", "wardrobe", "toilet"
  };
  const auto capture = [&](const char* map, const char* spawn, const char* label) {
   if (!p_->load(map, spawn) || p_->blocked(p_->x, p_->y)) return false;
   p_->floorNotice = p_->messageTime = 0.f;
   return captureFrame(label);
  };
  for (const auto* spawn : rooms)
   if (!capture(courtyardRoom, spawn, spawn)) return fail(spawn);
  if (!capture("mansion_courtyard_attic_320", "start", "workshop") ||
      !capture("mansion_courtyard_attic_320", "upper_gallery", "upper_gallery") ||
      !capture("mansion_courtyard_attic_320", "upper_landing", "upper_landing")) return fail("supporting rooms");
 }
 std::cout << "Courtyard walkthrough: power, dialogue, radio, restoration, checkpoints, routes, combat, tea and upgrades passed.\n";
 return true;
}

bool Exploration::self_test_mari_wing(const std::string& screenshots) {
 const TestRepairSave save;
 if (p_->map.name != mansionRoom || save.directory.empty()) return false;
 const auto progress = save.directory / "repairs.json";
 p_->repairs.load(progress);
 p_->repairs.set_memory_orbs(5);

 using Point = std::pair<int, int>;
 auto position = [&]() -> Point { return {int(p_->x), int(p_->y)}; };
 auto seek = [&](auto goal) {
  const Point start = position();
  std::vector<Point> queue{start};
  std::map<Point, Point> previous{{start, start}};
  for (size_t i = 0; i < queue.size(); ++i) {
   const auto [x, y] = queue[i];
   p_->x = float(x);
   p_->y = float(y);
   if (goal(queue[i])) {
    std::vector<Point> route;
    for (Point at = queue[i]; at != start; at = previous.at(at)) route.push_back(at);
    p_->x = float(start.first);
    p_->y = float(start.second);
    for (auto it = route.rbegin(); it != route.rend(); ++it) {
     p_->move(float(it->first) - p_->x, float(it->second) - p_->y);
     if (position() != *it) return false;
    }
    return true;
   }
   constexpr std::array<Point, 4> moves{{{2, 0}, {-2, 0}, {0, 2}, {0, -2}}};
   for (const auto& [dx, dy] : moves) {
    const Point next{x + dx, y + dy};
    if (next.first < 16 || next.first > 750 || next.second < 110 || next.second > 368 ||
        previous.count(next) || p_->blocked(float(next.first), float(next.second))) continue;
    previous.emplace(next, queue[i]);
    queue.push_back(next);
   }
  }
  p_->x = float(start.first);
  p_->y = float(start.second);
  return false;
 };

 const auto walk = [&](Point target) { return seek([&](Point point) { return point == target; }); };
 const auto target = [&](RepairProp prop) {
  const auto* object = p_->inspectionTarget();
  return object && object->type == "repair" && object->repair == prop;
 };
 const auto capture = [&](const char* name) {
  if (screenshots.empty()) return true;
  p_->messageTime = 0;
  p_->dir = 1;
  p_->resetCamera();
  p_->app.begin_frame();
  p_->draw();
  return p_->app.screenshot((fs::path(screenshots) / (std::string(name) + ".png")).string());
 };
 const auto repair = [&](RepairProp prop, int checkFrame = 0, const char* shot = nullptr) {
  if (!seek([&](Point) { return target(prop); })) return false;
  p_->interact();
  if (!p_->repairs.active()) return false;
  bool checked = !shot;
  const bool keys[SDL_SCANCODE_COUNT]{};
  for (int step = 0; p_->repairs.active() && step < 100; ++step) {
   p_->update(.05f, keys);
   if (!checked && p_->repairs.active() && p_->repairs.frame(prop) >= checkFrame) {
    if (!capture(shot)) return false;
    checked = true;
   }
  }
  return checked && !p_->repairs.active() && !p_->repairs.next(prop);
 };
 if (!screenshots.empty()) fs::create_directories(screenshots);
 if (p_->blocked(697, 320) || !p_->blocked(728, 328) ||
     !p_->blocked(568, 220) || !p_->blocked(712, 250) ||
     !p_->blocked(24, 154) || !p_->blocked(56, 155) || !p_->blocked(734, 294) ||
     p_->blocked(72, 155) ||
     !walk({578, 296}) || !capture("01-kitchen-before")) {
  std::cerr << "Mari wing: the initial furniture collision is invalid\n";
  return false;
 }
 for (const auto prop : {RepairProp::KitchenPile, RepairProp::KitchenLeak, RepairProp::KitchenFloor}) {
  if (prop == RepairProp::KitchenPile) {
   if (!seek([&](Point) { return target(prop); })) return false;
   p_->interact();
   if (p_->repairs.active() || p_->message != starRequired) return false;
   p_->repairs.set_memory_stars(1);
  }
  if (!repair(prop)) {
   std::cerr << "Mari wing: cannot reach kitchen repair " << int(prop) << '\n';
   return false;
  }
 }
 if (!walk({578, 296}) || !capture("02-kitchen-after") || !walk({72, 164}) ||
     !capture("03-closet-before")) {
  std::cerr << "Mari wing: cannot walk from the east wing to the west closet\n";
  return false;
 }
 if (!repair(RepairProp::Bed, 24, "04-hoshi-bed-repair") || !repair(RepairProp::Lantern) ||
     p_->repairs.frame(RepairProp::Bed) != 32 || p_->repairs.frame(RepairProp::MariBed) != 0 ||
     !walk({72, 164}) || !capture("05-closet-after")) {
  std::cerr << "Mari wing: Hoshi's bed or lantern could not be repaired independently\n";
  return false;
 }
 if (!walk({694, 254}) || !capture("06-mari-room-before")) {
  std::cerr << "Mari wing: cannot reach Mari's bedroom\n";
  return false;
 }
 for (const auto prop : {RepairProp::Floor, RepairProp::Window}) {
  if (!repair(prop)) {
   std::cerr << "Mari wing: cannot repair Mari's floor or window (" << int(prop) << ")\n";
   return false;
  }
 }
 if (p_->repairs.memory_orbs() != 0 || p_->repairs.start(RepairProp::MariBed)) return false;
 p_->repairs.set_memory_orbs(1);
 if (!repair(RepairProp::MariBed, 21, "07-mari-bed-repair") ||
     !walk({694, 254}) || !capture("08-mari-room-after")) {
  std::cerr << "Mari wing: Mari's bed or repaired bedroom is unreachable\n";
  return false;
 }
 p_->repairs.load(progress);
 if (p_->repairs.memory_stars() != 0 || p_->repairs.memory_orbs() != 0 || p_->repairs.next(RepairProp::KitchenFloor) ||
     p_->repairs.next(RepairProp::KitchenPile) || p_->repairs.next(RepairProp::Window) ||
     p_->repairs.frame(RepairProp::Bed) != 32 || p_->repairs.frame(RepairProp::MariBed) != 28 ||
     p_->blocked(697, 320) || p_->blocked(728, 328) ||
     p_->blocked(568, 220) || p_->blocked(712, 250) ||
     !p_->blocked(24, 154) || !walk({72, 164}) || !walk({244, 286}) ||
     !p_->load("mansion_attic_320", "start") || !p_->load(mansionRoom, "from_attic") ||
     p_->map.name != mansionRoom) {
  std::cerr << "Mari wing: the repaired passage or saved progress is invalid\n";
  return false;
 }
 std::ofstream(progress) << R"({"version":2,"floor":true,"bed":2,"window":4,"lantern":true,"kitchen":7,"memory_orbs":1000})";
 p_->repairs.load(progress);
 if (p_->repairs.memory_orbs() != 999 || p_->repairs.next(RepairProp::Bed) || p_->repairs.next(RepairProp::Window) ||
     p_->repairs.next(RepairProp::Floor) || !p_->repairs.next(RepairProp::MariBed)) return false;
 std::cout << "Mari wing: route, repairs and saved collisions passed\n";
 return true;
}

bool Exploration::self_test_mansion_walk(const std::string& screenshots) {
 const auto& map = p_->map;
 if (map.name != mansionRoom || map.tile != 16 || map.speed <= 0) return false;
 const TestRepairSave save;
 if (save.directory.empty()) return false;
 const auto progress = save.directory / "repairs.json";
 p_->repairs.load(progress);
 p_->orbRandom.seed(2027);
 const auto tileIndex = [&](int x, int y) { return y * map.w + x; };
 const auto world = [&](int tile) { return (tile + .5f) * map.tile; };
 std::array<bool, SDL_SCANCODE_COUNT> keys{};
 const auto press = [&](SDL_Scancode key) {
   keys[key] = true;
   p_->update(0.f, keys.data());
   keys[key] = false;
   p_->update(0.f, keys.data());
 };
 const auto walk = [&](int goalX, int goalY) {
   const int start = tileIndex(int(p_->x) / map.tile, int(p_->y) / map.tile);
   const int goal = tileIndex(goalX, goalY);
   std::vector<int> parent(map.w * map.h, -1), open{start};
   parent[start] = start;
   constexpr int delta[][2] = {{0,-1},{1,0},{0,1},{-1,0}};
   for (size_t cursor = 0; cursor < open.size() && parent[goal] == -1; ++cursor) {
     const int current = open[cursor];
     for (const auto& step : delta) {
       const int x = current % map.w + step[0], y = current / map.w + step[1];
       if (x < 0 || x >= map.w || y < 0 || y >= map.h) continue;
       const int next = tileIndex(x, y);
       if (parent[next] != -1) continue;
       bool clear = true;
       for (int substep = 1; substep <= 8 && clear; ++substep) {
         const float distance = substep * map.tile / 8.f;
         clear = !p_->blocked(world(current % map.w) + step[0] * distance,
                              world(current / map.w) + step[1] * distance);
       }
       if (!clear) continue;
       parent[next] = current;
       open.push_back(next);
     }
   }
   if (parent[goal] == -1) return false;
   std::vector<int> path;
   for (int tile = goal; tile != start; tile = parent[tile]) path.push_back(tile);
   for (auto next = path.rbegin(); next != path.rend(); ++next) {
     const float x = world(*next % map.w), y = world(*next / map.w);
     const float dx = x - p_->x, dy = y - p_->y;
     const float duration = std::hypot(dx, dy) / map.speed;
     const SDL_Scancode key = std::abs(dx) > std::abs(dy) ?
         (dx > 0 ? SDL_SCANCODE_D : SDL_SCANCODE_A) : (dy > 0 ? SDL_SCANCODE_S : SDL_SCANCODE_W);
     keys[key] = true;
     for (int substep = 0; substep < 6; ++substep) p_->update(duration / 6, keys.data());
     keys[key] = false;
     if (std::hypot(x - p_->x, y - p_->y) > .05f) {
       std::cerr << "Movement stopped at " << p_->x << ',' << p_->y
                 << " on the way to " << x << ',' << y << '\n';
       return false;
     }
     p_->x = x;
     p_->y = y;
   }
   p_->update(0.f, keys.data());
   return true;
 };
 const auto capture = [&](const char* name) {
   if (screenshots.empty() || !name) return true;
   p_->app.begin_frame();
   p_->draw();
   return p_->app.screenshot((fs::path(screenshots) / (std::string(name) + ".png")).string());
 };
 const auto visit = [&](int x, int y, const char* name) {
   if (!walk(x, y)) {
     std::cerr << "Mansion walkthrough could not reach tile " << x << ", " << y << '\n';
     return false;
   }
   return capture(name);
 };
 const auto inspect = [&](const char* target, const char* name) {
   const auto& entities = p_->layer("entities")->objects;
   const auto found = std::find_if(entities.begin(), entities.end(), [&](const Object& o) {return o.name==target;});
   p_->message.clear();
   press(SDL_SCANCODE_E);
   if (found == entities.end() || p_->message.empty() ||
       p_->message != property(*found, "message", std::string())) {
     std::cerr << "Mansion walkthrough expected " << target << ", got: " << p_->message << '\n';
     return false;
   }
   if (!capture(name)) return false;
   p_->messageTime = 0.f;
   return true;
 };
 const auto useStairs = [&](const char* destination, int direction, float spawnX, float spawnY,
                            const char* stairShot, const char* arrivalShot) {
   const auto* stair = p_->stairAt(18.f);
   if (!stair || property(*stair, "target_room", std::string()) != destination) return false;
   const auto origin = p_->map.name;
   const float halfway = stair->y + stair->h / 2.f;
   const auto key = direction < 0 ? SDL_SCANCODE_W : SDL_SCANCODE_S;
   constexpr float dt = 1.f / 60.f;
   keys[key] = true;
   for (int step = 0; step < 100 && (p_->y - halfway) * direction < 0.f; ++step) p_->update(dt, keys.data());
   keys[key] = false;
   const float stoppedY = p_->y;
   for (int step = 0; step < 30; ++step) p_->update(dt, keys.data());
   if (std::abs(p_->y - halfway) > 2.f || p_->y != stoppedY || p_->stairTransition ||
       p_->map.name != origin || !capture(stairShot)) return false;

   keys[key] = true;
   for (int step = 0; step < 100 && !p_->stairTransition; ++step) p_->update(dt, keys.data());
   if (p_->map.name != origin || !p_->stairTransition) return false;
   for (int step = 0; step < 60 && p_->stairTransition; ++step) p_->update(dt, keys.data());
   if (p_->stairTransition || p_->map.name != destination || p_->x != spawnX || p_->y != spawnY ||
       p_->dir != (direction < 0 ? 1 : 0) || p_->blocked(spawnX, spawnY) || !capture(arrivalShot)) return false;
   // Continuing to hold the approach key should walk off the landing into the new floor.
   const float landingStep = p_->map.tile / p_->map.speed / 8.f;
   for (int step = 0; step < 8; ++step) p_->update(landingStep, keys.data());
   keys[key] = false;
   p_->update(0.f, keys.data());
   if (p_->stairTransition || p_->map.name != destination || (p_->y - spawnY) * direction < 5.f) return false;
   return true;
 };
 if (!visit(19,16,"32-attic-approach") ||
     !useStairs("mansion_attic_320",-1,136,104,"33-climb-to-attic","34-attic") ||
     !visit(8,2,"35-attic-window") || !inspect("Круглое окно","36-attic-window-inspect") ||
     !visit(8,5,"37-attic-return") ||
     !useStairs(mansionRoom,1,312,264,"38-descend-from-attic","39-hall-from-attic") ||
     !visit(27,19,"40-basement-approach") ||
     !useStairs("mansion_basement_320",1,152,72,"41-descend-to-basement","42-basement") ||
     !visit(5,7,"43-boiler") || !inspect("Старый котёл","44-boiler-inspect")) {
   std::cerr << "Mansion stair walkthrough failed at " << p_->map.name << " (" << p_->x << ',' << p_->y << ")\n";
   return false;
 }

 constexpr float frameTime = 1.f / 60.f;
 const auto idle = [&](int frames) {
   for (int step=0; step<frames; ++step) p_->update(frameTime, keys.data());
 };
 const auto placeForStrike = [&](const Object& monster, float range) {
   const auto feet = p_->characterFeet(monster);
   for (int direction=0; direction<int(strikeDirections.size()); ++direction) {
     const auto facing = strikeDirections[direction];
     p_->x = feet.x-facing.x*range;
     p_->y = feet.y-facing.y*range;
     if (p_->blocked(p_->x,p_->y) || !p_->strikeReaches(monster,facing)) continue;
     if (monster.combat->kind == EnemyKind::Antler && monster.combat->phase == AttackPhase::Ready &&
         monster.combat->alerted && dot(monster.combat->facing,{-facing.x,-facing.y}) >= .6f) continue;
     p_->dir = direction;
     return true;
   }
   return false;
 };
 const auto firstEnemy = [&]() -> Object* {
   for (auto& monster : p_->layer("entities")->objects) {
     if (monster.visible && monster.combat && monster.combat->health>0) return &monster;
   }
   return nullptr;
 };
 const auto waitForWindup = [&]() {
   const auto* monster = firstEnemy();
   if (!monster || !placeForStrike(*monster,14.f)) return false;
   for (int i=0; i<85 && monster->combat->phase!=AttackPhase::Windup; ++i) idle(1);
   p_->resetCamera();
   return monster->combat->phase==AttackPhase::Windup;
 };
 const auto dungeonError = [&](const char* stage) {
   std::cerr << "Dungeon walkthrough failed " << stage << " on tier " << p_->dungeonDepth << '\n';
   return false;
 };
 if (p_->dungeonDepth!=1 || p_->enemiesRemaining()!=2 || !visit(9,12,nullptr)) return dungeonError("at entry");
 const float basementCrest = p_->vignetteOpacityAt(vignettePulsePeriod / 4.f);
 const float basementTrough = p_->vignetteOpacityAt(vignettePulsePeriod * .75f);
 if (p_->vignette.opacity != heavyVignette.opacity || basementTrough <= mediumVignette.opacity ||
     basementCrest - basementTrough < .035f || basementCrest - basementTrough > .06f ||
     std::abs(basementCrest - p_->vignetteOpacityAt(vignettePulsePeriod * 1.25f)) > .0001f)
   return dungeonError("using a heavy vignette with a gentle pulse");
 keys[SDL_SCANCODE_S] = true;
 idle(65);
 keys[SDL_SCANCODE_S] = false;
 p_->update(0.f,keys.data());
 if (p_->stairTransition || std::abs(p_->y-245.9f)>.05f || p_->enemiesRemaining()!=2 || !capture("45-gate-locked"))
   return dungeonError("at the locked gate");
 p_->messageTime = 0.f;
 if (!waitForWindup() || !capture("46-basement-combat")) return dungeonError("at the first attack");
 const int healthBeforeHit = p_->dungeonHealth;
 const float damageOpacityBeforeHit = p_->vignetteDamageOpacity(heavyVignette.opacity);
 idle(43);
 const float addedOpacity = p_->vignetteDamageOpacity(heavyVignette.opacity) - damageOpacityBeforeHit;
 if (p_->dungeonHealth != healthBeforeHit - 1 || p_->stairTransition ||
     std::abs(addedOpacity - heavyVignette.opacity / p_->maxDungeonHealth()) > .0001f)
   return dungeonError("darkening the vignette after taking damage");

 constexpr const char* tiers[] = {"mansion_basement_320", "mansion_basement_cistern_320", "mansion_basement_stores_320"};
 constexpr int exits[] = {9,12,6};
 for (unsigned depth=1; depth<=10; ++depth) {
   const int enemyCount = depth==10 ? 1 : depth==1 ? 2 : depth<5 ? 3 : 4;
   if (p_->dungeonDepth!=depth || p_->enemiesRemaining()!=enemyCount)
     return dungeonError("counting the monsters");
   // Each combat fixture after the first starts with a full health budget.
   if (depth > 1) p_->dungeonHealth = p_->maxDungeonHealth();
   if (depth == 10) {
     const auto* guardian = firstEnemy();
     if (!guardian || guardian->combat->kind != EnemyKind::HornedBeast || guardian->combat->tier != EnemyTier::Legendary ||
         guardian->combat->health != 8 || enemyDamage(*guardian->combat) != 4 ||
         !placeForStrike(*guardian,28.f))
       return dungeonError("entering the first guardian floor");
     p_->resetCamera();
     if (!capture("56-horned-guardian")) return dungeonError("rendering the guardian");
   }
   int misses = 0;
   while (const auto* monster = firstEnemy()) {
     const int health = monster->combat->health;
     const bool splitting = depth == 1 && monster->combat->kind == EnemyKind::TwoHeaded && health == 1;
     if (!placeForStrike(*monster,28.f) && !placeForStrike(*monster,20.f)) return dungeonError("positioning for a strike");
     press(SDL_SCANCODE_SPACE);
     idle(26);
     if (!p_->stairTransition && monster->combat->health == health && ++misses < 3) continue;
     if (p_->stairTransition || monster->combat->health!=health-1) {
       std::cerr << "Player health: " << p_->dungeonHealth << ", enemy kind: " << int(monster->combat->kind)
                 << ", enemy health: " << health << " -> " << monster->combat->health << '\n';
       return dungeonError("fighting the monsters");
     }
     misses = 0;
     if (splitting) {
       std::vector<SDL_FPoint> blobs;
       for (const auto& actor : p_->layer("entities")->objects) {
         if (!actor.visible || !actor.combat || actor.combat->kind != EnemyKind::Blob) continue;
         const auto feet = p_->characterFeet(actor);
         if (actor.combat->health != enemy_profile(EnemyKind::Blob).health || !p_->arenaSpaceFree(feet))
           return dungeonError("spawning each blob unharmed on clear floor");
         blobs.push_back(feet);
       }
       if (blobs.size() != 2 || std::hypot(blobs[0].x - blobs[1].x, blobs[0].y - blobs[1].y) < 4.f)
         return dungeonError("splitting the two-headed enemy into two distinct blobs");
       const int remaining = p_->enemiesRemaining();
       press(SDL_SCANCODE_F5);
       if (remaining < 2 || p_->enemiesRemaining() != remaining) return dungeonError("keeping both blobs on reload");
     }
   }
   if (depth==1) {
     idle(138);
     const auto dropCount = p_->memoryDrops.size();
     press(SDL_SCANCODE_F5);
     if (p_->enemiesRemaining()!=0 || p_->dungeonDepth!=1 || p_->memoryDrops.size()!=dropCount)
       return dungeonError("keeping the floor cleared");
   }
   if (depth == 10) {
     if (p_->memoryDrops.size() != 1 || p_->memoryDrops.front().kind != MemoryDropKind::Star ||
         p_->repairs.memory_stars() != 0) return dungeonError("dropping one star at the guardian");
     const auto feet = p_->memoryDrops.front().feet;
     press(SDL_SCANCODE_F5);
     if (p_->memoryDrops.size() != 1 || p_->memoryDrops.front().feet.x != feet.x ||
         p_->memoryDrops.front().feet.y != feet.y || p_->enemiesRemaining() != 0)
       return dungeonError("keeping the star after a floor reload");
     p_->messageTime = 0.f;
     p_->resetCamera();
     if (!capture("57-memory-star")) return dungeonError("rendering the star on the floor");
     p_->x = feet.x; p_->y = feet.y;
     idle(1);
     if (p_->memoryDrops.size() != 1 || p_->repairs.memory_stars() != 0)
       return dungeonError("keeping a fresh star on the floor when touched");
     idle(60);
     p_->repairs.load(progress);
     if (!p_->memoryDrops.empty() || p_->repairs.memory_stars() != 1)
       return dungeonError("collecting and saving the star");
   }
   for (int i = 0; i < 125 && !p_->blobPuddles.empty(); ++i) idle(1);
   p_->x=152.f;p_->y=88.f;
   const int health = p_->dungeonHealth;
   const char* arrival = depth==1 ? "48-cistern" : depth==2 ? "49-stores" : nullptr;
   if (!visit(exits[(depth-1)%3],12,depth==1?"47-gate-open":nullptr) ||
       !useStairs(tiers[depth%3],1,152,72,nullptr,arrival) || p_->dungeonDepth!=depth+1 ||
       p_->dungeonHealth!=health || !p_->memoryDrops.empty())
     return dungeonError("descending with carried damage");
 }
 p_->repairs.set_memory_orbs(3);
 if (!p_->repairs.save()) return dungeonError("saving memory for the retreat and defeat checks");
 if (p_->enemiesRemaining()!=4 || !useStairs(mansionRoom,-1,440,312,"50-exit-from-depth","51-hall-from-depth") ||
     p_->dungeonDepth!=0 || p_->repairs.memory_orbs()!=3 || !visit(27,19,nullptr) ||
     !useStairs("mansion_basement_320",1,152,72,nullptr,nullptr) || p_->dungeonDepth!=1 || !waitForWindup())
   return dungeonError("returning and starting a new run");
 if (p_->dungeonHealth != dungeonMaxHealth) return dungeonError("starting a new run at full health");
 p_->dungeonHealth=1;
 for (int i = 0; i < 80 && !p_->stairTransition; ++i) idle(1);
 if (!p_->stairTransition || !p_->stairTransition->defeated || p_->repairs.memory_orbs() != 0 ||
     p_->repairs.memory_stars() != 1) return dungeonError("losing spheres and keeping stars on defeat");
 const float defeatOpacity = p_->vignetteOpacityAt(p_->idleTime);
 if (p_->vignetteDamageOpacity(defeatOpacity) != defeatOpacity)
   return dungeonError("applying the full second vignette pass at zero health");
 HoshiRepairs defeatedSave;
 defeatedSave.load(progress);
 if (defeatedSave.memory_orbs() != 0 || defeatedSave.memory_stars() != 1)
   return dungeonError("saving the loss of spheres before the return transition");
 idle(80);
 if (p_->dungeonDepth || p_->map.name!=mansionRoom || p_->x!=440.f || p_->y!=312.f ||
     p_->message != p_->localizedFormat("{0} All memory orbs were lost.", {p_->localized("Max woke up in the foyer.")}))
   return dungeonError("recovering after defeat");
 for (const auto depth : {19, 20, 21, 100}) {
   const auto roster = dungeon_roster(depth);
   if (legendary_floor(depth) != (depth % 10 == 0) ||
       (legendary_floor(depth) && roster != std::array{EnemyKind::HornedBeast, EnemyKind::Empty, EnemyKind::Empty, EnemyKind::Empty}))
    return dungeonError("scheduling the recurring legendary horned beast");
 }

 // Isolate each special attack on the same terrain used by the walkthrough.
 if (!p_->load(tiers[0], "from_hall")) return dungeonError("loading the combat test arena");
 p_->messageTime = 0.f;
 auto& actors = p_->layer("entities")->objects;
 const auto testActor = std::find_if(actors.begin(), actors.end(), [](const Object& o) { return o.combat.has_value(); });
 if (testActor == actors.end()) return dungeonError("finding a combat character");
 auto& testMonster = *testActor;
 for (auto& actor : actors) {
   if (actor.combat) actor.visible = &actor == &testMonster;
 }
 const auto setEncounter = [&](EnemyKind kind, SDL_FPoint feet) {
   const auto& enemy = enemy_profile(kind);
   testMonster.combat = MonsterCombat{enemy.health, enemy.health, kind};
   testMonster.x = feet.x - testMonster.w/2.f;
   testMonster.y = feet.y - testMonster.h - property(testMonster, "foot_offset", 0.f);
   testMonster.props["sprite"] = enemy.sprite;
   testMonster.art = p_->loadCharacterArt(enemy.sprite, {}, 64 * (8 + ReactionCount + enemy.extraFrames), 64);
   p_->dungeonHealth = dungeonMaxHealth;
   p_->dungeonGrace = 0.f;
   p_->enemyShots.clear();
 };

 setEncounter(EnemyKind::Bat, {128.f,158.f});
 p_->x = 155.f; p_->y = 158.f;
 auto& batWalls = p_->layer("collision")->objects;
 Object batWall;
 batWall.x = 133.f; batWall.y = 148.f; batWall.w = 12.f; batWall.h = 14.f;
 batWalls.push_back(batWall);
 p_->updateCombat(.15f);
 auto batFeet = p_->characterFeet(testMonster);
 const bool flewThrough = p_->blocked(batFeet.x,batFeet.y) && batFeet.x > 128.f;
 batWalls.pop_back();
 if (!flewThrough) return dungeonError("letting the bat chase through a collider");
 p_->updateCombat(.2f);
 const float contactX = p_->characterFeet(testMonster).x;
 if (p_->dungeonHealth != dungeonMaxHealth - 1 || testMonster.combat->phase != AttackPhase::Bounce)
  return dungeonError("damaging and bouncing the bat on contact");
 p_->updateCombat(batBounceTime);
 batFeet = p_->characterFeet(testMonster);
 p_->updateCombat(.1f);
 if (testMonster.combat->phase != AttackPhase::SlowFlight || std::abs(batFeet.x - contactX + batBounceDistance) > .01f ||
     std::abs(p_->characterFeet(testMonster).x-batFeet.x-batSlowSpeed*.1f) > .01f)
  return dungeonError("slowing the bat after it bounces");

 setEncounter(EnemyKind::Antler, {128.f,158.f});
 testMonster.combat->alerted = true;
 p_->x = 148.f; p_->y = 158.f; p_->dir = 2;
 p_->applyStrike();
 if (testMonster.combat->health != testMonster.combat->maxHealth) return dungeonError("blocking the antler's front");
 p_->x = 108.f; p_->dir = 3;
 p_->applyStrike();
 if (testMonster.combat->health != testMonster.combat->maxHealth - 1) return dungeonError("exposing the antler's back");

 setEncounter(EnemyKind::Spider, {170.f, 156.f});
 const auto& spider = enemy_profile(EnemyKind::Spider);
 p_->x = 140.f; p_->y = 156.f; p_->dir = 3;
 p_->updateCombat(frameTime);
 const auto spiderStep = p_->characterFeet(testMonster);
 if (testMonster.combat->phase != AttackPhase::Ready ||
     std::abs(std::hypot(spiderStep.x-170.f, spiderStep.y-156.f) - p_->playerSpeed()*spider.playerSpeedRatio*frameTime) > .02f)
  return dungeonError("making the spider move faster without attacking from the front");
 for (int i = 0; i < 160 && testMonster.combat->phase == AttackPhase::Ready; ++i) p_->updateCombat(frameTime);
 p_->resetCamera();
 if (testMonster.combat->phase != AttackPhase::Windup || p_->characterFeet(testMonster).x >= p_->x ||
     !capture("64-spider-flank")) return dungeonError("making the spider reach the player's rear");

 setEncounter(EnemyKind::Serpent, {96.f, 150.f});
 const auto& serpent = enemy_profile(EnemyKind::Serpent);
 p_->x = 182.f; p_->y = 150.f;
 p_->updateCombat(frameTime);
 if (std::abs(p_->characterFeet(testMonster).x - 96.f - p_->playerSpeed()*serpent.playerSpeedRatio*frameTime) > .02f)
  return dungeonError("making the serpent crawl faster than the player");
 for (int i = 0; i < 60 && testMonster.combat->serpentPose == SerpentPose::Crawl; ++i) p_->updateCombat(frameTime);
 const auto turretFeet = p_->characterFeet(testMonster);
 if (testMonster.combat->serpentPose != SerpentPose::Rise || std::abs(p_->x - turretFeet.x - 4.f*p_->map.tile) > .02f)
  return dungeonError("stopping and rising at four tiles");
 p_->updateCombat(serpent.windup / 2.f);
 if (testMonster.combat->serpentPose != SerpentPose::Rise || testMonster.combat->serpentRise < .45f || !p_->enemyShots.empty())
  return dungeonError("waiting for the serpent to finish rising");
 p_->updateCombat(serpent.windup);
 p_->updateCombat(serpentFirstShotDelay + frameTime);
 p_->resetCamera();
 if (testMonster.combat->serpentPose != SerpentPose::Shoot || p_->enemyShots.size() != 1 ||
     p_->dungeonHealth != dungeonMaxHealth || !capture("65-serpent-shot"))
  return dungeonError("firing a projectile from the upright serpent");
 p_->updateEnemyShots(.5f);
 if (p_->dungeonHealth != dungeonMaxHealth - 1 || !p_->enemyShots.empty())
  return dungeonError("dealing damage when the serpent projectile reaches the player");
 p_->x = turretFeet.x + 10.f*p_->map.tile;
 p_->updateCombat(frameTime);
 if (testMonster.combat->serpentPose != SerpentPose::Shoot) return dungeonError("holding stance at ten tiles");
 p_->x += 1.f;
 p_->updateCombat(serpent.windup / 2.f);
 if (testMonster.combat->serpentPose != SerpentPose::Lower || testMonster.combat->serpentRise >= 1.f)
  return dungeonError("lowering the serpent only beyond ten tiles");
 p_->updateCombat(serpent.windup);
 p_->x = 190.f;
 p_->updateCombat(frameTime);
 if (testMonster.combat->serpentPose != SerpentPose::Crawl || p_->characterFeet(testMonster).x <= turretFeet.x)
  return dungeonError("resuming the serpent's pursuit after lowering");

 setEncounter(EnemyKind::Crawler, {128.f, 158.f});
 p_->x = 158.f; p_->y = 190.f;
 p_->updateCombat(frameTime);
 p_->updateCombat(frameTime);
 const auto crawlerFeet = p_->characterFeet(testMonster);
 const auto crawlerStep = 2.f * frameTime * enemy_profile(EnemyKind::Crawler).pursuitSpeed;
 if (crawlerFeet.x != 128.f || std::abs(crawlerFeet.y - (158.f + crawlerStep)) > .01f)
  return dungeonError("keeping the crawler on one axis during diagonal pursuit");
 testMonster.combat->phase = AttackPhase::Flee;
 p_->updateCombat(frameTime);
 if (p_->characterFeet(testMonster).x != crawlerFeet.x || p_->characterFeet(testMonster).y >= crawlerFeet.y)
  return dungeonError("keeping the fleeing crawler on one axis");

 setEncounter(EnemyKind::Lurker, {128.f, 158.f});
 const auto& lurker = enemy_profile(EnemyKind::Lurker);
 p_->x = 170.f; p_->y = 158.f;
 p_->updateCombat(frameTime);
 p_->resetCamera();
 if (testMonster.combat->phase != AttackPhase::Ready || !capture("60-lurker-shadow"))
  return dungeonError("keeping a distant lurker hidden");
 p_->x = 146.f;
 p_->updateCombat(frameTime);
 p_->resetCamera();
 if (testMonster.combat->phase != AttackPhase::Windup || !capture("61-lurker-eyes"))
  return dungeonError("lighting the lurker's eyes before its leap");
 p_->updateCombat(lurker.windup * .78f);
 if (!capture("62-lurker-raised")) return dungeonError("rendering the raised lurker");
 p_->y = 185.f;
 p_->updateCombat(lurker.windup);
 p_->updateCombat(lurker.lunge.duration / 2.f);
 if (!capture("63-lurker-leap")) return dungeonError("rendering the lurker's leap");
 p_->updateCombat(lurker.lunge.duration);
 const auto landing = p_->characterFeet(testMonster);
 if (landing.y != 158.f || landing.x <= 146.f || p_->dungeonHealth != dungeonMaxHealth)
  return dungeonError("sidestepping the lurker's fixed leap");
 p_->updateCombat(lurker.recovery + frameTime);
 for (int i = 0; i < 60; ++i) p_->updateCombat(frameTime);
 if (testMonster.combat->phase != AttackPhase::Ready || std::abs(p_->characterFeet(testMonster).x - 128.f) > .01f)
  return dungeonError("returning the lurker to its hiding place");

 setEncounter(EnemyKind::TwoHeaded, {128.f, 158.f});
 p_->x = 148.f; p_->y = 158.f;
 p_->updateCombat(frameTime);
 p_->x = 155.f;
 p_->updateCombat(enemy_profile(EnemyKind::TwoHeaded).windup + frameTime);
 p_->resetCamera();
 if (testMonster.combat->phase != AttackPhase::FollowUp || p_->dungeonHealth != dungeonMaxHealth ||
     !capture("52-two-headed-follow-up")) return dungeonError("dodging the first sweep");
 p_->updateCombat(followUpWindup + frameTime);
 if (p_->dungeonHealth != dungeonMaxHealth - 1) return dungeonError("hitting with the wider follow-up");

 setEncounter(EnemyKind::Wisp, {128.f, 158.f});
 p_->x = 145.f;
 p_->updateCombat(frameTime);
 if (p_->characterFeet(testMonster).x >= 128.f) return dungeonError("making the wisp keep its distance");
 p_->x = 173.f;
 p_->updateCombat(frameTime);
 p_->resetCamera();
 if (testMonster.combat->phase != AttackPhase::Windup || testMonster.combat->attackTarget.x != 173.f ||
     !capture("53-wisp-target")) return dungeonError("marking the wisp's target");
 p_->x = 193.f;
 p_->updateCombat(enemy_profile(EnemyKind::Wisp).windup + frameTime);
 if (p_->dungeonHealth != dungeonMaxHealth) return dungeonError("escaping the marked ground");

 // Use the east wall of the arena so this check does not depend on movable props.
 constexpr SDL_FPoint chargeStart{220.f, 140.f};
 constexpr float chargePlayerX = 240.f;
 setEncounter(EnemyKind::HornedBeast, chargeStart);
 const auto& beastLunge = enemy_profile(EnemyKind::HornedBeast).lunge;
 p_->x = chargePlayerX;
 p_->y = chargeStart.y;
 p_->updateCombat(frameTime);
 const auto chargeEnd = testMonster.combat->attackTarget;
 p_->resetCamera();
 if (testMonster.combat->phase != AttackPhase::Windup || chargeEnd.x < chargePlayerX ||
     chargeEnd.x >= chargeStart.x+beastLunge.distance || !capture("54-horned-charge"))
   return dungeonError("limiting the charge at a wall");
 p_->dir = 2;
 p_->applyStrike();
 if (testMonster.combat->health != 3 || testMonster.combat->phase != AttackPhase::Windup)
   return dungeonError("keeping the charge after a nonlethal hit");
 p_->y = chargeStart.y + 22.f;
 p_->updateCombat(enemy_profile(EnemyKind::HornedBeast).windup + frameTime);
 p_->updateCombat(beastLunge.duration + frameTime);
 if (p_->dungeonHealth != dungeonMaxHealth || p_->characterFeet(testMonster).x != chargeEnd.x ||
     p_->characterFeet(testMonster).y != chargeEnd.y) return dungeonError("sidestepping the locked charge");
 setEncounter(EnemyKind::HornedBeast, chargeStart);
 p_->y = chargeStart.y;
 p_->updateCombat(frameTime);
 p_->updateCombat(enemy_profile(EnemyKind::HornedBeast).windup + frameTime);
 p_->updateCombat(beastLunge.duration + frameTime);
 if (p_->dungeonHealth != dungeonMaxHealth - 2) return dungeonError("taking damage along the charge");

 constexpr std::array dropRolls{28, 0, 14, 24};
 for (int value = 0; value < int(dropRolls.size()); ++value) {
   unsigned seed = 0;
   for (; seed < 4096; ++seed) {
     std::mt19937 sample(seed);
     if (std::uniform_int_distribution<int>{0, 99}(sample) == dropRolls[value]) break;
   }
   if (seed == 4096) return dungeonError("seeding a loot roll");
   p_->orbRandom.seed(seed);
   p_->repairs.set_memory_orbs(0);
   setEncounter(EnemyKind::HornedBeast, {166.f, 158.f});
   testMonster.combat->health = 1;
   p_->x = 145.f; p_->y = 158.f; p_->dir = 3;
   p_->applyStrike();
   p_->applyStrike();
   if (testMonster.combat->health != 0 || p_->repairs.memory_orbs() != 0 ||
       p_->memoryDrops.size() != std::size_t(value > 0) ||
       (value > 0 && static_cast<int>(p_->memoryDrops.front().kind) != value))
     return dungeonError("rolling loot once per defeated enemy");
   if (value == 0) continue;
   p_->x = 166.f;
   idle(1);
   p_->x = 145.f;
   idle(28);
   if (p_->repairs.memory_orbs() != 0 || p_->memoryDrops.size() != 1 || p_->memoryDrops.front().feet.x != 166.f)
     return dungeonError("keeping a fresh orb stationary inside the magnet radius");
   p_->x = 166.f - memoryMagnetRadius - 1.f;
   idle(2);
   if (p_->memoryDrops.size() != 1 || p_->memoryDrops.front().feet.x != 166.f)
     return dungeonError("keeping an orb stationary outside the magnet radius");
   p_->x = 145.f;
   auto& walls = p_->layer("collision")->objects;
   Object wall;
   wall.x = 153.f; wall.y = 148.f; wall.w = 4.f; wall.h = 16.f;
   walls.push_back(std::move(wall));
   p_->collectMemoryDrops(frameTime);
   walls.pop_back();
   if (p_->memoryDrops.size() != 1 || p_->memoryDrops.front().feet.x != 166.f)
     return dungeonError("stopping the magnet at walls");
   if (value == 3) {
     p_->resetCamera();
     p_->messageTime = 0.f;
     if (!capture("55-large-memory-orb")) return dungeonError("rendering a dropped orb");
   }
   p_->collectMemoryDrops(frameTime);
   if (p_->repairs.memory_orbs() != 0 || p_->memoryDrops.size() != 1 ||
       p_->memoryDrops.front().feet.x >= 166.f)
     return dungeonError("moving the orb toward the player within the magnet radius");
   for (int i = 0; i < 30 && !p_->memoryDrops.empty(); ++i) p_->collectMemoryDrops(frameTime);
   p_->repairs.load(progress);
   if (!p_->memoryDrops.empty() || p_->repairs.memory_orbs() != value || p_->repairs.memory_stars() != 1)
     return dungeonError("saving collected memory separately from stars");
 }
 p_->repairs.set_memory_orbs(998);
 const SDL_FPoint playerFeet{p_->x, p_->y};
 p_->memoryDrops.push_back({MemoryDropKind::Large, playerFeet, p_->idleTime});
 p_->memoryDrops.push_back({MemoryDropKind::Small, playerFeet, p_->idleTime});
 p_->collectMemoryDrops(frameTime);
 if (!p_->memoryDrops.empty() || p_->message != p_->localizedFormat("+{0} memory", {"1"}))
   return dungeonError("collecting orbs and counting only the memory that fits");
 p_->repairs.load(progress);
 if (p_->repairs.memory_orbs() != 999) return dungeonError("saving the capped memory balance");
 p_->memoryDrops.push_back({MemoryDropKind::Small, playerFeet, p_->idleTime});
 p_->collectMemoryDrops(frameTime);
 if (!p_->memoryDrops.empty() || p_->repairs.memory_orbs() != 999)
   return dungeonError("collecting an orb at the memory cap");
 std::cout << "Mansion walkthrough passed: eleven dungeon tiers, guardian and star, special attacks and orb magnet.\n";
 return true;
}
}  // namespace vz
