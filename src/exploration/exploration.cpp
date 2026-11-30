#include "exploration/exploration.h"
#include "exploration/camera.h"
#include "exploration/hoshi_repairs.h"
#include "exploration/mana_animation.h"
#include "exploration/pixel_ui.h"
#include "exploration/proximity_fade.h"
#include "json.hpp"
#include "vn/ui.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>
using json=nlohmann::json;
namespace fs=std::filesystem;
namespace vz {
namespace {
struct SpriteLayer { SDL_Texture* texture=nullptr; int crop=64; };
enum MonsterReaction { Contact, Recoil, Settle, Down, Rising, ReactionCount };
struct MonsterCombat {
 int health,maxHealth;
 float hitTime=-1.f,patrolDelay=0.f;
 SDL_FPoint knock{};
 float windup=-1.f,cooldown=0.f;
 bool alerted=false;

 float duration() const { return health==0?2.10f:0.29f; }
};
struct Object {
 std::string name,type;
 float x=0,y=0,w=0,h=0;
 unsigned gid=0;
 bool visible=true,patrolReverse=false;
 RepairProp repair=RepairProp::None;
 std::map<std::string,json> props;
 std::vector<SpriteLayer> manaLayers;
 std::optional<MonsterCombat> combat;
};
struct Layer { std::string name,type; bool visible=true; std::vector<unsigned> data; std::vector<Object> objects; };
struct Tileset { unsigned first=0,count=0,columns=0; int tw=0,th=0,margin=0,spacing=0; std::string image,palette; SDL_Texture* texture=nullptr; };
struct DialogueLine { std::string text,portrait; };
struct StairTransition {
 std::string room, spawn;
 float elapsed = 0.f;
 bool arriving = false;
 bool deeper = false, defeated = false;
};
struct CameraFocus { SDL_FRect area; float anchorY; };
struct Map { int w=0,h=0,tile=32,playerW=32,playerH=48,footW=14,footH=8,walkFrames=3,idleFrames=1,rows[4]={0,1,2,3}; float speed=0,walkFps=7,idleFps=2,manaWalkCycle=0; bool playerMana=false; std::string playerSprite,playerIdle,playerPalette,playerManaSpec; std::string name; std::vector<int> manaWalk[3]={{48,49,50,48,49,50},{52,53,54,52,53,54},{64,65,66,67,68,69}}; std::vector<SpriteLayer> playerManaLayers; std::vector<Layer> layers; std::vector<Tileset> tiles; std::optional<SDL_FRect> windowRepair; std::vector<CameraFocus> cameraFoci; };
constexpr float stairFadeOut = .16f, stairFadeIn = .24f;
constexpr int dungeonMaxHealth = 5;
constexpr float dungeonHitGrace = .75f;
constexpr float dungeonStrikeRange = 24.f;
constexpr int strikeCell = 64;
constexpr std::array strikeFrameEnds = {0.06f, 0.14f, 0.19f, 0.26f, 0.33f, 0.41f};
constexpr float strikeContactTime=strikeFrameEnds[1];
constexpr std::array<SDL_FPoint,4> strikeDirections={{{0,1},{0,-1},{-1,0},{1,0}}};
json read(const fs::path& p) { std::ifstream f(p); if(!f) throw std::runtime_error("cannot open "+p.string()); json j; f>>j; return j; }
template<class T> T property(const Object& o,const std::string& k,T fallback) { auto it=o.props.find(k); if(it==o.props.end()) return fallback; try { return it->second.get<T>(); } catch(...) { return fallback; } }
bool overlap(float x,float y,float w,float h,const Object& o) {return x<o.x+o.w&&x+w>o.x&&y<o.y+o.h&&y+h>o.y;}
constexpr const char* standardMansion = "mansion_props_320";
constexpr const char* mariWing = "mansion_mari_320";
constexpr const char* hoshiKitchenMansion = "mansion_hoshi_kitchen_320";
constexpr int originalSpriteWidth = 16, originalSpriteHeight = 24;

void useOriginalPlayerSprite(Map& map) {
 map.playerMana = false;
 map.playerSprite = "characters/max_v3_walk.png";
 map.playerPalette.clear();
 map.playerIdle.clear();
 map.playerW = originalSpriteWidth;
 map.playerH = originalSpriteHeight;
 map.walkFrames = 3;
 map.walkFps = 8.f;
 constexpr int rows[] = {0, 1, 2, 3};
 std::copy(std::begin(rows), std::end(rows), map.rows);
}

void useOriginalCharacterSprite(Object& actor) {
 const float feetY = actor.y + actor.h + property(actor, "foot_offset", 0.f);
 const float depthY = actor.y + actor.h + property(actor, "depth_offset", 0.f);
 actor.x += (actor.w - originalSpriteWidth) / 2;
 actor.y = feetY - originalSpriteHeight;
 actor.w = originalSpriteWidth;
 actor.h = originalSpriteHeight;
 actor.props["foot_offset"] = 0;
 actor.props["depth_offset"] = depthY - feetY;
 actor.props["mana"] = false;
 actor.props["sprite"] = "characters/redhead_v3_idle.png";
 actor.props["frame_width"] = originalSpriteWidth;
 actor.props["frame_height"] = originalSpriteHeight;
 actor.props["frames"] = 4;
 actor.props["fps"] = 2;
 actor.props.erase("palette_map");
 const auto name = property(actor, "display_name", std::string());
 if (name == "Мари") actor.props["palette_map"] = "palettes/mansion_mari_original.json";
 if (name == "Альпина") actor.props["palette_map"] = "palettes/mansion_alpina_original.json";
}

fs::path repairSavePath(bool alternateWing) {
 if (const char* path = std::getenv("VZ_HOSHI_REPAIR_SAVE"); path && *path) return path;
 char* directory = SDL_GetPrefPath("Locked", "Mansion");
 if (!directory) return {};
 const fs::path path = fs::path(directory) / (alternateWing ? "mari-wing-repairs.json" : "hoshi-repairs.json");
 SDL_free(directory);
 return path;
}
}
struct Exploration::Impl {
 App& app; Assets& assets; TextRenderer& text; Map map; ExplorationCamera camera; float x=0,y=0,anim=0,idleTime=0; int dir=0,scale=1,canvasW=480,canvasH=270,outputDivisor=1; SDL_Texture* canvas=nullptr; SDL_Texture* reducedCanvas=nullptr; bool snapOutputGrid=false,moving=false,done=false,grid=false,coll=false,debug=false,lighting=true,stats=false; bool keys[SDL_SCANCODE_COUNT]{}; std::string message; float messageTime=0; std::set<std::string> picked; std::map<std::string,bool> doors; float fps=0;
 SDL_Texture* strikeEffect=nullptr;
 SDL_Texture* strikePoses=nullptr;
 float strikeTime=-1.f;
 float baseVignette=0.f, vignetteOpacity=0.f;
 std::optional<StairTransition> stairTransition;
 std::string floorName;
 float floorNotice = 0.f;
 std::uint64_t dungeonDepth = 0;
 int dungeonHealth = dungeonMaxHealth;
 float dungeonGrace = 0.f;
 bool selfTestHallShadows();
 std::vector<DialogueLine> dialogue; size_t dialogueIndex=0; std::string dialogueSpeaker, dialogueActor;
 bool dialogueBottomPortrait=false;
 Audio& audio;
 HoshiRepairs repairs;
 bool repairsLoaded=false;
 bool pixelUi = false;
 std::string mansionRoom = standardMansion;
 std::string selectedFurniture;float furnitureStartX=0,furnitureStartY=0,furnitureGrabX=0,furnitureGrabY=0;bool furnitureValid=true;
 Impl(App& a,Assets& b,TextRenderer& c,Audio& sound,int w,int h,int divisor,bool snap,bool pixel):app(a),assets(b),text(c),canvasW(w),canvasH(h),outputDivisor(divisor),snapOutputGrid(snap),audio(sound),pixelUi(pixel){
  canvas=SDL_CreateTexture(app.renderer(),SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,canvasW,canvasH);
  if(canvas)SDL_SetTextureScaleMode(canvas,SDL_SCALEMODE_NEAREST);
  if(outputDivisor>1&&canvasW%outputDivisor==0&&canvasH%outputDivisor==0){reducedCanvas=SDL_CreateTexture(app.renderer(),SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,canvasW/outputDivisor,canvasH/outputDivisor);if(reducedCanvas)SDL_SetTextureScaleMode(reducedCanvas,SDL_SCALEMODE_NEAREST);}
 }
 ~Impl(){if(reducedCanvas)SDL_DestroyTexture(reducedCanvas);if(canvas)SDL_DestroyTexture(canvas);}
 bool edge(const bool* k, SDL_Scancode s){return k[s]&&!keys[s];}
 std::string key(const Object& o){return map.name+":"+o.name;}
 Object* furniture(const std::string& n){if(auto l=layer("props_depth"))for(auto& o:l->objects)if(o.name==n&&property(o,"movable",false))return &o;return nullptr;}
 fs::path furniturePath(){const char* overridePath=std::getenv("VZ_FURNITURE_LAYOUT");if(overridePath&&*overridePath)return fs::path(overridePath);char* pref=SDL_GetPrefPath("Locked", "Mansion");if(!pref)return {};fs::path result=fs::path(pref)/(map.name+"-furniture.json");SDL_free(pref);return result;}
 void shiftFurnitureLinks(const std::string& name,float dx,float dy){if(auto l=layer("collision"))for(auto& o:l->objects)if(o.name==name+" base"){o.x+=dx;o.y+=dy;}std::string linked=name+"_inspect";if(auto item=furniture(name))linked=property(*item,"linked_entity",linked);if(auto l=layer("entities"))for(auto& o:l->objects)if(o.name==linked){o.x+=dx;o.y+=dy;}}
 void loadFurniture(){if(map.name!="mansion_furniture_320")return;auto path=furniturePath();if(path.empty()||!fs::exists(path))return;try{auto j=read(path);if(j.value("map",std::string())!=map.name||!j.at("objects").is_object())throw std::runtime_error("invalid furniture layout");for(auto it=j["objects"].begin();it!=j["objects"].end();++it){auto o=furniture(it.key());if(!o)continue;float nx=it.value().at("x").get<float>(),ny=it.value().at("y").get<float>();if(!std::isfinite(nx)||!std::isfinite(ny)||nx<0||ny<0||nx+o->w>map.w*map.tile||ny+o->h>map.h*map.tile)throw std::runtime_error("invalid furniture position: "+o->name);shiftFurnitureLinks(o->name,nx-o->x,ny-o->y);o->x=nx;o->y=ny;}}catch(const std::exception& e){std::cerr<<"Furniture layout "<<path<<": "<<e.what()<<'\n';message="Furniture layout error";messageTime=5;}}
 bool saveFurniture(){auto path=furniturePath();if(path.empty())return false;try{json j;j["version"]=1;j["map"]=map.name;j["objects"]=json::object();if(auto l=layer("props_depth"))for(auto& o:l->objects)if(property(o,"movable",false))j["objects"][o.name]={{"x",o.x},{"y",o.y}};auto temp=path;temp+=".tmp";{std::ofstream f(temp,std::ios::trunc);if(!f)throw std::runtime_error("cannot create file");f<<j.dump(2)<<'\n';f.flush();if(!f)throw std::runtime_error("cannot write file");}if(!SDL_RenamePath(temp.string().c_str(),path.string().c_str()))throw std::runtime_error(SDL_GetError());std::cerr<<"Furniture layout saved: "<<path<<'\n';return true;}catch(const std::exception& e){std::cerr<<"Furniture save failed: "<<e.what()<<'\n';return false;}}
 bool validFurniture(const Object& item,float ox,float oy){if(item.x<0||item.y<0||item.x+item.w>map.w*map.tile||item.y+item.h>map.h*map.tile)return false;Object feet=item;bool found=false;if(auto l=layer("collision"))for(auto& o:l->objects)if(o.name==item.name+" base"){feet=o;feet.x+=item.x-ox;feet.y+=item.y-oy;found=true;break;}if(!found){feet.x=item.x+item.w*.2f;feet.y=item.y+item.h-4;feet.w=item.w*.6f;feet.h=4;}if(auto floor=layer("floor")){for(float fx:{feet.x,feet.x+feet.w-1})for(float fy:{feet.y,feet.y+feet.h-1}){int tx=int(std::floor(fx/map.tile)),ty=int(std::floor(fy/map.tile));if(tx<0||ty<0||tx>=map.w||ty>=map.h||floor->data[size_t(ty*map.w+tx)]==0)return false;}}if(overlap(x-map.footW/2.f,y-map.footH,float(map.footW),float(map.footH),feet))return false;if(auto l=layer("collision"))for(auto& o:l->objects)if(o.name!=item.name+" base"&&overlap(feet.x,feet.y,feet.w,feet.h,o))return false;if(auto l=layer("entities"))for(auto& o:l->objects)if(o.type=="character"&&o.visible&&property(o,"solid",true)){Object other=o;other.w=property(o,"foot_width",14.f);other.h=property(o,"foot_height",8.f);other.x=o.x+o.w/2-other.w/2;other.y=o.y+o.h-other.h+property(o,"foot_offset",0.f);if(overlap(feet.x,feet.y,feet.w,feet.h,other))return false;}return true;}
 void updateFurniture(const bool* k){if(map.name!="mansion_furniture_320")return;auto& frame=app.frame();float step=(snapOutputGrid||outputDivisor>1)?float(outputDivisor):1.f;float wx=std::round(camx()/step)*step+frame.mouseX*canvasW/1920.f/scale;float wy=std::round(camy()/step)*step+frame.mouseY*canvasH/1080.f/scale;if(!selectedFurniture.empty()){auto o=furniture(selectedFurniture);if(!o){selectedFurniture.clear();return;}if(frame.rightClick||edge(k,SDL_SCANCODE_ESCAPE)){o->x=furnitureStartX;o->y=furnitureStartY;selectedFurniture.clear();return;}if(frame.mouseX>=0&&frame.mouseX<1920&&frame.mouseY>=0&&frame.mouseY<1080){o->x=std::round(wx-furnitureGrabX);o->y=std::round(wy-furnitureGrabY);}furnitureValid=validFurniture(*o,furnitureStartX,furnitureStartY);if(frame.click&&furnitureValid){float dx=o->x-furnitureStartX,dy=o->y-furnitureStartY;shiftFurnitureLinks(o->name,dx,dy);if(!saveFurniture()){shiftFurnitureLinks(o->name,-dx,-dy);o->x=furnitureStartX;o->y=furnitureStartY;message="Save failed";messageTime=4;}else{message="Saved";messageTime=1.5f;}selectedFurniture.clear();}return;}if(frame.click&&frame.mouseX>=0&&frame.mouseX<1920&&frame.mouseY>=0&&frame.mouseY<1080){Object* best=nullptr;if(auto l=layer("props_depth"))for(auto& o:l->objects)if(o.visible&&property(o,"movable",false)&&wx>=o.x&&wx<o.x+o.w&&wy>=o.y&&wy<o.y+o.h&&(!best||o.y+o.h>=best->y+best->h))best=&o;if(best){selectedFurniture=best->name;furnitureStartX=best->x;furnitureStartY=best->y;furnitureGrabX=wx-best->x;furnitureGrabY=wy-best->y;furnitureValid=true;}}}
 std::vector<SpriteLayer> loadManaLayers(const std::string& spec) {
  auto j=json::parse(spec);if(!j.is_array()||j.empty()||j.size()>12)throw std::runtime_error("invalid Mana Seed layers");
  std::vector<SpriteLayer> result;
  for(auto& v:j){auto path=v.at("sprite").get<std::string>(),palette=v.at("palette").get<std::string>();int crop=v.value("crop",64);if(path.empty()||path.find("..")!=std::string::npos||fs::path(path).is_absolute()||palette.empty()||palette.find("..")!=std::string::npos||fs::path(palette).is_absolute()||crop<1||crop>64)throw std::runtime_error("invalid Mana Seed layer");auto tex=assets.texture_remapped("exploration/"+path,"exploration/"+palette);float w=0,h=0;if(!tex||!SDL_GetTextureSize(tex,&w,&h)||w<1024||h<320)throw std::runtime_error("missing or malformed Mana Seed layer: "+path);SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);result.push_back({tex,crop});}return result;
 }
 SDL_Texture* loadStrikeAtlas(const char* path) {
  auto texture=assets.texture(path);
  float w=0,h=0;
  if(!texture||!SDL_GetTextureSize(texture,&w,&h)||w!=strikeCell*strikeFrameEnds.size()||h!=strikeCell*4)
   throw std::runtime_error(std::string("invalid strike spritesheet: ")+path);
  SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
  return texture;
 }
 bool load(const std::string& requested,const std::string& spawn,bool preserve=false,bool deeper=false) {
  const std::string name = requested == standardMansion ? mansionRoom : requested;
  try {
   if(name.empty() || name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=std::string::npos) throw std::runtime_error("invalid room id");
   fs::path path=fs::path(assets.root())/"exploration/rooms"/(name+".tmj"); auto j=read(path); Map m; m.name=name;
   m.tile=j.value("tilewidth",0);
   if(j.value("orientation","")!="orthogonal"||j.value("infinite",false)||(m.tile!=16&&m.tile!=24&&m.tile!=32)||j.value("tileheight",0)!=m.tile) throw std::runtime_error("expected finite orthogonal 16x16, 24x24 or 32x32 map");
   m.w=j.at("width");m.h=j.at("height");if(m.w<=0||m.h<=0)throw std::runtime_error("invalid map dimensions");
   m.playerW=m.tile==16?24:32;m.playerH=m.tile==16?32:48;
   m.playerSprite=m.tile==16?"characters/max_480_v2_walk.png":"characters/max_composition_walk.png";
   if(j.contains("properties"))for(auto& v:j["properties"]) {auto key=v.value("name",std::string());if(key=="player_sprite")m.playerSprite=v.at("value").get<std::string>();else if(key=="player_idle_sprite")m.playerIdle=v.at("value").get<std::string>();else if(key=="player_palette")m.playerPalette=v.at("value").get<std::string>();else if(key=="player_frame_width")m.playerW=v.at("value").get<int>();else if(key=="player_frame_height")m.playerH=v.at("value").get<int>();else if(key=="player_foot_width")m.footW=v.at("value").get<int>();else if(key=="player_foot_height")m.footH=v.at("value").get<int>();else if(key=="player_walk_frames")m.walkFrames=v.at("value").get<int>();else if(key=="player_idle_frames")m.idleFrames=v.at("value").get<int>();else if(key=="player_speed")m.speed=v.at("value").get<float>();else if(key=="player_walk_fps")m.walkFps=v.at("value").get<float>();else if(key=="player_idle_fps")m.idleFps=v.at("value").get<float>();else if(key=="player_row_down")m.rows[0]=v.at("value").get<int>();else if(key=="player_row_up")m.rows[1]=v.at("value").get<int>();else if(key=="player_row_left")m.rows[2]=v.at("value").get<int>();else if(key=="player_row_right")m.rows[3]=v.at("value").get<int>();else if(key=="player_mana")m.playerMana=v.at("value").get<bool>();else if(key=="player_mana_layers")m.playerManaSpec=v.at("value").get<std::string>();}
   if(j.contains("properties"))for(auto& v:j["properties"]){auto key=v.value("name",std::string());if(key=="player_mana_walk_cycle")m.manaWalkCycle=v.at("value").get<float>();else for(int i=0;i<3;i++){static const char* names[]={"player_mana_walk_down","player_mana_walk_up","player_mana_walk_side"};if(key==names[i])m.manaWalk[i]=json::parse(v.at("value").get<std::string>()).get<std::vector<int>>();}}
   if(m.playerSprite.empty()||m.playerSprite.find("..")!=std::string::npos||fs::path(m.playerSprite).is_absolute()||m.playerW<=0||m.playerH<=0||m.footW<=0||m.footH<=0)throw std::runtime_error("invalid player sprite properties");
   if(m.walkFrames<=0||m.idleFrames<=0||m.walkFps<=0||m.idleFps<=0||m.playerPalette.find("..")!=std::string::npos||fs::path(m.playerPalette).is_absolute()||m.playerIdle.find("..")!=std::string::npos||fs::path(m.playerIdle).is_absolute())throw std::runtime_error("invalid player animation properties");
   const bool useOriginalSprites = m.tile == 16 && m.playerMana &&
       !assets.exists("exploration/" + m.playerSprite);
   if (useOriginalSprites) useOriginalPlayerSprite(m);
   if(m.playerMana){if(m.manaWalkCycle==0)m.manaWalkCycle=float(m.walkFrames)/m.walkFps;if(!std::isfinite(m.manaWalkCycle)||m.manaWalkCycle<=0)throw std::runtime_error("invalid Mana walk cycle");for(auto& seq:m.manaWalk){if(seq.empty()||seq.size()>64||std::any_of(seq.begin(),seq.end(),[](int cell){return cell<0||cell>=80;}))throw std::runtime_error("invalid Mana walk sequence");}}
   for(int row:m.rows)if(row<0||row>3)throw std::runtime_error("invalid player direction row");
   auto loadPlayer=[&](const std::string& path,int frames){auto tex=m.playerPalette.empty()?assets.texture("exploration/"+path):assets.texture_remapped("exploration/"+path,"exploration/"+m.playerPalette);float w=0,h=0;if(!tex||!SDL_GetTextureSize(tex,&w,&h)||w<m.playerW*frames||h<m.playerH*4)throw std::runtime_error("invalid player spritesheet: "+path);SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);};
   loadPlayer(m.playerSprite,m.walkFrames);if(!m.playerIdle.empty())loadPlayer(m.playerIdle,m.idleFrames);if(m.playerMana)m.playerManaLayers=loadManaLayers(m.playerManaSpec);

   for(auto& ts:j.at("tilesets")) { if(!ts.contains("source")) throw std::runtime_error("embedded tilesets unsupported"); fs::path tp=(path.parent_path()/ts.at("source").get<std::string>()).lexically_normal(); auto t=read(tp); Tileset s; s.first=ts.at("firstgid");s.count=t.at("tilecount");s.columns=t.at("columns");s.tw=t.at("tilewidth");s.th=t.at("tileheight");s.margin=t.value("margin",0);s.spacing=t.value("spacing",0); if(s.tw!=m.tile||s.th!=m.tile||!s.columns||!s.count)throw std::runtime_error("invalid tileset dimensions"); fs::path image=(tp.parent_path()/t.at("image").get<std::string>()).lexically_normal(); s.image=fs::relative(image,assets.root()).generic_string(); if(t.contains("properties"))for(auto& p:t["properties"])if(p.value("name",std::string())=="palette_map")s.palette=p.at("value").get<std::string>(); if(s.palette.find("..")!=std::string::npos||fs::path(s.palette).is_absolute())throw std::runtime_error("invalid tileset palette path"); s.texture=s.palette.empty()?assets.texture(s.image):assets.texture_remapped(s.image,"exploration/"+s.palette); if(!s.texture)throw std::runtime_error("missing texture "+image.string()); SDL_SetTextureScaleMode(s.texture,SDL_SCALEMODE_NEAREST);m.tiles.push_back(s); }
   std::sort(m.tiles.begin(),m.tiles.end(),[](auto&a,auto&b){return a.first<b.first;});
   auto checkgid=[&](unsigned g){ if(g&0xf0000000u)throw std::runtime_error("tile transform flags unsupported"); if(!g)return; auto it=std::upper_bound(m.tiles.begin(),m.tiles.end(),g,[](unsigned v,const Tileset&s){return v<s.first;}); if(it==m.tiles.begin() || g-(--it)->first>=it->count)throw std::runtime_error("invalid GID "+std::to_string(g)); };
   for(auto& l:j.at("layers")) { Layer a;a.name=l.value("name","");a.type=l.value("type","");a.visible=l.value("visible",true); if(a.type=="tilelayer") { if(!l.contains("data")||!l["data"].is_array()||l["data"].size()!=size_t(m.w*m.h))throw std::runtime_error("unsupported tile layer "+a.name); for(auto& v:l["data"]) {unsigned g=v.get<unsigned>();checkgid(g);a.data.push_back(g);} } else if(a.type=="objectgroup") { for(auto& v:l.at("objects")) { Object o;o.name=v.value("name","");o.type=v.value("type",v.value("class",""));o.x=v.value("x",0.f);o.y=v.value("y",0.f);o.w=v.value("width",0.f);o.h=v.value("height",0.f);o.gid=v.value("gid",0u);o.visible=v.value("visible",true);if(v.value("rotation",0.f)!=0)throw std::runtime_error("rotated object unsupported: "+o.name);checkgid(o.gid); if(v.contains("properties")) for(auto& p:v["properties"])o.props[p.at("name").get<std::string>()]=p.at("value");o.repair=repair_prop(property(o,"repair_prop",std::string()));if(o.type=="repair"&&o.repair==RepairProp::Window)m.windowRepair=SDL_FRect{o.x,o.y,o.w,o.h};if(o.type=="camera_focus")m.cameraFoci.push_back({{o.x,o.y,o.w,o.h},property(o,"anchor_y",o.y)});a.objects.push_back(o); } } else throw std::runtime_error("unsupported layer: "+a.name);m.layers.push_back(a); }
   for(const char* required : {"floor","walls","props_back","props_depth","props_front","overhead","collision","entities","triggers","spawns","lights"}) {
    if(std::none_of(m.layers.begin(),m.layers.end(),[&](const Layer& l){return l.name==required;})) throw std::runtime_error(std::string("missing layer ")+required);
   }
   for(auto& layer:m.layers) if(layer.name=="props_depth") for(auto& o:layer.objects) if(o.type=="sprite") {
    auto path=property(o,"sprite",std::string());
    if(path.empty()||path.find("..")!=std::string::npos||fs::path(path).is_absolute()||o.w<=0||o.h<=0)throw std::runtime_error("invalid sprite object: "+o.name);
    auto tex=assets.texture("exploration/"+path); if(!tex)throw std::runtime_error("missing sprite: "+o.name+" ("+path+")");
    if (o.repair != RepairProp::None) {
     float width = 0, height = 0;
     if (!SDL_GetTextureSize(tex, &width, &height) || width != o.w * HoshiRepairs::frame_count(o.repair) || height != o.h)
      throw std::runtime_error("invalid repair spritesheet: " + path);
    }
    SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);
   }
   for(auto& layer:m.layers) if(layer.name=="props_depth") for(auto& o:layer.objects) if(o.type=="atlas_sprite") {
    int first=property(o,"tileset_firstgid",0),sx=property(o,"source_x",-1),sy=property(o,"source_y",-1),sw=property(o,"source_width",0),sh=property(o,"source_height",0);
    auto ts=std::find_if(m.tiles.begin(),m.tiles.end(),[&](const Tileset& t){return t.first==unsigned(first);});float tw=0,th=0;
    if(ts==m.tiles.end()||!SDL_GetTextureSize(ts->texture,&tw,&th)||sx<0||sy<0||sw<=0||sh<=0||sx+sw>tw||sy+sh>th||o.w<=0||o.h<=0||sw/o.w!=sh/o.h||std::floor(sw/o.w)!=sw/o.w)throw std::runtime_error("invalid integer-scaled atlas rectangle: "+o.name);
   }
   for(auto& layer:m.layers) if(layer.name=="entities") for(auto& o:layer.objects) if(o.type=="character") {
    if ((useOriginalSprites && property(o, "mana", false)) ||
        (property(o, "sprite", std::string()) == "characters/mari_idle.png" &&
         !assets.exists("exploration/characters/mari_idle.png"))) useOriginalCharacterSprite(o);
    const auto sprite=property(o,"sprite",std::string());
    const int fw=property(o,"frame_width",32),fh=property(o,"frame_height",48),frames=property(o,"frames",1);
    if(sprite.empty() || sprite.find("..")!=std::string::npos || fs::path(sprite).is_absolute() || fw<=0 || fh<=0 || frames<=0 || property(o,"fps",1.f)<=0) throw std::runtime_error("invalid character properties: "+o.name);
    auto palette=property(o,"palette_map",std::string());if(palette.find("..")!=std::string::npos||fs::path(palette).is_absolute())throw std::runtime_error("invalid character palette: "+o.name);
    const bool fades=o.props.count("fade_near")||o.props.count("fade_far");
    if(o.props.count("combat_hp")) {
     const int health=property(o,"combat_hp",0);
     if(health<1||health>10||fades||property(o,"mana",false)||!o.props.count("patrol_min_x"))
      throw std::runtime_error("invalid combat character: "+o.name);
     o.combat=MonsterCombat{health,health};
    }
    const int spriteFrames=frames+(o.combat?ReactionCount:0);
    auto tex=palette.empty()?assets.texture("exploration/"+sprite):assets.texture_remapped("exploration/"+sprite,"exploration/"+palette); float tw=0,th=0;
    if(!tex || !SDL_GetTextureSize(tex,&tw,&th) || tw<fw*spriteFrames || th<fh) throw std::runtime_error("invalid character sprite: "+o.name+" ("+sprite+")");
    SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);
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
    for(auto key:{"sprite_closed","sprite_open"}) {auto path=property(o,key,std::string());if(path.empty())continue;
     if(path.find("..")!=std::string::npos||fs::path(path).is_absolute())throw std::runtime_error("invalid door sprite: "+o.name);
     auto tex=assets.texture("exploration/"+path);float w=0,h=0;
     if(!tex||!SDL_GetTextureSize(tex,&w,&h)||w!=o.w||h!=o.h)throw std::runtime_error("door sprite dimensions do not match: "+o.name);
     SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);
    }
   }
   for(auto& layer:m.layers) if(layer.name=="entities") for(auto& o:layer.objects) if(o.type=="pickup") {
    const auto path=property(o,"sprite",std::string());
    if(!path.empty()) {if(path.find("..")!=std::string::npos||fs::path(path).is_absolute())throw std::runtime_error("invalid pickup sprite: "+o.name);auto tex=assets.texture("exploration/"+path);if(!tex)throw std::runtime_error("missing pickup sprite: "+o.name);SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);}
   }
   float nx=x,ny=y; bool found=preserve;
   if(!preserve) for(auto& l:m.layers)if(l.name=="spawns")for(auto&o:l.objects)if(o.name==spawn){nx=o.x;ny=o.y;found=true;}
   if(!found)throw std::runtime_error("spawn not found: "+spawn);
   float nextVignette = 0.f;
   std::string nextFloor;
   bool dungeon = false;
   for (const auto& value : j.value("properties", json::array())) {
    const auto key = value.value("name", std::string());
    if (key == "vignette_opacity")
     nextVignette = std::clamp(value.at("value").get<float>(), 0.f, 1.f);
    else if (key == "floor_name") nextFloor = value.at("value").get<std::string>();
    else if (key == "dungeon") dungeon = value.at("value").get<bool>();
   }
   const std::uint64_t nextDepth = dungeon ? (preserve ? std::max<std::uint64_t>(1, dungeonDepth) :
                                                (deeper ? dungeonDepth + 1 : 1)) : 0;
   if (dungeon) {
    const auto* previous = preserve ? layer("entities") : nullptr;
    const int count = nextDepth == 1 ? 2 : nextDepth < 5 ? 3 : 4;
    const std::uint64_t variation = nextDepth * 0x9e3779b97f4a7c15ULL;
    for (auto& entities : m.layers) if (entities.name == "entities") for (auto& monster : entities.objects) {
     if (!monster.combat) continue;
     const int slot = property(monster, "dungeon_slot", 0);
     monster.visible = monster.visible && slot < count;
     monster.props["patrol_phase"] = property(monster,"patrol_phase",0.f) +
         .025f * float((variation >> (8 * std::clamp(slot, 0, 7))) & 255);
     if (nextDepth >= 7) monster.combat->health = ++monster.combat->maxHealth;
     if (!previous) continue;
     const auto old = std::find_if(previous->objects.begin(), previous->objects.end(),
                                  [&](const Object& o){return o.name==monster.name && o.combat;});
     if (old != previous->objects.end()) {
      monster.combat = old->combat;
      monster.x = old->x;
      monster.y = old->y;
      monster.patrolReverse = old->patrolReverse;
     }
    }
   }
   auto effect=loadStrikeAtlas("exploration/effects/max_strike.png");
   auto poses=m.playerMana?loadStrikeAtlas("exploration/characters/max_mana_strike.png"):nullptr;
   map=std::move(m);x=nx;y=ny;strikeEffect=effect;strikePoses=poses;strikeTime=-1.f;
   if (name == mariWing || name == hoshiKitchenMansion) mansionRoom = name;
   if (!repairsLoaded && map.name == mansionRoom) {
    repairs.load(repairSavePath(name == mariWing));
    repairsLoaded = true;
   }
   baseVignette = nextVignette;
   floorName = std::move(nextFloor);
   dungeonDepth = nextDepth;
   if (!preserve) {
    dungeonHealth = deeper ? std::min(dungeonHealth + 1, dungeonMaxHealth) : dungeonMaxHealth;
    dungeonGrace = dungeon ? .48f : 0.f;
   }
   if (!preserve) vignetteOpacity = baseVignette;
   selectedFurniture.clear();loadFurniture();updatePatrols();if(preserve)updateCamera(0);else resetCamera();return true;
  } catch(const std::exception& e) { message="Map error: "+std::string(e.what()); messageTime=8;std::cerr<<name<<": "<<e.what()<<'\n';return false; }
 }
 Layer* layer(const std::string& n){for(auto& l:map.layers)if(l.name==n)return &l;return nullptr;}
 bool collisionActive(const Object& obstacle) const {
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
  if(auto l=layer("collision")) for(auto& o:l->objects) if(collisionActive(o)&&hits(o))return true;
  if(auto l=layer("entities")) for(auto& o:l->objects) {
   if(o.type=="door"&&!doors[key(o)]&&hits(o))return true;
   if(o.type=="character"&&o.visible&&property(o,"solid",true)) {Object feet=o;feet.w=property(o,"foot_width",14.f);feet.h=property(o,"foot_height",8.f);feet.x=o.x+o.w/2-feet.w/2;feet.y=o.y+o.h-feet.h+property(o,"foot_offset",0.f);if(hits(feet))return true;}
  }
  return false;
 }
 void move(float dx,float dy){int steps=std::max(1,int(std::ceil(std::max(std::abs(dx),std::abs(dy))/3)));dx/=steps;dy/=steps;for(int i=0;i<steps;i++){if(!blocked(x+dx,y))x+=dx;if(!blocked(x,y+dy))y+=dy;}}
 Object* nearbyDialogue(){Object* best=nullptr;float closest=1e9f;if(auto l=layer("entities"))for(auto& o:l->objects){if(o.type!="character"||!o.visible||!o.props.count("dialogue")||o.props.count("patrol_min_x"))continue;float fx=o.x+o.w/2,fy=o.y+o.h+property(o,"foot_offset",0.f);float d=std::hypot(x-fx,y-fy);if(d<=property(o,"interaction_distance",28.f)&&d<closest){closest=d;best=&o;}}return best;}
 void beginDialogue(const Object& o) {
   try {
     const auto script = json::parse(property(o, "dialogue", std::string()));
     if (!script.is_array() || script.empty() || script.size() > 32)
       throw std::runtime_error("invalid dialogue lines");
     std::vector<DialogueLine> lines;
     for (const auto& entry : script) {
       DialogueLine line{entry.at("text").get<std::string>(), entry.at("portrait").get<std::string>()};
       if (line.text.empty() || line.portrait.empty() || line.portrait.find("..") != std::string::npos ||
           fs::path(line.portrait).is_absolute() || !assets.texture(line.portrait))
         throw std::runtime_error("invalid dialogue portrait or text");
       lines.push_back(std::move(line));
     }
     dialogue = std::move(lines);
     dialogueIndex = 0;
     dialogueSpeaker = property(o, "display_name", std::string("Хоши"));
     dialogueActor = o.name;
     dialogueBottomPortrait = property(o, "dialogue_bottom_portrait", false);
     if (mansionInspection()) messageTime = 0.f;
     moving = false;
   } catch (const std::exception& e) {
     message = "Dialogue error";
     messageTime = 3;
     std::cerr << map.name << " / " << o.name << ": " << e.what() << '\n';
   }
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
   auto* font = text.regular(11, true);
   auto* nameFont = text.black(10, true);
   constexpr float lineHeight = 13;
   const float width = dialogueBottomPortrait ? std::floor(canvasW * .463f) : float(canvasW - 16);
   const auto lines = text.layout(font, line.text, width - 18);
   const float height = 28 + lineHeight * lines.lines.size();
   const Rect box{8, canvasH - height - 8, width, height};
   const Rect tab{box.x + 7, box.y - 9, std::max(43.f, text.measure(nameFont, dialogueSpeaker) + 22), 16};
   pixel_ui::panel(renderer, box);
   pixel_ui::panel(renderer, tab, {49, 35, 29});
   ui::fill(renderer, {tab.x + 5, tab.y + 7, 2, 2}, pixel_ui::brass);
   text.draw_line(renderer, nameFont, dialogueSpeaker, tab.x + 11, tab.y + 1, pixel_ui::amber);
   text.draw(renderer, font, lines, box.x + 9, box.y + 10, lineHeight, pixel_ui::paper);

   const float right = box.x + box.w, bottom = box.y + box.h;
   pixel_ui::keycap(renderer, text, {right - 50, bottom - 16, 34, 12}, "ENTER");
   pixel_ui::chevron(renderer, right - 11, bottom - 11);
 }

 void drawDialogue(SDL_Renderer* renderer) {
   if (dialogue.empty()) return;

   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   SDL_SetRenderDrawColor(renderer, 5, 9, 20, 170);
   const SDL_FRect shade{0, 0, float(canvasW), float(canvasH)};
   SDL_RenderFillRect(renderer, &shade);
   const auto& line = dialogue[dialogueIndex];
   if (auto* portrait = assets.texture(line.portrait)) {
     SDL_SetTextureScaleMode(portrait, SDL_SCALEMODE_NEAREST);
     const SDL_FRect destination = dialoguePortraitRect(portrait);
     SDL_RenderTexture(renderer, portrait, nullptr, &destination);
   }
   if (pixelUi) {
     drawPixelDialogue(renderer, line);
     return;
   }

   auto* font = text.regular(10);
   constexpr float lineHeight = 12;
   SDL_FRect box{8, float(canvasH - 54), float(canvasW - 16), 46};
   if (dialogueBottomPortrait) box.w = std::floor(canvasW * .44f);
   const auto lines = text.layout(font, line.text, box.w - (dialogueBottomPortrait ? 18 : 29));
   if (dialogueBottomPortrait) {
     box.h = 34 + lineHeight * lines.lines.size();
     box.y = canvasH - box.h - 8;
   }
   SDL_SetRenderDrawColor(renderer, 12, 20, 35, 245);
   SDL_RenderFillRect(renderer, &box);
   SDL_SetRenderDrawColor(renderer, 111, 135, 161, 255);
   SDL_RenderRect(renderer, &box);
   text.draw_line(renderer, text.black(11), dialogueSpeaker, box.x + 9, box.y + 4, {228, 180, 128, 255});
   text.draw(renderer, font, lines, box.x + 9, box.y + 19, lineHeight, {232, 232, 224, 255});
   text.draw_line(renderer, text.regular(8), "ENTER  ›", box.x + box.w - 49, box.y + box.h - 11,
                  {159, 183, 201, 255});
 }
 bool mansionInspection() const { return !floorName.empty() || map.name == mansionRoom; }

 void saveProgress(std::string notice, float seconds) {
   if (!repairs.save()) {
     notice += " Прогресс остался в этой сессии.";
     std::cerr << "Could not save mansion progress\n";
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
       if (!object.visible || object.type == "stairs" || picked.count(key(object)) || object.props.count("patrol_min_x")) continue;
       if (object.type == "repair" && !repairs.next(object.repair)) continue;
       float targetX = std::clamp(x, object.x, object.x + object.w);
       float targetY = std::clamp(y, object.y, object.y + object.h);
       if (local && object.type == "character") {
         if (object.props.count("dialogue") || !object.props.count("message")) continue;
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

 void interact() {
   const auto* target = inspectionTarget();
   if (!target) return;
   const Object object = *target; // A transition may replace the map.
   const auto targetRoom = property(object, "target_room", std::string());
   const auto targetSpawn = property(object, "target_spawn", std::string("start"));
   if (object.type == "repair") {
     if (object.repair == RepairProp::KitchenFloor && repairs.next(RepairProp::KitchenLeak)) {
       message = "Сначала нужно остановить протечку под мойкой.";
       messageTime = 3.f;
       return;
     }
     const auto* repair = repairs.next(object.repair);
     if (repair && repairs.memory_orbs() < repair->orbCost) {
       message = repair->orbCost == 1 ? "Нужна сфера воспоминаний." : "Нужны 2 сферы воспоминаний.";
       message += " Сферы дают за победы над монстрами в подвале.";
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
     if (property(object, "locked", false)) {
       message = property(object, "message", std::string("Locked."));
     } else if (!doors[key(object)]) {
       doors[key(object)] = true;
       message = "Door opened. Press E again to enter.";
     } else if (!targetRoom.empty()) {
       load(targetRoom, targetSpawn);
       message.clear();
     } else {
       doors[key(object)] = false;
       message = "Door closed.";
     }
   } else if (object.type == "transition") {
     load(targetRoom, targetSpawn);
   } else if (object.type == "pickup") {
     picked.insert(key(object));
     message = property(object, "message", std::string("Picked up."));
   } else {
     message = property(object, "message", std::string("Nothing unusual."));
   }
   messageTime = 3;
 }

 void drawMansionInspection(SDL_Renderer* renderer, bool hasDialogueHint) {
   if (!dialogue.empty() || repairs.active()) return;
   constexpr float lineHeight = 13;
   auto* font = text.regular(11, pixelUi);
   if (messageTime > 0 && !message.empty()) {
     const auto lines = text.layout(font, message, float(canvasW - 32));
     const float height = 12 + lineHeight * lines.lines.size();
     const SDL_FRect box{8, canvasH - height - 8, float(canvasW - 16), height};
     if (pixelUi) {
       pixel_ui::panel(renderer, {box.x, box.y, box.w, box.h});
       text.draw(renderer, font, lines, box.x + 8, box.y + 5, lineHeight, pixel_ui::paper);
       return;
     }
     SDL_SetRenderDrawColor(renderer, 12, 20, 35, 245);
     SDL_RenderFillRect(renderer, &box);
     SDL_SetRenderDrawColor(renderer, 111, 135, 161, 255);
     SDL_RenderRect(renderer, &box);
     text.draw(renderer, font, lines, box.x + 8, box.y + 6, lineHeight, {232, 232, 224, 255});
   } else {
     const auto* target = inspectionTarget();
     const auto* repair = target && target->type == "repair" ? repairs.next(target->repair) : nullptr;
     if (!target || (hasDialogueHint && !repair)) return;
     const std::string action = repair ? repair->prompt :
         target->type == "character" ? "Поговорить" : "Осмотреть";
     if (pixelUi) {
       const int cost = repair ? repair->orbCost : 0;
       const float actionWidth = text.measure(font, action);
       const std::string amount = std::to_string(cost);
       const float suffixWidth = cost > 0 ? text.measure(font, amount) + 21 : 0;
       const Rect box{8, float(canvasH - 28), 29 + actionWidth + suffixWidth, 20};
       pixel_ui::panel(renderer, box);
       pixel_ui::keycap(renderer, text, {box.x + 4, box.y + 4, 13, 12}, "E");
       text.draw_line(renderer, font, action, box.x + 22, box.y + 3, pixel_ui::paper);
       if (cost > 0) {
         const float divider = box.x + 27 + actionWidth;
         ui::fill(renderer, {divider, box.y + 5, 1, 10}, pixel_ui::mutedBrass);
         pixel_ui::orb(renderer, divider + 5, box.y + 7, repairs.memory_orbs() >= cost);
         text.draw_line(renderer, font, amount, divider + 15, box.y + 3, pixel_ui::paper);
       }
       return;
     }
     std::string hint = "E  " + action;
     if (repair && repair->orbCost > 0) {
       hint += "  ·  " + std::to_string(repair->orbCost) + (repair->orbCost == 1 ? " сфера" : " сферы");
     }
     const SDL_FRect box{8, float(canvasH - 23), text.measure(font, hint) + 12, 16};
     SDL_SetRenderDrawColor(renderer, 12, 20, 35, 230);
     SDL_RenderFillRect(renderer, &box);
     text.draw_line(renderer, font, hint, box.x + 6, box.y + 1, {232, 232, 224, 255});
   }
 }
 void drawDialogueHint(SDL_Renderer* renderer, const Object& character) {
   if (pixelUi) {
     const float center = std::round(screen(character.x + character.w / 2, character.y, 0, 0).x);
     const float top = std::round(screen(character.x, character.y, 0, 0).y);
     const float left = std::clamp(center - 17, 3.f, float(canvasW - 37));
     pixel_ui::keycap(renderer, text, {left, std::max(3.f, top - 15), 34, 12}, "ENTER");
     return;
   }
   if (auto* icon = assets.texture("exploration/ui/enter_hint.png")) {
     SDL_SetTextureScaleMode(icon, SDL_SCALEMODE_NEAREST);
     const float unit = map.tile / 16.f;
     const auto box = screen(character.x + character.w / 2 - 16 * unit,
                             character.y - 3 * unit, 32 * unit, 13 * unit);
     SDL_RenderTexture(renderer, icon, nullptr, &box);
   }
 }
 void updatePatrols() {
  auto entities=layer("entities");
  if(!entities)return;
  for(auto& o:entities->objects) {
   if(o.type!="character"||!o.visible||!o.props.count("patrol_min_x"))continue;
   float patrolTime=idleTime;
   if(o.combat) {
    auto& combat=*o.combat;
    if(dungeonDepth && combat.health==0)continue;
    if(combat.hitTime>=0.f) {
     const float elapsed=idleTime-combat.hitTime;
     const float duration=combat.duration();
     if(elapsed<duration)continue;
     combat.patrolDelay+=duration;
     combat.hitTime=-1.f;
     if(combat.health==0)combat.health=combat.maxHealth;
    }
    if(dungeonDepth && combat.alerted)continue;
    patrolTime-=combat.patrolDelay;
   }
   const float lo=property(o,"patrol_min_x",o.x),hi=property(o,"patrol_max_x",o.x);
   const float speed=property(o,"patrol_speed",0.f),range=hi-lo;
   const float phase=std::fmod((patrolTime+property(o,"patrol_phase",0.f))*speed,2.f*range);
   o.patrolReverse=phase>range;
   o.x=lo+(o.patrolReverse?2.f*range-phase:phase);
  }
 }
 SDL_FPoint characterFeet(const Object& o) const {
  return {o.x+o.w/2,o.y+o.h+property(o,"foot_offset",0.f)};
 }
 float characterOpacity(const Object& o) const {
  if(dungeonDepth && o.combat && o.combat->health==0)
   return std::clamp((.9f - (idleTime - o.combat->hitTime)) / .55f, 0.f, 1.f);
  if(!o.props.count("fade_near"))return 1.f;
  const auto feet=characterFeet(o);
  return proximityOpacity(std::hypot(x-feet.x,y-feet.y),property(o,"fade_near",0.f),property(o,"fade_far",1.f));
 }
 bool clearCombatPath(SDL_FPoint feet) {
  const float offset = 3.f * map.tile / 16.f;
  if(auto walls=layer("collision"))for(const auto& wall:walls->objects) {
   if (!collisionActive(wall)) continue;
   const SDL_FRect bounds{wall.x,wall.y,wall.w,wall.h};
   float x1=x,y1=y-offset,x2=feet.x,y2=feet.y-offset;
   if(SDL_GetRectAndLineIntersectionFloat(&bounds,&x1,&y1,&x2,&y2))return false;
  }
  return true;
 }
 bool strikeReaches(const Object& o,SDL_FPoint facing) {
  const auto feet=characterFeet(o);
  const float dx=feet.x-x,dy=feet.y-y;
  const float forward=dx*facing.x+dy*facing.y;
  const float sideways=dx*facing.y-dy*facing.x;
  const float unit=map.tile/16.f, radius=property(o,"foot_width",12.f)/2;
  return forward>0.f && forward<=28*unit+radius && std::abs(sideways)<=12*unit+radius && clearCombatPath(feet);
 }
 void applyStrike() {
  auto entities=layer("entities");
  if(!entities)return;
  const auto direction=strikeDirections[dir];
  int defeated = 0;
  for(auto& o:entities->objects) {
   if(!o.visible||!o.combat||o.combat->health==0||o.combat->hitTime>=0.f||!strikeReaches(o,direction))continue;
   auto& combat=*o.combat;
   --combat.health;
   if (combat.health == 0) ++defeated;
   combat.hitTime=idleTime;
   combat.windup=-1.f;
   combat.cooldown=.25f;
   const float distance=map.tile/16.f*(6-combat.maxHealth);
   combat.knock={distance*direction.x,distance*direction.y};
  }
  if (dungeonDepth && defeated) {
   const int before = repairs.memory_orbs();
   repairs.set_memory_orbs(before + defeated);
   const int gained = repairs.memory_orbs() - before;
   if (gained) saveProgress("Сферы воспоминаний +" + std::to_string(gained), 1.8f);
  }
 }
 int dungeonEnemies() {
  const auto* entities = layer("entities");
  if (!entities) return 0;
  return int(std::count_if(entities->objects.begin(), entities->objects.end(), [](const Object& o) {
   return o.visible && o.combat && o.combat->health>0;
  }));
 }
 void pursueInDungeon(Object& monster, SDL_FPoint feet, float dx, float dy) {
  const auto* walls = layer("collision");
  const auto free = [&](float px, float py) {
   if (py < 91.f || py > 198.f) return false; // The stair landings remain clear.
   return !walls || std::none_of(walls->objects.begin(), walls->objects.end(), [&](const Object& obstacle) {
    return overlap(px-6.f, py-6.f, 12.f, 6.f, obstacle);
   });
  };
  if (free(feet.x+dx, feet.y)) {
   monster.x += dx;
   feet.x += dx;
   if (std::abs(dx)>.01f) monster.patrolReverse = dx<0.f;
  }
  if (free(feet.x, feet.y+dy)) monster.y += dy;
 }
 void updateDungeonCombat(float dt) {
  if (!dungeonDepth || stairTransition || dt<=0.f) return;
  dungeonGrace = std::max(0.f, dungeonGrace-dt);
  const float difficulty = float(std::min<std::uint64_t>(dungeonDepth-1, 10));
  auto* entities = layer("entities");
  if (!entities) return;
  for (auto& monster : entities->objects) {
   if (!monster.visible || !monster.combat) continue;
   auto& combat = *monster.combat;
   if (combat.health==0 || combat.hitTime>=0.f) continue;
   const auto feet = characterFeet(monster);
   const float dx = x-feet.x, dy = y-feet.y;
   const float distance = std::hypot(dx,dy);
   const bool inArena = y>=91.f && y<=198.f;
   if (combat.windup>=0.f) {
    combat.windup -= dt;
    if (combat.windup>0.f) continue;
    combat.windup = -1.f;
    combat.cooldown = .9f;
    if (inArena && distance<=dungeonStrikeRange && dungeonGrace<=0.f && clearCombatPath(feet)) {
     dungeonGrace = dungeonHitGrace;
     if (--dungeonHealth==0) {
      stairTransition = StairTransition{"mansion_props_320", "from_basement"};
      stairTransition->defeated = true;
      strikeTime = -1.f;
      dir = 1;
      return;
     }
    }
    continue;
   }
   combat.cooldown = std::max(0.f, combat.cooldown-dt);
   if (!inArena) continue;
   if (!combat.alerted && distance<68.f && clearCombatPath(feet)) combat.alerted = true;
   if (!combat.alerted) continue;
   if (distance<dungeonStrikeRange-5.f && clearCombatPath(feet)) {
    if (combat.cooldown<=0.f) combat.windup = .65f-.018f*difficulty;
   } else if (distance>.1f) {
    const float speed = (12.f + .62f*property(monster,"patrol_speed",0.f) + difficulty) * dt / distance;
    pursueInDungeon(monster, feet, dx*speed, dy*speed);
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
 float targetVignetteOpacity() {
  float target = baseVignette;
  const auto* atmosphere = layer("atmosphere");
  if (!atmosphere || !atmosphere->visible) return target;
  for (const auto& zone : atmosphere->objects) {
   if (zone.visible && zone.type == "vignette" &&
       x >= zone.x && x < zone.x + zone.w && y >= zone.y && y < zone.y + zone.h) {
    target = std::max(target, std::clamp(property(zone, "opacity", baseVignette), 0.f, 1.f));
   }
  }
  return target;
 }
 void updateVignette(float dt) {
  const float target = targetVignetteOpacity();
  const float rate = target > vignetteOpacity ? 8.f : 5.f;
  vignetteOpacity += (target - vignetteOpacity) * -std::expm1(-rate * std::max(dt, 0.f));
 }
 void drawVignette(SDL_Renderer* renderer) {
  if (!lighting || vignetteOpacity <= 0.f) return;
  auto* texture = assets.texture("exploration/effects/vignette.png");
  if (!texture) return;
  Uint8 previousAlpha = 255;
  SDL_GetTextureAlphaMod(texture, &previousAlpha);
  SDL_SetTextureAlphaMod(texture, Uint8(std::lround(vignetteOpacity * 255.f)));
  const SDL_FRect frame{0, 0, float(canvasW), float(canvasH)};
  SDL_RenderTexture(renderer, texture, nullptr, &frame);
  SDL_SetTextureAlphaMod(texture, previousAlpha);
 }
 const Object* stairAt(float margin) {
  const auto* stairs = layer("triggers");
  if (!stairs || !stairs->visible) return nullptr;
  for (const auto& stair : stairs->objects) {
   if (stair.visible && stair.type == "stairs" && x >= stair.x && x < stair.x + stair.w &&
       y >= stair.y - margin && y <= stair.y + stair.h + margin) return &stair;
  }
  return nullptr;
 }
 bool stairLocked(const Object& stair) {
  return dungeonDepth && property(stair,"dungeon_descent",false) && dungeonEnemies()>0;
 }
 void checkStairExit(float previousY) {
  const auto* stair = stairAt(0.f);
  if (!stair) return;
  const int direction = property(*stair, "direction", 0);
  // The footprint must cross the far threshold under the player's own movement.
  const float threshold = direction < 0 ? stair->y + 10.f : stair->y + stair->h - 10.f;
  if ((direction < 0 && previousY > threshold && y <= threshold) ||
      (direction > 0 && previousY < threshold && y >= threshold)) {
   if (stairLocked(*stair)) {
    y = threshold - direction*.1f;
    return;
   }
   const auto room = property(*stair, "target_room", std::string());
   if (!room.empty()) {
    stairTransition = StairTransition{room, property(*stair,"target_spawn",std::string("start"))};
    stairTransition->deeper = property(*stair,"dungeon_descent",false);
   }
  }
 }
 void updateStairTransition(float dt) {
  auto& transition = *stairTransition;
  transition.elapsed += dt;
  if (transition.arriving) {
   updateVignette(dt);
   if (transition.elapsed >= stairFadeIn) stairTransition.reset();
  } else if (transition.elapsed >= stairFadeOut) {
   if (load(transition.room, transition.spawn, false, transition.deeper)) {
    message = transition.defeated ? "Макс очнулся в холле." : "";
    messageTime = transition.defeated ? 3.5f : 0.f;
    floorNotice = 2.f;
    dir = dir == 1 ? 1 : 0;
   }
   moving = false;
   transition.arriving = true;
   transition.elapsed = 0.f;
  }
 }
 void drawDungeonScene(SDL_Renderer* renderer) {
  if (!dungeonDepth) return;
  if (const auto* triggers = layer("triggers")) for (const auto& stair : triggers->objects) {
   if (stair.type!="stairs" || !stair.visible || !stairLocked(stair)) continue;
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
   if (!monster.visible || !monster.combat || monster.combat->windup<0.f) continue;
   const auto feet = characterFeet(monster);
   const float radius = 15.f + 9.f*std::clamp(1.f-monster.combat->windup/.65f,0.f,1.f);
   const auto spot = screen(feet.x,feet.y,0.f,0.f);
   const float rx=radius*scale, ry=rx*.57f;
   const SDL_FPoint warning[] = {{spot.x-rx,spot.y},{spot.x-rx*.7f,spot.y-ry*.7f},
    {spot.x,spot.y-ry},{spot.x+rx*.7f,spot.y-ry*.7f},{spot.x+rx,spot.y},
    {spot.x+rx*.7f,spot.y+ry*.7f},{spot.x,spot.y+ry},{spot.x-rx*.7f,spot.y+ry*.7f},{spot.x-rx,spot.y}};
   SDL_SetRenderDrawColor(renderer, 247, 151, 100, 255);
   SDL_RenderLines(renderer,warning,9);
  }
 }
 void drawDungeonHud(SDL_Renderer* renderer) {
  if (!dungeonDepth) return;
  if (dungeonGrace>dungeonHitGrace-.18f) {
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   SDL_SetRenderDrawColor(renderer, 166, 35, 38, 68);
   const SDL_FRect frame{0.f,0.f,float(canvasW),float(canvasH)};
   SDL_RenderFillRect(renderer,&frame);
  }
  auto* font = text.regular(10, pixelUi);
  const std::string title = "Ярус " + std::to_string(dungeonDepth) + " · " + floorName;
  if (pixelUi) {
   const Rect box{8, 6, std::max(72.f, text.measure(font, title) + 18), 30};
   pixel_ui::panel(renderer, box);
   text.draw_line(renderer, font, title, box.x + 8, box.y + 3, pixel_ui::paper);
   for (int i = 0; i < dungeonMaxHealth; ++i) {
    const bool filled = i < dungeonHealth;
    const float left = box.x + 8 + 11 * i, top = box.y + 18;
    const Color edge = filled ? Color{242, 151, 129} : Color{99, 73, 78};
    const Color center = filled ? Color{169, 74, 73} : Color{43, 34, 43};
    ui::fill(renderer, {left + 1, top, 7, 7}, edge);
    ui::fill(renderer, {left, top + 1, 9, 5}, edge);
    ui::fill(renderer, {left + 1, top + 1, 7, 5}, center);
   }
   if (messageTime > 0 && !message.empty()) return;
   const int remaining = dungeonEnemies();
   const std::string status = remaining > 0 ? "Удар  ·  Осталось: " + std::to_string(remaining) :
                                              "Путь вниз открыт";
   const float labelOffset = remaining > 0 ? 53.f : 8.f;
   const float width = text.measure(font, status) + labelOffset + 8;
   const Rect prompt{canvasW - width - 8, float(canvasH - 28), width, 20};
   pixel_ui::panel(renderer, prompt);
   if (remaining > 0) {
    pixel_ui::keycap(renderer, text, {prompt.x + 4, prompt.y + 4, 43, 12}, "ПРОБЕЛ");
   }
   text.draw_line(renderer, font, status, prompt.x + labelOffset, prompt.y + 4, pixel_ui::paper);
   return;
  }
  const SDL_FRect titleBox{6.f,5.f,text.measure(font,title)+12.f,16.f};
  const SDL_FRect healthBox{6.f,24.f,67.f,16.f};
  SDL_SetRenderDrawColor(renderer, 12, 20, 35, 235);
  SDL_RenderFillRect(renderer,&titleBox);
  SDL_RenderFillRect(renderer,&healthBox);
  text.draw_line(renderer,font,title,12.f,7.f,{227,230,224,255});
  for (int i=0; i<dungeonMaxHealth; ++i) {
   const bool filled = i<dungeonHealth;
   SDL_SetRenderDrawColor(renderer, filled?208:65, filled?106:53, filled?102:62, 255);
   const SDL_FRect tick{healthBox.x+5.f+12.f*i,healthBox.y+5.f,9.f,6.f};
   SDL_RenderFillRect(renderer,&tick);
  }
  if (messageTime>0.f && !message.empty()) return;
  const int remaining = dungeonEnemies();
  const std::string status = remaining>0 ? "Пробел — удар  ·  Осталось: "+std::to_string(remaining) : "Путь вниз открыт";
  const float width = text.measure(font,status)+12.f;
  const SDL_FRect statusBox{float(canvasW)-width-6.f,float(canvasH)-22.f,width,16.f};
  SDL_SetRenderDrawColor(renderer, 12, 20, 35, 235);
  SDL_RenderFillRect(renderer,&statusBox);
  text.draw_line(renderer,font,status,statusBox.x+6.f,statusBox.y+2.f,{227,230,224,255});
 }
 void drawStairUi(SDL_Renderer* renderer) {
  if (dialogue.empty()) {
   std::string label;
   const bool showFloor = !dungeonDepth && floorNotice > 0.f;
   if (showFloor) label = floorName;
   else if (const auto* stair = stairAt(14.f)) {
    const char* controls = property(*stair, "direction", 0) < 0 ? "W / ↑   " : "S / ↓   ";
    label = stairLocked(*stair) ? "Решётка откроется после боя" : controls + stair->name;
   }
   if (!label.empty()) {
    auto* font = text.regular(11, pixelUi);
    const float width = text.measure(font, label) + 18.f;
    const float left = showFloor ? 8.f : std::floor((canvasW - width) / 2.f);
    if (pixelUi) {
     const Rect box{left, repairsLoaded && !showFloor ? 48.f : 6.f, width, 18.f};
     pixel_ui::panel(renderer, box);
     text.draw_line(renderer, font, label, box.x + 9, box.y + 2, pixel_ui::paper);
    } else {
     const SDL_FRect box{left, repairsLoaded && !showFloor ? 43.f : 6.f, width, 18.f};
     SDL_SetRenderDrawColor(renderer, 12, 20, 35, 235);
     SDL_RenderFillRect(renderer, &box);
     SDL_SetRenderDrawColor(renderer, 111, 135, 161, 255);
     SDL_RenderRect(renderer, &box);
     text.draw_line(renderer, font, label, box.x + 9.f, box.y + 2.f, {232, 232, 224, 255});
    }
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
  return repairsLoaded && dialogue.empty() && !stairTransition;
 }
 SDL_FRect resetButton() const {
  return pixelUi ? SDL_FRect{float(canvasW - 99), 24, 91, 13} :
                   SDL_FRect{float(canvasW - 109), 5, 103, 16};
 }
 SDL_FRect orbsButton() const {
  const auto reset = resetButton();
  const float width = pixelUi ? 56.f : 67.f;
  return {reset.x - width - 4, reset.y, width, reset.h};
 }
 SDL_FPoint hudPointer() {
  const auto& frame = app.frame();
  return {frame.mouseX * canvasW / 1920.f, frame.mouseY * canvasH / 1080.f};
 }
 int debugOrbCount() const {
  return repairs.memory_orbs() == HoshiRepairs::max_memory_orbs ? 0 : HoshiRepairs::max_memory_orbs;
 }
 bool clickProgressHud() {
  if (!progressHudVisible() || !app.frame().click) return false;
  const auto cursor = hudPointer();
  const auto reset = resetButton(), orbs = orbsButton();
  if (SDL_PointInRectFloat(&cursor, &reset)) {
   if (load(mansionRoom, "start")) {
    repairs.reset();
    picked.clear();
    doors.clear();
    moving = false;
    dir = 0;
    floorNotice = 0.f;
    saveProgress("Прогресс сброшен.", 2.2f);
   }
   return true;
  }
  if (!SDL_PointInRectFloat(&cursor, &orbs)) return false;
  if (!repairs.active()) {
   repairs.set_memory_orbs(debugOrbCount());
   saveProgress("Сферы воспоминаний: " + std::to_string(repairs.memory_orbs()), 1.8f);
  }
  return true;
 }
 void drawPixelProgressHud(SDL_Renderer* renderer, const std::string& orbAction) {
  const auto cursor = hudPointer();
  auto* font = text.regular(9, true);
  const auto button = [&](SDL_FRect hitbox, std::string_view label, bool enabled) {
   const bool active = enabled && SDL_PointInRectFloat(&cursor, &hitbox);
   const Rect box{hitbox.x, hitbox.y, hitbox.w, hitbox.h};
   pixel_ui::panel(renderer, box, active ? Color{51, 37, 31} : pixel_ui::ink,
                   active ? pixel_ui::brass : pixel_ui::mutedBrass);
   text.draw_line(renderer, font, label,
                  box.x + std::floor((box.w - text.measure(font, label)) / 2), box.y + 1,
                  pixel_ui::mutedPaper);
  };
  button(resetButton(), "Сброс прогресса", true);
  button(orbsButton(), orbAction, !repairs.active());

  const int count = repairs.memory_orbs();
  constexpr int total = HoshiRepairs::max_memory_orbs;
  const std::string balance = "Сферы  " + std::to_string(count) + " / " + std::to_string(total);
  auto* meterFont = text.black(10, true);
  const auto left = orbsButton().x;
  const Rect box{left, 5, canvasW - 8 - left, 17};
  pixel_ui::panel(renderer, box);
  text.draw_line(renderer, meterFont, balance, box.x + 8, box.y + 2, pixel_ui::paper);
  for (int i = 0; i < total; ++i) {
   pixel_ui::orb(renderer, box.x + box.w - 6 - 10 * (total - i), box.y + 5, i < count);
  }
 }
 void drawProgressHud(SDL_Renderer* renderer) {
  if (!progressHudVisible()) return;
  const int destination = debugOrbCount();
  const std::string orbAction = destination ? "До " + std::to_string(destination) + " сфер" : "Обнулить";
  if (pixelUi) {
   drawPixelProgressHud(renderer, orbAction);
   return;
  }
  const auto cursor = hudPointer();
  auto* font = text.regular(10);
  const auto button = [&](SDL_FRect box, const std::string& label, bool enabled) {
   const bool hovered = enabled && SDL_PointInRectFloat(&cursor, &box);
   SDL_SetRenderDrawColor(renderer, hovered ? 35 : 12, hovered ? 50 : 20, hovered ? 68 : 35, 245);
   SDL_RenderFillRect(renderer, &box);
   SDL_SetRenderDrawColor(renderer, 111, 135, 161, enabled ? 255 : 120);
   SDL_RenderRect(renderer, &box);
   text.draw_line(renderer, font, label, std::floor(box.x + (box.w - text.measure(font, label)) / 2),
                  box.y + 2, {232, 232, 224, 255});
  };
  button(resetButton(), "Сброс прогресса", true);
  button(orbsButton(), orbAction, !repairs.active());
  const std::string balance = "Сферы воспоминаний  " + std::to_string(repairs.memory_orbs()) +
      " / " + std::to_string(HoshiRepairs::max_memory_orbs);
  const float width = text.measure(font, balance) + 12.f;
  const SDL_FRect box{float(canvasW) - width - 6.f, 24.f, width, 16.f};
  SDL_SetRenderDrawColor(renderer, 12, 20, 35, 235);
  SDL_RenderFillRect(renderer, &box);
  text.draw_line(renderer, font, balance, box.x + 6.f, box.y + 2.f, {172, 210, 252, 255});
 }
 void update(float dt,const bool* k) {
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
   if (edge(k,SDL_SCANCODE_ESCAPE)) done = true;
   updateStairTransition(dt);
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  if(!dialogue.empty()) {
   if(edge(k,SDL_SCANCODE_ESCAPE))dialogue.clear();
   else if(edge(k,SDL_SCANCODE_RETURN)||edge(k,SDL_SCANCODE_KP_ENTER)) {
    if(++dialogueIndex>=dialogue.size())dialogue.clear();
   }
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  const bool placingFurniture=!selectedFurniture.empty();
  updateFurniture(k);
  if(placingFurniture||!selectedFurniture.empty()) {
   moving=false;
   strikeTime=-1.f;
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  idleTime+=std::max(0.f,dt);
  updatePatrols();
  if(edge(k,SDL_SCANCODE_ESCAPE))done=true;
  if(edge(k,SDL_SCANCODE_F1))grid=!grid;
  if(edge(k,SDL_SCANCODE_F2))coll=!coll;
  if(edge(k,SDL_SCANCODE_F3))debug=!debug;
  if(edge(k,SDL_SCANCODE_F4))lighting=!lighting;
  if(edge(k,SDL_SCANCODE_F5))load(map.name,"",true);
  if(edge(k,SDL_SCANCODE_F6))stats=!stats;
  if(edge(k,SDL_SCANCODE_1))scale=1;
  if(edge(k,SDL_SCANCODE_2))scale=2;
  if(edge(k,SDL_SCANCODE_3))scale=3;
  if(edge(k,SDL_SCANCODE_E))interact();
  if (repairs.active()) {
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  if(edge(k,SDL_SCANCODE_RETURN)||edge(k,SDL_SCANCODE_KP_ENTER)) {
   if(auto o=nearbyDialogue())beginDialogue(*o);
  }
  if(!dialogue.empty()) {
   strikeTime=-1.f;
   std::copy(k,k+SDL_SCANCODE_COUNT,keys);
   return;
  }
  if(edge(k,SDL_SCANCODE_Q))if(auto l=layer("entities"))for(auto& o:l->objects)if(o.type=="door"&&doors[key(o)]&&std::hypot(x-std::clamp(x,o.x,o.x+o.w),y-std::clamp(y,o.y,o.y+o.h))<=48&&!overlap(x-map.footW/2.f,y-map.footH,float(map.footW),float(map.footH),o)){doors[key(o)]=false;message="Door closed.";messageTime=3;break;}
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
  moving=false;
  if(strikeTime<0.f) {
   if(dx||dy)dir=std::abs(dx)>std::abs(dy)?(dx<0?2:3):(dy<0?1:0);
   if(strikePressed)strikeTime=0.f;
   else if(dx||dy) {
    moving=true;
    const float length=std::hypot(dx,dy);
    const float speed=map.speed>0?map.speed:(map.tile==16?70.f:110.f);
    const float previousY = y;
    move(dx/length*speed*dt,dy/length*speed*dt);
    anim+=dt;
    checkStairExit(previousY);
   }
  }
  updateDungeonCombat(dt);
  updateCamera(dt);
  updateVignette(dt);
  messageTime-=dt;
  floorNotice-=dt;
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
 SDL_FRect screen(float a,float b,float w,float h)const{float step=(snapOutputGrid||outputDivisor>1)?float(outputDivisor):1.f;float cx=std::round(camx()/step)*step,cy=std::round(camy()/step)*step;return {std::round((a-cx)/step)*step*scale,std::round((b-cy)/step)*step*scale,w*scale,h*scale};}
 void drawMana(const std::vector<SpriteLayer>& layers,int cell,float px,float py,bool flip,bool hoshi){
  auto r=app.renderer();float u=map.tile==16?1.f:2.f;
  if(hoshi){
   // Long hair behind the supplied bob layer; stable on Hoshi's standing pose.
   SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(r,73,41,34,255);
   for(float hx:{23.f,37.f}){auto d=screen(px+hx*u,py+20*u,3*u,17*u);SDL_RenderFillRect(r,&d);}
   SDL_SetRenderDrawColor(r,201,94,54,255);
   for(float hx:{24.f,38.f}){auto d=screen(px+hx*u,py+21*u,2*u,14*u);SDL_RenderFillRect(r,&d);}
  }
  for(size_t i=0;i<layers.size();++i){auto& l=layers[i];SDL_FRect src{float((cell%16)*64),float((cell/16)*64),64,float(l.crop)};auto dst=screen(px,py,64*u,l.crop*u);SDL_RenderTextureRotated(r,l.texture,&src,&dst,0,nullptr,flip?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
   if(hoshi&&i==3){SDL_SetRenderDrawColor(r,26,41,65,255);auto d=screen(px+30*u,py+27*u,4*u,6*u);SDL_RenderFillRect(r,&d);}
  }
 }
 void drawPlayer() {
  auto renderer=app.renderer();
  const int strike=strikeFrame();
  const float unit=map.tile==32?2.f:1.f;
  const float px=std::round(x),py=std::round(y);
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
   auto texture=map.playerPalette.empty()?assets.texture("exploration/"+path):assets.texture_remapped("exploration/"+path,"exploration/"+map.playerPalette);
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
  if(strike>=0&&dir!=1)SDL_RenderTexture(renderer,strikeEffect,&strikeSrc,&strikeDst);
 }
 void drawCharacter(const Object& character) {
  const float opacity=characterOpacity(character);
  if(opacity==0.f)return;
  if(!character.manaLayers.empty()) {
   const int cell=std::fmod(idleTime,3.5f)<0.35f?48:0;
   drawMana(character.manaLayers,cell,character.x,character.y,false,property(character,"mana_long_hair",false));
   return;
  }
  const auto sprite=property(character,"sprite",std::string());
  const auto palette=property(character,"palette_map",std::string());
  auto texture=palette.empty()?assets.texture("exploration/"+sprite)
                              :assets.texture_remapped("exploration/"+sprite,"exploration/"+palette);
  if(!texture)return;
  const int width=property(character,"frame_width",32),height=property(character,"frame_height",48);
  const int frames=property(character,"frames",1);
  const float rate=property(character,"fps",1.f);
  int frame=int(idleTime*rate)%frames;
  SDL_FPoint offset{};
  if(character.combat&&character.combat->hitTime>=0.f) {
   const auto& combat=*character.combat;
   const auto pose=monsterReaction(combat);
   frame=frames+pose;
   constexpr std::array<float,ReactionCount> displacement={.5f,1.f,.25f,0.f,0.f};
   offset={combat.knock.x*displacement[pose],combat.knock.y*displacement[pose]};
  }
  const SDL_FRect src{float(frame*width),0,float(width),float(height)};
  const auto dst=screen(character.x+offset.x,character.y+offset.y,character.w,character.h);
  Uint8 previousAlpha=255;
  SDL_GetTextureAlphaMod(texture,&previousAlpha);
  SDL_SetTextureAlphaMod(texture,Uint8(std::lround(float(previousAlpha)*opacity)));
  SDL_RenderTextureRotated(app.renderer(),texture,&src,&dst,0,nullptr,
                          character.patrolReverse?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
  SDL_SetTextureAlphaMod(texture,previousAlpha);
 }
 void tile(unsigned gid,float px,float py,float w=0,float h=0){if(!gid)return;if(w<=0)w=float(map.tile);if(h<=0)h=float(map.tile);auto it=std::upper_bound(map.tiles.begin(),map.tiles.end(),gid,[](unsigned v,const Tileset&s){return v<s.first;});if(it==map.tiles.begin())return;--it;unsigned n=gid-it->first;SDL_FRect src{float(it->margin+(n%it->columns)*(it->tw+it->spacing)),float(it->margin+(n/it->columns)*(it->th+it->spacing)),float(it->tw),float(it->th)};auto dst=screen(px,py,w,h);SDL_RenderTexture(app.renderer(),it->texture,&src,&dst);}
 void tiles(Layer& l){for(int i=0;i<int(l.data.size());i++)tile(l.data[i],float(i%map.w*map.tile),float(i/map.w*map.tile));}
 void drawProp(const Object& prop) {
  if (!lighting && property(prop, "light_overlay", false)) return;
  auto* texture = assets.texture("exploration/" + property(prop, "sprite", std::string()));
  if (!texture) return;
  const auto dst = screen(prop.x, prop.y, prop.w, prop.h);
  const SDL_FRect cell{prop.w * repairs.frame(prop.repair), 0, prop.w, prop.h};
  SDL_RenderTexture(app.renderer(), texture, prop.repair == RepairProp::None ? nullptr : &cell, &dst);
 }
 void outline(float a,float b,float w,float h,Uint8 r,Uint8 g,Uint8 bl){SDL_SetRenderDrawColor(app.renderer(),r,g,bl,255);auto d=screen(a,b,w,h);SDL_RenderRect(app.renderer(),&d);}
 void draw(){auto r=app.renderer();if(!canvas)return;SDL_Texture* previous=SDL_GetRenderTarget(r);SDL_SetRenderTarget(r,canvas);SDL_SetRenderDrawColor(r,0,0,0,255);SDL_RenderClear(r);for(auto& l:map.layers){if(!l.visible)continue;if(l.name=="props_depth"){struct Item{float y;const Object* o;};std::vector<Item> items{{y,nullptr}};for(auto&o:l.objects)if(o.visible&&(o.gid||o.type=="sprite"||o.type=="atlas_sprite"))items.push_back({((o.type=="sprite"||o.type=="atlas_sprite")?o.y+o.h:o.y)+property(o,"depth_offset",0.f),&o});if(auto e=layer("entities"))for(auto& o:e->objects)if(o.visible&&(o.type=="door"||o.type=="pickup"||o.type=="character")&&!picked.count(key(o))&&!(dialogueBottomPortrait&&!dialogue.empty()&&o.name==dialogueActor))items.push_back({o.y+o.h+property(o,"depth_offset",0.f),&o});std::stable_sort(items.begin(),items.end(),[](auto&a,auto&b){return a.y<b.y;});for(auto& i:items)if(i.o){if(i.o->type=="door") {bool opened=doors[key(*i.o)];auto path=property(*i.o,opened?"sprite_open":"sprite_closed",std::string());if(path.empty())tile(opened?11:12,i.o->x,i.o->y,i.o->w,i.o->h);else {auto tex=assets.texture("exploration/"+path);auto dst=screen(i.o->x,i.o->y,i.o->w,i.o->h);if(tex)SDL_RenderTexture(r,tex,nullptr,&dst);}}else if(i.o->type=="pickup") {auto path=property(*i.o,"sprite",std::string());if(path.empty())tile(26,i.o->x+(map.tile==16?4:8),i.o->y+4,float(map.tile/2),float(map.tile/2));else {auto tex=assets.texture("exploration/"+path);float w=0,h=0;if(tex&&SDL_GetTextureSize(tex,&w,&h)){auto dst=screen(i.o->x+(i.o->w-w)/2,i.o->y+(i.o->h-h)/2,w,h);SDL_RenderTexture(r,tex,nullptr,&dst);}}}else if(i.o->type=="atlas_sprite") {auto& o=*i.o;unsigned first=property(o,"tileset_firstgid",0u);auto ts=std::find_if(map.tiles.begin(),map.tiles.end(),[&](const Tileset& t){return t.first==first;});if(ts!=map.tiles.end()){SDL_FRect src{property(o,"source_x",0.f),property(o,"source_y",0.f),property(o,"source_width",0.f),property(o,"source_height",0.f)};auto dst=screen(o.x,o.y,o.w,o.h);SDL_RenderTexture(r,ts->texture,&src,&dst);}}else if(i.o->type=="sprite")drawProp(*i.o);else if(i.o->type=="character")drawCharacter(*i.o);else tile(i.o->gid,i.o->x,i.o->y-i.o->h,i.o->w,i.o->h);}else drawPlayer();} else if(l.type=="tilelayer"&&(l.name=="floor"||l.name=="carpets"||l.name=="walls"||l.name=="props_back"||l.name=="props_front"||l.name=="overhead"))tiles(l); }
  drawDungeonScene(r);
  if(lighting){SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(r,0,0,0,75);auto d=screen(0,0,map.w*map.tile,map.h*map.tile);SDL_RenderFillRect(r,&d);if(auto l=layer("lights")) { for(auto&o:l->objects) { if(property(o,"enabled",true)){
   if (o.repair == RepairProp::KitchenFloor && repairs.next(o.repair)) continue;
   if (o.repair == RepairProp::Window && repairs.frame(o.repair) < 33) continue;
   const float brightness = o.repair == RepairProp::Lantern ? repairs.lantern_light() : 1.f;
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
   std::string c=property(o,"color",std::string("#ffffff"));unsigned color=0xffffff;try{color=std::stoul(c.substr(1),nullptr,16);}catch(...){}float radius=property(o,"radius",100.f),intensity=property(o,"intensity",0.5f)*brightness;SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_ADD);for(int j=8;j>0;--j){float rad=radius*j/8;SDL_SetRenderDrawColor(r,(color>>16)&255,(color>>8)&255,color&255,Uint8(std::clamp(int(intensity*5),0,255)));for(int yy=-int(rad);yy<=int(rad);yy+=2){float half=std::sqrt(std::max(0.f,rad*rad-yy*yy));auto a=screen(o.x-half,o.y+yy,half*2,2);SDL_RenderFillRect(r,&a);}}} } } SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);}
  drawVignette(r);
  const auto* dialogueHint = dialogue.empty() && !repairs.active() ? nearbyDialogue() : nullptr;
  if (dialogueHint) drawDialogueHint(r, *dialogueHint);
  if(map.name=="mansion_furniture_320"&&dialogue.empty()){Object* hovered=nullptr;if(!selectedFurniture.empty())hovered=furniture(selectedFurniture);else{auto& f=app.frame();float wx=std::round(camx())+f.mouseX*canvasW/1920.f/scale,wy=std::round(camy())+f.mouseY*canvasH/1080.f/scale;if(f.mouseX>=0&&f.mouseX<1920&&f.mouseY>=0&&f.mouseY<1080)if(auto l=layer("props_depth"))for(auto& o:l->objects)if(o.visible&&property(o,"movable",false)&&wx>=o.x&&wx<o.x+o.w&&wy>=o.y&&wy<o.y+o.h&&(!hovered||o.y+o.h>=hovered->y+hovered->h))hovered=&o;}if(hovered){outline(hovered->x,hovered->y,hovered->w,hovered->h,(selectedFurniture.empty()||furnitureValid)?150:230,(selectedFurniture.empty()||furnitureValid)?210:80,(selectedFurniture.empty()||furnitureValid)?240:80);if(!selectedFurniture.empty())text.draw_line(r,text.regular(9),furnitureValid?"Click: place  |  Esc: cancel":"Cannot place here",6,6,{230,230,220,255});}}
  if(grid)for(int yy=0;yy<map.h;yy++)for(int xx=0;xx<map.w;xx++)outline(xx*map.tile,yy*map.tile,float(map.tile),float(map.tile),100,100,100);if(coll){if(auto l=layer("collision"))for(auto&o:l->objects)if(collisionActive(o))outline(o.x,o.y,o.w,o.h,255,50,50);outline(x-map.footW/2.f,y-map.footH,float(map.footW),float(map.footH),255,255,0);}if(debug)for(auto n:{"entities","triggers","spawns"})if(auto l=layer(n))for(auto&o:l->objects)outline(o.x-3,o.y-3,std::max(o.w,6.f),std::max(o.h,6.f),50,220,255);
  if(stats)text.draw_line(r,text.regular(10),map.name+"  x="+std::to_string(int(x))+" y="+std::to_string(int(y))+" FPS="+std::to_string(int(fps))+" mouse="+std::to_string(int(app.frame().mouseX))+","+std::to_string(int(app.frame().mouseY))+" cam="+std::to_string(int(camx()))+","+std::to_string(int(camy())),5,5,{255,255,255,255});
  if (mansionInspection()) drawMansionInspection(r, dialogueHint != nullptr);
  else if(messageTime>0)text.draw_line(r,text.regular(11),message,8,float(canvasH-25),{255,255,255,255});
  drawDialogue(r);
  drawDungeonHud(r);
  drawStairUi(r);
  drawProgressHud(r);
  SDL_Texture* result=canvas;
  if(outputDivisor>1&&reducedCanvas){SDL_SetRenderTarget(r,reducedCanvas);SDL_SetRenderDrawColor(r,0,0,0,255);SDL_RenderClear(r);SDL_RenderTexture(r,canvas,nullptr,nullptr);result=reducedCanvas;}
  SDL_SetRenderTarget(r,previous);SDL_FRect full{0,0,1920,1080};SDL_RenderTexture(r,result,nullptr,&full);
 }
};
Exploration::Exploration(App& app, Assets& assets, TextRenderer& text, Audio& audio,
                         int width, int height, int divisor, bool snap, bool pixelUi)
    : p_(std::make_unique<Impl>(app, assets, text, audio, width, height, divisor, snap, pixelUi)) {}
Exploration::~Exploration() = default;
bool Exploration::init(const std::string& room, const std::string& spawn) {
 return p_->canvas && (p_->outputDivisor == 1 || p_->reducedCanvas) && p_->load(room, spawn);
}
bool Exploration::self_test(){
 if(p_->map.tile!=16||p_->camx()!=-16.f||p_->camy()!=-15.f)return false;
 auto entities=p_->layer("entities");
 if(!entities)return false;
 auto npc=std::find_if(entities->objects.begin(),entities->objects.end(),[](const Object& o){return o.name=="redhead"&&o.type=="character";});
 if(npc==entities->objects.end()||!p_->blocked(npc->x+npc->w/2,npc->y+npc->h))return false;
 p_->idleTime=0;p_->app.begin_frame();p_->draw();SDL_Surface* before=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
 p_->idleTime=1;p_->app.begin_frame();p_->draw();SDL_Surface* after=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
 bool changed=before&&after&&before->pitch==after->pitch&&before->h==after->h&&std::memcmp(before->pixels,after->pixels,size_t(before->pitch)*before->h)!=0;
 // Render from the same scene state: each direction must have a distinct silhouette.
 p_->idleTime=0;p_->dir=2;p_->app.begin_frame();p_->draw();SDL_Surface* left=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
 p_->dir=3;p_->app.begin_frame();p_->draw();SDL_Surface* right=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
 bool profiles=before&&left&&right&&before->pitch==left->pitch&&left->pitch==right->pitch&&before->h==left->h&&left->h==right->h&&std::memcmp(before->pixels,left->pixels,size_t(before->pitch)*before->h)!=0&&std::memcmp(left->pixels,right->pixels,size_t(left->pitch)*left->h)!=0;
 // A nearest-neighbour 4x capture must preserve each native pixel as an exact block.
 SDL_Surface* rgba=before?SDL_ConvertSurface(before,SDL_PIXELFORMAT_RGBA32):nullptr;bool grid=rgba&&rgba->w==1920&&rgba->h==1080;
 if(grid){auto* bytes=static_cast<unsigned char*>(rgba->pixels);for(int yy=0;yy<rgba->h&&grid;yy+=4)for(int xx=0;xx<rgba->w&&grid;xx+=4){auto* first=bytes+yy*rgba->pitch+xx*4;for(int dy=0;dy<4&&grid;dy++)for(int dx=0;dx<4;dx++)if(std::memcmp(first,bytes+(yy+dy)*rgba->pitch+(xx+dx)*4,4)!=0){grid=false;break;}}}
 if(rgba)SDL_DestroySurface(rgba);if(before)SDL_DestroySurface(before);if(after)SDL_DestroySurface(after);if(left)SDL_DestroySurface(left);if(right)SDL_DestroySurface(right);p_->dir=0;
 if(!changed||!profiles||!grid)return false;
 p_->x=80;p_->y=60;p_->move(0,-200);if(p_->y<40) return false;
 p_->x=398;p_->y=90;p_->interact();if(!p_->doors["mansion_480_entry:corridor door"])return false;p_->interact();if(p_->map.name!="mansion_480_corridor")return false; if(p_->camx()!=0.f)return false; p_->x=750;p_->resetCamera(); if(p_->camx()!=288.f)return false;
 p_->x=48;p_->y=90;p_->interact();p_->interact();if(p_->map.name!="mansion_480_entry")return false;
 p_->x=250;p_->y=55;p_->interact();if(!p_->picked.count("mansion_480_entry:key"))return false;
 return p_->load("mansion_480_entry","",true);
}
bool Exploration::self_test_v2(){
 if(p_->map.name!="mansion_v2_pixel_lands"||p_->map.tile!=16||p_->map.w!=100||p_->map.h!=20)return false;
 // Verify a known source pixel is remapped and a translucent source shadow is removed.
 auto atlas=std::find_if(p_->map.tiles.begin(),p_->map.tiles.end(),[](const Tileset& t){return t.first==65&&!t.palette.empty();});
 if(atlas==p_->map.tiles.end())return false;
 auto r=p_->app.renderer();auto previous=SDL_GetRenderTarget(r);auto scratch=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,32,32);if(!scratch)return false;
 SDL_SetRenderTarget(r,scratch);SDL_SetRenderDrawColor(r,0,0,0,0);SDL_RenderClear(r);SDL_FRect src{128,0,32,32},dst{0,0,32,32};SDL_RenderTexture(r,atlas->texture,&src,&dst);
 SDL_Surface* sample=SDL_RenderReadPixels(r,nullptr);Uint8 red=0,green=0,blue=0,alpha=0,shadow=255;
 bool mapped=sample&&SDL_ReadSurfacePixel(sample,6,2,&red,&green,&blue,&alpha)&&red==11&&green==16&&blue==32&&alpha==255&&SDL_ReadSurfacePixel(sample,3,28,&red,&green,&blue,&shadow)&&shadow==0;
 if(sample)SDL_DestroySurface(sample);SDL_SetRenderTarget(r,previous);SDL_DestroyTexture(scratch);if(!mapped)return false;
 p_->x=440;p_->y=96;p_->move(40,0);if(p_->x>442)return false; // closed section of divider
 p_->x=100;p_->y=176;p_->resetCamera();float oldcam=p_->camx();
 for(int i=0;i<1430;i++){p_->move(1,0);p_->updateCamera(1.f/60);float cam=p_->camx();if(cam<oldcam||cam-oldcam>1.01f||p_->map.name!="mansion_v2_pixel_lands")return false;oldcam=cam;}
 for(int i=0;i<90;i++)p_->updateCamera(1.f/60);
 if(std::abs(p_->x-1530)>0.01f||std::abs(p_->camx()-1120)>0.01f)return false;
 for(int i=0;i<1430;i++){p_->move(-1,0);p_->updateCamera(1.f/60);}
 return std::abs(p_->x-100)<0.01f&&p_->map.name=="mansion_v2_pixel_lands";
}
bool Exploration::self_test_v3(){
 if(p_->map.name!="mansion_v3_world"||p_->map.playerW!=16||p_->map.playerH!=24||p_->canvasW!=320||p_->canvasH!=180)return false;
 // A solid part of the partition blocks movement, whereas both openings connect zones.
 p_->x=266;p_->y=112;p_->move(30,0);if(p_->x>267.01f)return false;
 p_->x=80;p_->y=170;p_->resetCamera();float camera=p_->camx();
 for(int i=0;i<720;i++){p_->move(1,0);p_->updateCamera(1.f/60);float next=p_->camx();if(next<camera||next-camera>1.01f||p_->map.name!="mansion_v3_world")return false;camera=next;}
 for(int i=0;i<90;i++)p_->updateCamera(1.f/60);
 if(std::abs(p_->x-800)>0.01f||std::abs(p_->camx()-576)>0.01f)return false;
 for(int i=0;i<720;i++){p_->move(-1,0);p_->updateCamera(1.f/60);}
 if(std::abs(p_->x-80)>0.01f)return false;
 // Assert that the native 320x180 canvas scales uniformly to 1920x1080.
 p_->app.begin_frame();p_->draw();SDL_Surface* frame=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
 SDL_Surface* rgba=frame?SDL_ConvertSurface(frame,SDL_PIXELFORMAT_RGBA32):nullptr;bool grid=rgba&&rgba->w==1920&&rgba->h==1080;
 if(grid){auto* bytes=static_cast<unsigned char*>(rgba->pixels);for(int yy=0;yy<rgba->h&&grid;yy+=6)for(int xx=0;xx<rgba->w&&grid;xx+=6){auto* first=bytes+yy*rgba->pitch+xx*4;for(int dy=0;dy<6&&grid;dy++)for(int dx=0;dx<6;dx++)if(std::memcmp(first,bytes+(yy+dy)*rgba->pitch+(xx+dx)*4,4)!=0){grid=false;break;}}}
 if(rgba)SDL_DestroySurface(rgba);if(frame)SDL_DestroySurface(frame);return grid;
}
bool Exploration::self_test_v4(){
 if(p_->map.name!="mansion_v2_pixel_lands"||p_->canvasW!=640||p_->canvasH!=360||p_->map.w!=100)return false;
 if(std::abs(p_->camy()+20)>0.01f)return false;
 auto atlas=std::find_if(p_->map.tiles.begin(),p_->map.tiles.end(),[](const Tileset& t){return t.first==65&&!t.palette.empty();});if(atlas==p_->map.tiles.end())return false;
 p_->x=100;p_->y=176;p_->resetCamera();float camera=p_->camx();
 for(int i=0;i<1430;i++){p_->move(1,0);p_->updateCamera(1.f/60);float next=p_->camx();if(next<camera||next-camera>1.01f||p_->map.name!="mansion_v2_pixel_lands")return false;camera=next;}
 for(int i=0;i<90;i++)p_->updateCamera(1.f/60);
 if(std::abs(p_->x-1530)>0.01f||std::abs(p_->camx()-960)>0.01f)return false;
 p_->app.begin_frame();p_->draw();SDL_Surface* frame=SDL_RenderReadPixels(p_->app.renderer(),nullptr);SDL_Surface* rgba=frame?SDL_ConvertSurface(frame,SDL_PIXELFORMAT_RGBA32):nullptr;bool grid=rgba&&rgba->w==1920&&rgba->h==1080;
 if(grid){auto* bytes=static_cast<unsigned char*>(rgba->pixels);for(int yy=0;yy<rgba->h&&grid;yy+=3)for(int xx=0;xx<rgba->w&&grid;xx+=3){auto* first=bytes+yy*rgba->pitch+xx*4;for(int dy=0;dy<3&&grid;dy++)for(int dx=0;dx<3;dx++)if(std::memcmp(first,bytes+(yy+dy)*rgba->pitch+(xx+dx)*4,4)!=0){grid=false;break;}}}
 if(rgba)SDL_DestroySurface(rgba);if(frame)SDL_DestroySurface(frame);return grid;
}
bool Exploration::self_test_comparison(){
 int tier=p_->canvasW, tile=p_->map.tile;
 if((tier!=320&&tier!=480&&tier!=640)||p_->canvasH!=tier*9/16||tile!=tier/20||p_->map.w!=96||p_->map.h!=20)return false;
 auto visuals=p_->layer("props_depth"),entities=p_->layer("entities");
 const size_t expectedVisuals=p_->map.name=="mansion_compare_640_pixel320_mana"?32:31;
 if(!visuals||visuals->objects.size()!=expectedVisuals||!entities||std::count_if(entities->objects.begin(),entities->objects.end(),[](const Object& o){return !o.props.count("patrol_min_x");})!=3)return false;
 float unit=tile/16.f;p_->x=378*unit;p_->y=96*unit;p_->move(30*unit,0);if(p_->x>378.01f*unit)return false;
 p_->x=40*unit;p_->y=176*unit;p_->resetCamera();float camera=p_->camx();
 for(int i=0;i<1400;i++){p_->move(unit,0);p_->updateCamera(1.f/60);float next=p_->camx();if(next+0.01f<camera||next-camera>unit+0.01f)return false;camera=next;}
 for(int i=0;i<90;i++)p_->updateCamera(1.f/60);
 if(std::abs(p_->x-1440*unit)>0.01f||std::abs(p_->camx()-1216*unit)>0.01f)return false;
 for(int i=0;i<1400;i++){p_->move(-unit,0);p_->updateCamera(1.f/60);}
 if(std::abs(p_->x-40*unit)>0.01f)return false;
 if(p_->map.name=="mansion_compare_640_refined"||p_->map.name=="mansion_compare_640_art"||p_->map.name=="mansion_compare_640_pixel320"||p_->map.name=="mansion_compare_640_pixel320_v2"||p_->map.name=="mansion_compare_640_pixel320_mana") {
  auto patrol=std::find_if(entities->objects.begin(),entities->objects.end(),[](const Object& o){return o.props.count("patrol_min_x");});
  if(patrol==entities->objects.end()||std::count_if(entities->objects.begin(),entities->objects.end(),[](const Object& o){return o.props.count("patrol_min_x");})!=10)return false;
  p_->idleTime=0;p_->updatePatrols();float before=patrol->x;p_->idleTime=0.25f;p_->updatePatrols();if(std::abs(patrol->x-before)<0.01f)return false;
 }
 if(p_->map.playerMana){
  if(p_->map.playerManaLayers.size()!=5)return false;
  auto girl=std::find_if(entities->objects.begin(),entities->objects.end(),[](const Object& o){return o.name=="redhead";});if(girl==entities->objects.end()||girl->manaLayers.size()!=5)return false;
  p_->x=1152;p_->y=240;p_->resetCamera();p_->moving=true;
  for(int d=0;d<4;d++){
   p_->dir=d;p_->anim=0;p_->app.begin_frame();p_->draw();SDL_Surface* first=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
   int row=d==0?0:d==1?1:2;p_->anim=1.1f*p_->map.manaWalkCycle/p_->map.manaWalk[row].size();p_->app.begin_frame();p_->draw();SDL_Surface* second=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
   bool different=false;if(first&&second&&first->w==second->w&&first->h==second->h&&first->pitch==second->pitch)different=std::memcmp(first->pixels,second->pixels,size_t(first->pitch)*first->h)!=0;
   if(first)SDL_DestroySurface(first);if(second)SDL_DestroySurface(second);if(!different)return false;
  }
  p_->moving=false;p_->dir=0;
 }
 // Validate exact pixel scaling for the selected canvas into 1920x1080.
 p_->app.begin_frame();p_->draw();SDL_Surface* frame=SDL_RenderReadPixels(p_->app.renderer(),nullptr);SDL_Surface* rgba=frame?SDL_ConvertSurface(frame,SDL_PIXELFORMAT_RGBA32):nullptr;bool grid=rgba&&rgba->w==1920&&rgba->h==1080;int factor=1920/(tier/p_->outputDivisor);
 if(grid){auto* bytes=static_cast<unsigned char*>(rgba->pixels);for(int yy=0;yy<rgba->h&&grid;yy+=factor)for(int xx=0;xx<rgba->w&&grid;xx+=factor){auto* first=bytes+yy*rgba->pitch+xx*4;for(int dy=0;dy<factor&&grid;dy++)for(int dx=0;dx<factor;dx++)if(std::memcmp(first,bytes+(yy+dy)*rgba->pitch+(xx+dx)*4,4)!=0){grid=false;break;}}}
 if(grid&&p_->outputDivisor==2){
  auto r=p_->app.renderer();auto previous=SDL_GetRenderTarget(r);SDL_SetRenderTarget(r,p_->canvas);
  SDL_Surface* original=SDL_RenderReadPixels(r,nullptr);SDL_Surface* source=original?SDL_ConvertSurface(original,SDL_PIXELFORMAT_RGBA32):nullptr;SDL_SetRenderTarget(r,previous);
  grid=source&&source->w==640&&source->h==360;
  if(grid){auto* src=static_cast<unsigned char*>(source->pixels);auto* dst=static_cast<unsigned char*>(rgba->pixels);for(int yy=0;yy<180&&grid;yy++)for(int xx=0;xx<320;xx++)if(std::memcmp(src+(yy*2+1)*source->pitch+(xx*2+1)*4,dst+(yy*6)*rgba->pitch+(xx*6)*4,4)!=0){grid=false;break;}}
  if(source)SDL_DestroySurface(source);if(original)SDL_DestroySurface(original);
 }
 if(rgba)SDL_DestroySurface(rgba);if(frame)SDL_DestroySurface(frame);return grid;
}
void Exploration::update(float dt){p_->update(dt,SDL_GetKeyboardState(nullptr));}void Exploration::draw(){p_->draw();}bool Exploration::quit()const{return p_->done;}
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
  if(maxAlpha(renderActor(actor))!=255)return false;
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
 if(p_->map.name=="mansion_props_320") {
  // Keep the player sprite pixel probes clear of actors drawn in front of Max.
  for(auto& actor:p_->layer("entities")->objects)
   if(property(actor,"mansion_patrol",false))actor.visible=false;
 }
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
 if(p_->map.name==standardMansion&&!p_->selfTestHallShadows()) {
  std::cerr<<"Hall shadows self-test failed\n";
  return false;
 }
 return true;
}
bool Exploration::self_test_furniture(){
 const char* file=std::getenv("VZ_FURNITURE_LAYOUT");if(!file||!*file||p_->map.name!="mansion_furniture_320")return false;
 auto obj=p_->furniture("kitchen_table");auto collisions=p_->layer("collision");if(!obj||!collisions)return false;
 auto base=std::find_if(collisions->objects.begin(),collisions->objects.end(),[](const Object& o){return o.name=="kitchen_table base";});if(base==collisions->objects.end())return false;
 float oldX=obj->x,oldY=obj->y,baseY=base->y;p_->x=220;p_->y=130;p_->resetCamera();
 auto& f=p_->app.frame();bool keys[SDL_SCANCODE_COUNT]{};
 auto cursor=[&](float x,float y){f.mouseX=(x-p_->camx())*1920/p_->canvasW;f.mouseY=(y-p_->camy())*1080/p_->canvasH;};
 f.click=true;cursor(oldX+5,oldY+5);p_->updateFurniture(keys);if(p_->selectedFurniture!="kitchen_table")return false;
 f.click=false;cursor(oldX+5,oldY-5);p_->updateFurniture(keys);if(!p_->furnitureValid)return false;
 f.click=true;p_->updateFurniture(keys);f.click=false;if(!p_->selectedFurniture.empty()||!fs::exists(file)||obj->y!=oldY-10||base->y!=baseY-10)return false;
 if(!p_->load("mansion_furniture_320","start"))return false;obj=p_->furniture("kitchen_table");collisions=p_->layer("collision");if(!obj||!collisions||obj->y!=oldY-10)return false;
 base=std::find_if(collisions->objects.begin(),collisions->objects.end(),[](const Object& o){return o.name=="kitchen_table base";});return base!=collisions->objects.end()&&base->y==baseY-10;
}
bool Exploration::self_test_dialogue(const std::string& shot){
 auto entities=p_->layer("entities");if(!entities)return false;
 auto npc=std::find_if(entities->objects.begin(),entities->objects.end(),[](const Object& o){
   return o.name=="redhead" || o.name=="npc_redhead";
 });
 if(npc==entities->objects.end())return false;
 p_->x=480;p_->y=118;if(p_->nearbyDialogue())return false;
 p_->x=npc->x+npc->w/2;p_->y=npc->y+npc->h+property(*npc,"foot_offset",0.f)+20;
 if(p_->nearbyDialogue()!=&*npc)return false;
 p_->beginDialogue(*npc);if(p_->dialogue.size()<3||!p_->assets.texture("exploration/ui/enter_hint.png"))return false;
 if (p_->map.name == "mansion_props_320") {
   if (!p_->dialogueBottomPortrait || p_->dialogueSpeaker != "Хоши") return false;
   std::set<std::string> portraits;
   for (const auto& line : p_->dialogue) {
     const auto destination = p_->dialoguePortraitRect(p_->assets.texture(line.portrait));
     if (destination.x != 158 || destination.w != 100 || destination.h != 176 ||
         destination.y + destination.h != p_->canvasH ||
         !portraits.insert(line.portrait).second) return false;
   }
 }
 p_->resetCamera();p_->dialogueIndex=0;p_->app.begin_frame();p_->draw();SDL_Surface* first=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
 const bool saved = shot.empty() || p_->app.screenshot(shot);
 p_->dialogueIndex=1;p_->app.begin_frame();p_->draw();SDL_Surface* second=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
 bool different=first&&second&&first->w==second->w&&first->h==second->h&&first->pitch==second->pitch&&std::memcmp(first->pixels,second->pixels,size_t(first->pitch)*first->h)!=0;
 if(first)SDL_DestroySurface(first);if(second)SDL_DestroySurface(second);p_->dialogue.clear();return different && saved;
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

bool Exploration::self_test_mari_wing(const std::string& screenshots) {
 const TestRepairSave save;
 if (p_->map.name != mariWing || save.directory.empty()) return false;
 const auto progress = save.directory / "repairs.json";
 p_->repairs.load(progress);
 p_->repairs.set_memory_orbs(HoshiRepairs::max_memory_orbs);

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
 if (!p_->blocked(697, 320) || !p_->blocked(568, 220) || !p_->blocked(712, 250) ||
     !p_->blocked(24, 154) || p_->blocked(56, 155) ||
     !walk({578, 296}) || !capture("01-kitchen-before")) {
  std::cerr << "Mari wing: the original kitchen collision is invalid\n";
  return false;
 }
 for (const auto prop : {RepairProp::KitchenPile, RepairProp::KitchenLeak, RepairProp::KitchenFloor}) {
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
 if (p_->repairs.memory_orbs() != 0 || p_->repairs.next(RepairProp::KitchenFloor) ||
     p_->repairs.next(RepairProp::KitchenPile) || p_->repairs.next(RepairProp::Window) ||
     p_->repairs.frame(RepairProp::Bed) != 32 || p_->repairs.frame(RepairProp::MariBed) != 28 ||
     p_->blocked(697, 320) || p_->blocked(568, 220) || p_->blocked(712, 250) ||
     !p_->blocked(24, 154) || !walk({72, 164}) || !walk({244, 286}) ||
     !p_->load("mansion_attic_320", "start") || !p_->load(standardMansion, "from_attic") ||
     p_->map.name != mariWing) {
  std::cerr << "Mari wing: the repaired passage or saved progress is invalid\n";
  return false;
 }
 std::ofstream(progress) << R"({"version":2,"floor":true,"bed":2,"window":4,"lantern":true,"kitchen":7})";
 p_->repairs.load(progress);
 if (p_->repairs.next(RepairProp::Bed) || p_->repairs.next(RepairProp::Window) ||
     p_->repairs.next(RepairProp::Floor) || !p_->repairs.next(RepairProp::MariBed)) return false;
 std::cout << "Mari wing: route, repairs and saved collisions passed\n";
 return true;
}

bool Exploration::self_test_hoshi_repairs(const std::string& screenshots) {
 const TestRepairSave save;
 const auto& temp = save.directory;
 if (p_->map.name != "mansion_props_320" || temp.empty()) return false;
 const auto progress = temp / "repairs.json";
 std::ofstream(progress) << R"({"version":1,"floor":false,"bed":0,"lantern":false})";
 p_->repairs.load(progress);
 return [&] {
  std::array<bool, SDL_SCANCODE_COUNT> input{};
  const auto step = [&](float dt) { p_->update(dt, input.data()); };
  const auto press = [&](SDL_Scancode key) {
   input[key] = true;
   step(0.f);
   input[key] = false;
   step(0.f);
  };
  const auto click = [&](SDL_FRect box) {
   auto& frame = p_->app.frame();
   frame.mouseX = (box.x + box.w / 2.f) * 1920.f / p_->canvasW;
   frame.mouseY = (box.y + box.h / 2.f) * 1080.f / p_->canvasH;
   frame.click = true;
   step(0.f);
   frame = {};
  };
  const auto walk = [&](SDL_Scancode key, float distance) {
   const float duration = distance / p_->map.speed;
   const int steps = int(std::ceil(duration / .02f));
   input[key] = true;
   for (int i = 0; i < steps; ++i) step(duration / steps);
   input[key] = false;
   step(0.f);
  };
  const auto target = [&](RepairProp prop) {
   const auto* object = p_->inspectionTarget();
   return object && object->type == "repair" && object->repair == prop;
  };
  const auto capture = [&](const char* name) {
   if (screenshots.empty()) return true;
   p_->app.begin_frame();
   p_->draw();
   return p_->app.screenshot((fs::path(screenshots) / (std::string(name) + ".png")).string());
  };
  if (!p_->load(p_->map.name, "hoshi_entrance") || !target(RepairProp::Floor) ||
      !p_->blocked(563.f, 318.f) || !capture("01-broken-floor")) return false;
  constexpr int maxOrbs = HoshiRepairs::max_memory_orbs;
  press(SDL_SCANCODE_E);
  if (p_->repairs.active() || p_->repairs.memory_orbs() != 0 || !p_->blocked(563.f, 318.f)) return false;
  click(p_->orbsButton());
  p_->repairs.load(progress);
  if (p_->repairs.memory_orbs() != maxOrbs) return false;
  click(p_->orbsButton());
  p_->repairs.load(progress);
  if (p_->repairs.memory_orbs() != 0) return false;
  click(p_->orbsButton());
  press(SDL_SCANCODE_E);
  step(.50f);
  click(p_->orbsButton());
  if (!p_->repairs.active() || p_->repairs.frame(RepairProp::Floor) < 4 ||
      p_->repairs.memory_orbs() != maxOrbs || !p_->blocked(563.f, 318.f) ||
      !capture("02-floor-in-progress")) return false;
  step(.8f);
  if (p_->repairs.active() || p_->repairs.memory_orbs() != maxOrbs - 1 || p_->blocked(563.f, 318.f) ||
      target(RepairProp::Floor) || !capture("03-floor-ready")) return false;
  walk(SDL_SCANCODE_D, 146.f);
  walk(SDL_SCANCODE_W, 69.f);
  if (std::abs(p_->x - 664.f) > .05f || std::abs(p_->y - 249.f) > .05f ||
      !target(RepairProp::Bed) || !capture("04-broken-bed")) return false;
  p_->repairs.set_memory_orbs(1);
  press(SDL_SCANCODE_E);
  if (p_->repairs.active() || p_->repairs.frame(RepairProp::Bed) != 0 ||
      p_->repairs.memory_orbs() != 1) return false;
  p_->repairs.load(progress);
  press(SDL_SCANCODE_E);
  step(.85f);
  if (p_->repairs.frame(RepairProp::Bed) < 8 || !capture("05-bed-slats")) return false;
  input[SDL_SCANCODE_D] = true;
  step(.65f);
  input[SDL_SCANCODE_D] = false;
  step(0.f);
  if (!p_->repairs.active() || std::abs(p_->x - 664.f) > .05f ||
      p_->repairs.frame(RepairProp::Bed) != 15 || !capture("06-empty-frame")) return false;
  step(.35f);
  if (!p_->repairs.active() || p_->repairs.frame(RepairProp::Bed) <= 15 ||
      p_->repairs.memory_orbs() != maxOrbs - 1 ||
      !capture("07-bed-mattress")) return false;
  step(.80f);
  if (!capture("08-bed-bedding")) return false;
  step(.5f);
  if (p_->repairs.active() || target(RepairProp::Bed) ||
      p_->repairs.frame(RepairProp::Bed) != 32 || !capture("09-bed-ready")) return false;
  p_->repairs.load(progress);
  press(SDL_SCANCODE_F5);
  if (p_->repairs.frame(RepairProp::Bed) != 32 || p_->repairs.memory_orbs() != maxOrbs - 3)
   return false;
  walk(SDL_SCANCODE_S, 20.f);
  walk(SDL_SCANCODE_D, 72.f);
  walk(SDL_SCANCODE_W, 18.f);
  if (!target(RepairProp::Lantern) || !capture("10-lantern-broken")) return false;
  press(SDL_SCANCODE_E);
  step(.78f);
  if (p_->repairs.lantern_light() <= 0.f || p_->repairs.lantern_light() >= 1.f ||
      !capture("11-lantern-ignition")) return false;
  press(SDL_SCANCODE_ESCAPE);
  p_->repairs.load(progress);
  if (p_->done || p_->repairs.active() || target(RepairProp::Lantern) ||
      p_->blocked(563.f, 318.f) || p_->repairs.frame(RepairProp::Bed) != 32 ||
      p_->repairs.lantern_light() != 1.f || !capture("12-lantern-ready")) return false;
  walk(SDL_SCANCODE_S, 18.f);
  walk(SDL_SCANCODE_A, 72.f);
  walk(SDL_SCANCODE_W, 74.f);
  step(.9f);
  if (!target(RepairProp::Window) || p_->repairs.frame(RepairProp::Window) != 0 ||
      !capture("13-window-boarded")) return false;

  const auto floorBlue = [&]() -> int {
   auto* renderer = p_->app.renderer();
   p_->app.begin_frame();
   p_->draw();
   const auto point = p_->screen(680.f, 201.f, 1.f, 1.f);
   const SDL_Rect sample{int(point.x), int(point.y), 1, 1};
   auto* previous = SDL_GetRenderTarget(renderer);
   SDL_SetRenderTarget(renderer, p_->canvas);
   std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixel(
       SDL_RenderReadPixels(renderer, &sample), SDL_DestroySurface);
   SDL_SetRenderTarget(renderer, previous);
   SDL_Color color{};
   if (!pixel || !SDL_ReadSurfacePixel(pixel.get(), 0, 0, &color.r, &color.g, &color.b, &color.a)) return -1;
   return color.b;
  };
  const int dark = floorBlue();
  p_->repairs.set_memory_orbs(0);
  press(SDL_SCANCODE_E);
  if (p_->repairs.active() || p_->repairs.frame(RepairProp::Window) != 0) return false;
  p_->repairs.load(progress);
  press(SDL_SCANCODE_E);
  step(.48f);
  if (!p_->repairs.active() || p_->repairs.frame(RepairProp::Window) <= 0 ||
      !capture("14-window-unboarding")) return false;
  step(.56f);
  if (!p_->repairs.active() || p_->repairs.frame(RepairProp::Window) != 10 ||
      p_->repairs.memory_orbs() != 1 || dark < 0 || floorBlue() != dark ||
      !capture("15-window-broken")) return false;
  step(.73f);
  if (!p_->repairs.active() || floorBlue() != dark || !capture("16-hanging-curtains")) return false;
  step(.50f);
  if (!p_->repairs.active() || p_->repairs.frame(RepairProp::Window) != 21 ||
      !capture("17-curtains-closed")) return false;
  step(.80f);
  if (!p_->repairs.active() || p_->repairs.frame(RepairProp::Window) != 29 ||
      floorBlue() != dark || !capture("18-curtains-open-shade-down")) return false;
  step(.54f);
  const int opening = floorBlue();
  if (!p_->repairs.active() || opening <= dark || !capture("19-shade-lifting")) return false;
  step(.50f);
  p_->repairs.load(progress);
  press(SDL_SCANCODE_F5);
  if (target(RepairProp::Window) || p_->repairs.frame(RepairProp::Window) != 39 ||
      p_->repairs.frame(RepairProp::Bed) != 32 || p_->repairs.lantern_light() != 1.f ||
      p_->repairs.memory_orbs() != 0 || p_->blocked(563.f, 318.f) ||
      floorBlue() <= opening || !capture("20-window-ready")) return false;
  click(p_->orbsButton());
  click(p_->resetButton());
  p_->repairs.load(progress);
  if (p_->x != 376.f || p_->y != 280.f || p_->repairs.memory_orbs() != 0 ||
      !p_->blocked(563.f, 318.f) || p_->repairs.frame(RepairProp::Bed) != 0 ||
      p_->repairs.frame(RepairProp::Window) != 0 || p_->repairs.lantern_light() != 0.f) return false;
  const auto legacy = temp / "legacy.json";
  std::ofstream(legacy) << R"({"version":1,"floor":true,"bed":1,"lantern":true,"window":2})";
  p_->repairs.load(legacy);
  if (p_->repairs.next(RepairProp::Window) || p_->repairs.frame(RepairProp::Window) != 39 ||
      p_->repairs.frame(RepairProp::Bed) != 15 || p_->repairs.lantern_light() != 1.f ||
      p_->repairs.memory_orbs() != 0 || p_->blocked(563.f, 318.f)) return false;
  p_->repairs.set_memory_orbs(1);
  if (!p_->repairs.start(RepairProp::Bed) || p_->repairs.frame(RepairProp::Bed) != 15) return false;
  step(1.6f);
  if (p_->repairs.next(RepairProp::Bed) || p_->repairs.frame(RepairProp::Bed) != 32 ||
      p_->repairs.memory_orbs() != 0) return false;
  std::ofstream(legacy) << R"({"version":2,"window":2})";
  p_->repairs.load(legacy);
  if (!p_->repairs.start(RepairProp::Window) || p_->repairs.frame(RepairProp::Window) != 21) return false;
  press(SDL_SCANCODE_ESCAPE);
  return !p_->done && !p_->repairs.active() && !p_->repairs.next(RepairProp::Window) &&
         p_->repairs.frame(RepairProp::Window) == 39 && p_->repairs.memory_orbs() == 0;
 }();
}

bool Exploration::self_test_mansion_walk(const std::string& screenshots) {
 const auto& map = p_->map;
 if ((map.name != standardMansion && map.name != hoshiKitchenMansion) || map.tile != 16 || map.speed <= 0)
   return false;
 const TestRepairSave save;
 if (save.directory.empty()) return false;
 const auto progress = save.directory / "repairs.json";
 p_->repairs.load(progress);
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
     std::cerr << "Mansion walkthrough could not reach " << name << '\n';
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
 const auto conversation = [&](const char* name, const char* shot) {
   press(SDL_SCANCODE_RETURN);
   if (p_->dialogue.empty() || p_->dialogueSpeaker != name || !capture(shot)) return false;
   press(SDL_SCANCODE_RETURN);
   if (p_->dialogueIndex != 1) return false;
   press(SDL_SCANCODE_ESCAPE);
   return p_->dialogue.empty() && !p_->done;
 };
 if (map.name == hoshiKitchenMansion) {
   const TestRepairSave save;
   if (save.directory.empty()) return false;
   const auto progress = save.directory / "kitchen.json";
   p_->repairs.load(progress);
   const auto repairAt = [&](int x, int y, RepairProp prop, const char* shot) {
     if (!visit(x, y, shot)) return false;
     const auto* target = p_->inspectionTarget();
     return target && target->type == "repair" && target->repair == prop;
   };
   if (!visit(9, 16, "01-kitchen") || !conversation("Хоши", "02-hoshi") ||
       !repairAt(4, 10, RepairProp::Floor, "03-closet-entrance") ||
       !repairAt(3, 6, RepairProp::Lantern, "04-closet") || !repairAt(4, 6, RepairProp::Bed, nullptr) ||
       !repairAt(3, 5, RepairProp::Window, "05-closet-window") ||
       !visit(12, 7, "06-darkroom") || !inspect("darkroom_camera", "07-polaroids") ||
       !visit(42, 18, "08-mari-room") || !conversation("Мари", "09-mari") ||
       !visit(40, 19, nullptr) || !inspect("mari_cards", "10-mari-cards")) return false;
   const bool returned = p_->load("mansion_attic_320", "from_hall") &&
                         p_->load(standardMansion, "from_attic") && p_->map.name == hoshiKitchenMansion;
   if (returned) std::puts("Hoshi kitchen layout passed: closet, darkroom, Mari, return from attic.");
   return returned;
 }
 const auto& props = p_->layer("props_depth")->objects;
 const auto clock = std::find_if(props.begin(), props.end(), [](const Object& o) {
   return property(o, "catalog_id", std::string()) == "clock";
 });
 if (clock == props.end()) return false;
 const auto clockOnScreen = p_->screen(clock->x, clock->y, clock->w, clock->h);
 if (clockOnScreen.x < 0 || clockOnScreen.y < 0 ||
     clockOnScreen.x + clockOnScreen.w > p_->canvasW ||
     clockOnScreen.y + clockOnScreen.h > p_->canvasH) return false;
 const float calm = p_->baseVignette;
 const float danger = p_->targetVignetteOpacity();
 if (calm <= 0.f || danger <= calm || p_->vignetteOpacity != calm ||
     !capture("00-corridor-calm")) return false;
 p_->updateVignette(.05f);
 if (p_->vignetteOpacity <= calm || p_->vignetteOpacity >= danger) return false;
 p_->updateVignette(.8f);
 if (danger - p_->vignetteOpacity > .01f || !capture("00-hall")) return false;

 enum class Action { None, Inspect, Dialogue, CheckWall, EnterDanger, ExitDanger };
 struct Stop {
   int x, y;
   const char* scene;
   Action action = Action::None;
   const char* target = nullptr;
   const char* actionScene = nullptr;
 };
 constexpr Stop stops[] = {
   {22,22,"01-front-door",Action::Inspect,"false_exit","02-front-door-inspect"},
   {23,13,"03-clock",Action::Inspect,"clock","04-clock-inspect"},
   {15,17,"05-mari-threshold"},
   {8,16,"06-mari",Action::Dialogue,"Мари","07-mari-dialogue"},
   {8,19,"08-card-table",Action::Inspect,"mari_cards","09-cards-inspect"},
   {14,16,"10-mari-wall",Action::CheckWall},
   {15,18,"10-mari-return"},
   {16,18,"10-enter-danger",Action::EnterDanger},
   {31,19,"11-hoshi-threshold",Action::ExitDanger},
   {43,17,"12-hoshi",Action::Dialogue,"Хоши","13-hoshi-dialogue"},
   {39,13,"14-photo-box",Action::Inspect,"hoshi_box","15-box-inspect"},
   {33,11,"16-service-entry",Action::Inspect,"latch","17-latch-inspect"},
   {32,9,"18-service-east"},
   {29,9,"19-service-elbow"},
   {29,11,"20-service-hall"},
   {22,11,"21-archive-entry"},
   {23,4,"22-alpina",Action::Inspect,"npc_alpina","23-alpina-talk"},
   {24,6,"24-recorder",Action::Inspect,"archive_records","25-recorder-inspect"},
   {21,7,"26-letter",Action::Inspect,"archive_note","27-letter-inspect"},
   {22,11,"28-archive-exit"},
   {29,21,"29-mirror",Action::Inspect,"mirror","30-mirror-inspect"},
   {23,17,"31-back-in-hall"},
 };
 for (const auto& stop : stops) {
   if (!visit(stop.x, stop.y, stop.scene)) return false;
   switch (stop.action) {
   case Action::None:
     break;
   case Action::Inspect:
     if (!inspect(stop.target, stop.actionScene)) return false;
     break;
   case Action::Dialogue:
     if (p_->targetVignetteOpacity() != calm || p_->vignetteOpacity - calm > .01f ||
         !conversation(stop.target, stop.actionScene)) return false;
     break;
   case Action::CheckWall:
     if (p_->clearInspectionPath(world(16),world(16))) return false;
     break;
   case Action::EnterDanger:
     if (p_->targetVignetteOpacity() != danger || p_->vignetteOpacity <= calm ||
         p_->vignetteOpacity >= danger) return false;
     break;
   case Action::ExitDanger:
     if (p_->targetVignetteOpacity() != calm || p_->vignetteOpacity <= calm ||
         p_->vignetteOpacity >= danger) return false;
     break;
   }
 }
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
     !useStairs("mansion_props_320",1,312,264,"38-descend-from-attic","39-hall-from-attic") ||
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
   for (int i=0; i<85 && monster->combat->windup<0.f; ++i) idle(1);
   p_->resetCamera();
   return monster->combat->windup>=0.f;
 };
 const auto dungeonError = [&](const char* stage) {
   std::cerr << "Dungeon walkthrough failed " << stage << " on tier " << p_->dungeonDepth << '\n';
   return false;
 };
 if (p_->dungeonDepth!=1 || p_->dungeonEnemies()!=2 || !visit(9,12,nullptr)) return dungeonError("at entry");
 keys[SDL_SCANCODE_S] = true;
 idle(65);
 keys[SDL_SCANCODE_S] = false;
 p_->update(0.f,keys.data());
 if (p_->stairTransition || std::abs(p_->y-245.9f)>.05f || p_->dungeonEnemies()!=2 || !capture("45-gate-locked"))
   return dungeonError("at the locked gate");
 p_->messageTime = 0.f;
 if (!waitForWindup() || !capture("46-basement-combat")) return dungeonError("at the first attack");
 const int healthBeforeHit = p_->dungeonHealth;
 idle(43);
 if (p_->dungeonHealth!=healthBeforeHit-1 || p_->stairTransition) return dungeonError("receiving damage");

 constexpr const char* tiers[] = {"mansion_basement_320", "mansion_basement_cistern_320", "mansion_basement_stores_320"};
 constexpr int exits[] = {9,12,6};
 for (unsigned depth=1; depth<7; ++depth) {
   if (p_->dungeonDepth!=depth || p_->dungeonEnemies()!=(depth==1?2:depth<5?3:4))
     return dungeonError("counting the monsters");
   while (const auto* monster = firstEnemy()) {
     const int health = monster->combat->health;
     const int enemies = p_->dungeonEnemies(), orbs = p_->repairs.memory_orbs();
     if (!placeForStrike(*monster,28.f) && !placeForStrike(*monster,20.f)) return dungeonError("positioning for a strike");
     press(SDL_SCANCODE_SPACE);
     idle(29);
     if (p_->stairTransition || monster->combat->health!=health-1) return dungeonError("fighting the monsters");
     const int earned = enemies - p_->dungeonEnemies();
     if (p_->repairs.memory_orbs() != std::min(HoshiRepairs::max_memory_orbs, orbs + earned))
       return dungeonError("earning memory orbs");
   }
   if (depth==1) {
     idle(138);
     press(SDL_SCANCODE_F5);
     if (p_->dungeonEnemies()!=0 || p_->dungeonDepth!=1) return dungeonError("keeping the floor cleared");
     p_->repairs.load(progress);
     if (p_->repairs.memory_orbs() != 2) return dungeonError("reloading earned memory orbs");
   }
   p_->x=152.f;p_->y=88.f;
   const int health = p_->dungeonHealth;
   const char* arrival = depth==1 ? "48-cistern" : depth==2 ? "49-stores" : nullptr;
   if (!visit(exits[(depth-1)%3],12,depth==1?"47-gate-open":nullptr) ||
       !useStairs(tiers[depth%3],1,152,72,nullptr,arrival) || p_->dungeonDepth!=depth+1 ||
       p_->dungeonHealth!=std::min(dungeonMaxHealth,health+1)) return dungeonError("descending");
 }
 if (p_->dungeonEnemies()!=4 || !useStairs("mansion_props_320",-1,440,312,"50-exit-from-depth","51-hall-from-depth") ||
     p_->dungeonDepth!=0 || !visit(27,19,nullptr) ||
     !useStairs("mansion_basement_320",1,152,72,nullptr,nullptr) || p_->dungeonDepth!=1 || !waitForWindup())
   return dungeonError("returning and starting a new run");
 p_->dungeonHealth=1;
 idle(80);
 if (p_->dungeonDepth || p_->map.name!="mansion_props_320" || p_->x!=440.f || p_->y!=312.f ||
     p_->message!="Макс очнулся в холле.") return dungeonError("recovering after defeat");
 if (p_->repairs.memory_orbs() != HoshiRepairs::max_memory_orbs ||
     !p_->load("mansion_props_320", "hoshi_entrance"))
   return dungeonError("bringing memory orbs back to the mansion");
 press(SDL_SCANCODE_E);
 idle(80);
 p_->repairs.load(progress);
 if (p_->blocked(563.f, 318.f) || p_->repairs.memory_orbs() != HoshiRepairs::max_memory_orbs - 1)
   return dungeonError("spending earned memory orbs on repairs");
 std::cout << "Mansion walkthrough passed: attic, seven dungeon tiers, direct exit, and recovery after defeat.\n";
 return true;
}
bool Exploration::self_test_mari_dialogue(){
 auto entities=p_->layer("entities");if(!entities)return false;
 auto npc=std::find_if(entities->objects.begin(),entities->objects.end(),[](const Object& o){return o.name=="mari";});
 if(npc==entities->objects.end())return false;
 p_->x=480;p_->y=118;if(p_->nearbyDialogue())return false;
 p_->x=npc->x+npc->w/2;p_->y=npc->y+npc->h+property(*npc,"foot_offset",0.f)+20;
 if(p_->nearbyDialogue()!=&*npc)return false;
 p_->beginDialogue(*npc);if(p_->dialogue.size()<3||p_->dialogueSpeaker!="Мари")return false;
 p_->resetCamera();p_->dialogueIndex=0;p_->app.begin_frame();p_->draw();SDL_Surface* first=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
 p_->dialogueIndex=1;p_->app.begin_frame();p_->draw();SDL_Surface* second=SDL_RenderReadPixels(p_->app.renderer(),nullptr);
 bool different=first&&second&&first->w==second->w&&first->h==second->h&&first->pitch==second->pitch&&std::memcmp(first->pixels,second->pixels,size_t(first->pitch)*first->h)!=0;
 if(first)SDL_DestroySurface(first);if(second)SDL_DestroySurface(second);p_->dialogue.clear();return different;
}
bool Exploration::self_test_essentials(){
 if(p_->map.name!="mansion_essentials_bedroom"||p_->map.tile!=16||p_->map.w!=20||p_->map.h!=11||p_->canvasW!=320||p_->canvasH!=180||!p_->map.playerMana)return false;
 auto visuals=p_->layer("props_depth"),entities=p_->layer("entities");if(!visuals||visuals->objects.size()!=13||!entities||entities->objects.size()!=3)return false;
 if(p_->blocked(160,113)||!p_->blocked(4,110)||!p_->blocked(40,100))return false;
 p_->x=160;p_->y=113;p_->move(0,10);if(p_->y<122)return false;
 p_->app.begin_frame();p_->draw();SDL_Surface* frame=SDL_RenderReadPixels(p_->app.renderer(),nullptr);SDL_Surface* rgba=frame?SDL_ConvertSurface(frame,SDL_PIXELFORMAT_RGBA32):nullptr;bool good=rgba&&rgba->w==1920&&rgba->h==1080;
 if(good){auto* bytes=static_cast<unsigned char*>(rgba->pixels);for(int y=0;y<1080&&good;y+=6)for(int x=0;x<1920&&good;x+=6){auto* pixel=bytes+y*rgba->pitch+x*4;for(int dy=0;dy<6&&good;dy++)for(int dx=0;dx<6;dx++)if(std::memcmp(pixel,bytes+(y+dy)*rgba->pitch+(x+dx)*4,4)!=0){good=false;break;}}}
 if(rgba)SDL_DestroySurface(rgba);if(frame)SDL_DestroySurface(frame);return good;
}
}
