#include "vn/game.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

#include "engine/core.h"
#include "json.hpp"
#include "vn/ui.h"

namespace fs = std::filesystem;
using nlohmann::json;

namespace vz {

namespace {
constexpr Color kAccent = Color::rgb(224, 66, 63);
constexpr Color kText = Color::rgb(244, 244, 246);
constexpr Color kMuted = Color::rgb(160, 160, 168);
constexpr Color kPanel = Color::rgb(12, 12, 16, 210);

std::string join_path(const std::string& a, const std::string& b) {
  if (a.empty()) return b;
  if (a.back() == '/') return a + b;
  return a + "/" + b;
}
}  // namespace

Game::Game(App& app, Assets& assets, TextRenderer& text, Audio& audio)
    : app_(app), assets_(assets), text_(text), audio_(audio) {
  stage_.init(assets_);
  vm_.set_stage(&stage_);
  vm_.set_audio(&audio_);

  vm_.on_achievement = [this](const std::string& id) {
    if (std::find(achievements_.begin(), achievements_.end(), id) == achievements_.end()) {
      achievements_.push_back(id);
      write_save();
      toast(std::string(tr("Достижение: ", "Achievement: ")) + id);
    }
  };
  vm_.on_ending = [this](int ending) {
    if (std::find(endings_.begin(), endings_.end(), ending) == endings_.end()) {
      endings_.push_back(ending);
      write_save();
    }
  };
  vm_.on_checkpoint = [this]() { write_save(); };
  vm_.on_finished = [this]() { screen_ = Screen::Finale; };
}

bool Game::init() {
  char* pref = SDL_GetPrefPath("RedmoonGames", "Locked-VN-2027");
  if (pref) {
    prefsDir_ = pref;
    SDL_free(pref);
  }
  load_settings();
  apply_settings();
  load_script();
  read_save();
  return true;
}

void Game::load_settings() {
  const std::string path = join_path(prefsDir_, "settings.json");
  std::ifstream in(path);
  if (!in) return;
  try {
    json j;
    in >> j;
    settings_.music = j.value("music", settings_.music);
    settings_.sfx = j.value("sfx", settings_.sfx);
    settings_.cps = j.value("cps", settings_.cps);
    settings_.lang = j.value("lang", settings_.lang);
    settings_.fullscreen = j.value("fullscreen", settings_.fullscreen);
  } catch (const std::exception& e) {
    log_warn("settings.json: %s", e.what());
  }
}

void Game::save_settings() {
  if (prefsDir_.empty()) return;
  json j;
  j["music"] = settings_.music;
  j["sfx"] = settings_.sfx;
  j["cps"] = settings_.cps;
  j["lang"] = settings_.lang;
  j["fullscreen"] = settings_.fullscreen;
  std::ofstream out(join_path(prefsDir_, "settings.json"));
  out << j.dump(2);
}

void Game::apply_settings() {
  audio_.set_music_volume(settings_.music);
  audio_.set_sfx_volume(settings_.sfx);
}

void Game::set_language(const std::string& lang) {
  if (lang != "ru" && lang != "en") return;
  if (settings_.lang == lang) return;
  settings_.lang = lang;
  save_settings();
  load_script();
  screen_ = Screen::Menu;
}

void Game::load_script() {
  const std::string file = settings_.lang == "ru" ? "script/TestScript-RU.txt" : "script/TestScript-ENG.txt";
  std::string source;
  if (!assets_.read_text(file, source)) {
    log_warn("script missing: %s", file.c_str());
    scriptStatus_ = "script missing";
    return;
  }
  program_ = Program::parse(source, file);
  int errors = program_.errors();
  int warnings = program_.warnings();
  scriptStatus_ = std::to_string(errors) + " errors / " + std::to_string(warnings) + " warnings";
  log_info("script %s: %zu instructions, %d errors, %d warnings", file.c_str(),
           program_.code.size(), errors, warnings);
  for (const auto& d : program_.diagnostics) {
    if (d.error) log_warn("script:%d: %s", d.line, d.message.c_str());
  }
  vm_.set_program(program_);
  allAchievements_.clear();
  for (const auto& ins : program_.code) {
    if (ins.op == Op::Achievement &&
        std::find(allAchievements_.begin(), allAchievements_.end(), ins.a) == allAchievements_.end()) {
      allAchievements_.push_back(ins.a);
    }
  }
}

bool Game::read_save() {
  const std::string path = join_path(prefsDir_, "save.json");
  std::ifstream in(path);
  if (!in) {
    save_.valid = false;
    return false;
  }
  try {
    json j;
    in >> j;
    SaveData s;
    s.lang = j.value("lang", std::string("ru"));
    s.snapshot.pc = j.value("pc", 0);
    s.snapshot.segment = j.value("segment", 0);
    s.snapshot.good = j.value("good", 0);
    if (j.contains("flags")) {
      for (auto it = j["flags"].begin(); it != j["flags"].end(); ++it) {
        s.snapshot.flags[it.key()] = it.value().get<bool>();
      }
    }
    s.bg = j.value("bg", std::string());
    s.pose = j.value("pose", std::string());
    s.expr = j.value("expr", std::string());
    s.music = j.value("music", std::string());
    s.valid = true;
    save_ = s;
    if (j.contains("endings")) endings_ = j["endings"].get<std::vector<int>>();
    if (j.contains("achievements")) achievements_ = j["achievements"].get<std::vector<std::string>>();
    return true;
  } catch (const std::exception& e) {
    log_warn("save.json: %s", e.what());
  }
  save_.valid = false;
  return false;
}

void Game::write_save() {
  if (prefsDir_.empty() || program_.code.empty()) return;
  const VmSnapshot snap = vm_.snapshot();
  json j;
  j["version"] = 1;
  j["lang"] = settings_.lang;
  j["pc"] = snap.pc;
  j["segment"] = snap.segment;
  j["good"] = snap.good;
  j["flags"] = snap.flags;
  j["bg"] = stage_.background();
  j["pose"] = stage_.pose();
  j["expr"] = stage_.expression();
  j["music"] = audio_.current_music();
  j["endings"] = endings_;
  j["achievements"] = achievements_;
  std::ofstream out(join_path(prefsDir_, "save.json"));
  out << j.dump(2);
  save_.valid = true;
  save_.lang = settings_.lang;
  save_.snapshot = snap;
}

void Game::start_new_game() {
  vm_.restart();
  screen_ = Screen::Playing;
  focus_ = 0;
  if (settings_.lang == "ru") {
    stage_.set_background("black");
  }
  write_save();
}

void Game::on_quit() {
  if (screen_ == Screen::Playing || screen_ == Screen::Pause) write_save();
  save_settings();
}

void Game::show_screen_for_capture(const std::string& name) {
  if (name == "settings") {
    settingsReturn_ = Screen::Menu;
    screen_ = Screen::Settings;
  } else if (name == "achievements") {
    settingsReturn_ = Screen::Menu;
    screen_ = Screen::Achievements;
  } else if (name == "game") {
    start_new_game();
  } else {
    screen_ = Screen::Menu;
  }
  focus_ = 0;
}

void Game::toast(const std::string& message) {
  toastText_ = message;
  toastTime_ = 2.6f;
}

void Game::advance_debug(int lines) {
  for (int i = 0; i < lines && !vm_.done(); ++i) {
    if (vm_.waiting_choice()) {
      vm_.choose(0);
    } else {
      vm_.skip_typing();
      vm_.advance();
    }
    vm_.update(0.05f, 100000.0f);
  }
}

void Game::force_choice(int option) {
  if (vm_.waiting_choice()) vm_.choose(option);
}

bool Game::advance_to_choice() {
  int guard = 0;
  while (!vm_.done() && !vm_.waiting_choice() && guard++ < 5000) {
    vm_.skip_typing();
    vm_.advance();
    vm_.update(0.05f, 100000.0f);
  }
  return vm_.waiting_choice();
}

bool Game::auto_step() {
  if (vm_.done()) return false;
  if (vm_.waiting_choice()) {
    int pick = -1;
    for (int i = 0; i < vm_.choice_count(); ++i) {
      if (vm_.choice_enabled(i)) {
        pick = i;
        break;
      }
    }
    if (pick < 0) return false;
    vm_.choose(pick);
    vm_.update(0.05f, 100000.0f);
    return true;
  }
  vm_.skip_typing();
  vm_.advance();
  vm_.update(0.05f, 100000.0f);
  return true;
}

Rect Game::choice_rect(int index) const {
  const float w = 1120.0f;
  const float h = 96.0f;
  return Rect((kVirtualWidth - w) * 0.5f, 300.0f + static_cast<float>(index) * (h + 22.0f), w, h);
}

void Game::activate(const std::string& id) {
  if (id == "new") {
    start_new_game();
  } else if (id == "continue") {
    if (save_.valid && save_.lang == settings_.lang) {
      vm_.restore(save_.snapshot);
      stage_.restore(save_.bg, save_.pose, save_.expr);
      if (!save_.music.empty()) audio_.play_music(save_.music);
      screen_ = Screen::Playing;
    } else {
      toast(tr("Сохранение несовместимо с языком", "Save is not compatible with this language"));
    }
  } else if (id == "settings") {
    settingsReturn_ = screen_;
    screen_ = Screen::Settings;
    focus_ = 0;
  } else if (id == "achievements") {
    settingsReturn_ = screen_;
    screen_ = Screen::Achievements;
    focus_ = 0;
  } else if (id == "back") {
    screen_ = settingsReturn_;
    focus_ = 0;
  } else if (id == "quit") {
    quitRequested_ = true;
  } else if (id == "resume") {
    screen_ = Screen::Playing;
  } else if (id == "save") {
    write_save();
    toast(tr("Сохранено", "Saved"));
    screen_ = Screen::Pause;
  } else if (id == "menu") {
    write_save();
    screen_ = Screen::Menu;
    focus_ = 0;
  } else if (id == "music-") {
    settings_.music = std::max(0.0f, settings_.music - 0.05f);
    apply_settings();
    save_settings();
  } else if (id == "music+") {
    settings_.music = std::min(1.0f, settings_.music + 0.05f);
    apply_settings();
    save_settings();
  } else if (id == "sfx-") {
    settings_.sfx = std::max(0.0f, settings_.sfx - 0.05f);
    apply_settings();
    save_settings();
  } else if (id == "sfx+") {
    settings_.sfx = std::min(1.0f, settings_.sfx + 0.05f);
    apply_settings();
    save_settings();
  } else if (id == "speed-") {
    settings_.cps = std::max(15.0f, settings_.cps - 5.0f);
    save_settings();
  } else if (id == "speed+") {
    settings_.cps = std::min(150.0f, settings_.cps + 5.0f);
    save_settings();
  } else if (id == "lang") {
    set_language(settings_.lang == "ru" ? "en" : "ru");
  } else if (id == "fullscreen") {
    settings_.fullscreen = !settings_.fullscreen;
    app_.toggle_fullscreen();
    save_settings();
  }
}

void Game::handle_common_key(App::Key key) {
  if (key == App::Key::Down || key == App::Key::Right) {
    if (!items_.empty()) focus_ = (focus_ + 1) % static_cast<int>(items_.size());
  } else if (key == App::Key::Up || key == App::Key::Left) {
    if (!items_.empty()) focus_ = (focus_ + static_cast<int>(items_.size()) - 1) % static_cast<int>(items_.size());
  } else if (key == App::Key::Enter || key == App::Key::Space) {
    if (!items_.empty()) {
      const int idx = std::clamp(focus_, 0, static_cast<int>(items_.size()) - 1);
      if (items_[idx].enabled) pending_ = items_[idx].id;
    }
  }
}

void Game::update(float dt) {
  time_ += dt;
  audio_.update(dt);
  stage_.update(dt);
  if (toastTime_ > 0.0f) toastTime_ = std::max(0.0f, toastTime_ - dt);

  if (screen_ == Screen::Playing) {
    vm_.update(dt, settings_.cps);
    const App::Frame& f = app_.frame();
    if (f.key == App::Key::Escape) {
      screen_ = Screen::Pause;
      focus_ = 0;
      write_save();
    } else if (vm_.waiting_choice()) {
      if (f.click) {
        for (int i = 0; i < vm_.choice_count(); ++i) {
          if (choice_rect(i).contains(f.mouseX, f.mouseY) && vm_.choice_enabled(i)) {
            vm_.choose(i);
            break;
          }
        }
      }
    } else if (f.click || f.key == App::Key::Space || f.key == App::Key::Enter) {
      vm_.advance();
    }
    if (f.key == App::Key::F5) {
      const VmSnapshot snap = vm_.snapshot();
      load_script();
      vm_.set_program(program_);
      vm_.restore(snap);
      toast(tr("Сценарий перезагружен", "Script reloaded"));
    }
  } else {
    if (app_.frame().key == App::Key::Escape && screen_ != Screen::Menu) {
      screen_ = (screen_ == Screen::Settings || screen_ == Screen::Achievements) ? settingsReturn_ : Screen::Menu;
      focus_ = 0;
    }
    handle_common_key(app_.frame().key);
  }

  if (!pending_.empty()) {
    const std::string action = pending_;
    pending_.clear();
    activate(action);
  }
}

void Game::draw_item(Item& item, bool focused) {
  const bool hovered = item.rect.contains(app_.frame().mouseX, app_.frame().mouseY);
  ui::button(app_.renderer(), text_, item.rect, item.label, hovered, item.enabled, focused);
  if (hovered && item.enabled && app_.frame().click) pending_ = item.id;
}

void Game::draw() {
  SDL_Renderer* r = app_.renderer();
  items_.clear();
  switch (screen_) {
    case Screen::Menu: draw_menu(); break;
    case Screen::Playing: draw_dialogue(); break;
    case Screen::Pause: draw_pause(); break;
    case Screen::Settings: draw_settings(); break;
    case Screen::Achievements: draw_achievements(); break;
    case Screen::Finale: draw_finale(); break;
  }
  if (toastTime_ > 0.0f) {
    const float alpha = std::min(1.0f, toastTime_ / 0.6f);
    ui::fill(r, Rect(1420, 40, 440, 60), Color::rgb(20, 20, 24, static_cast<int>(220 * alpha)));
    ui::text_center(r, text_, text_.regular(26), toastText_, Rect(1420, 40, 440, 60),
                    Color::rgb(240, 240, 240, static_cast<int>(255 * alpha)), 34);
  }
}

void Game::draw_menu() {
  SDL_Renderer* r = app_.renderer();
  SDL_Texture* bg = assets_.texture_any("art/ui/menu_bg");
  if (bg) {
    const SDL_FRect dst{0, 0, kVirtualWidth, kVirtualHeight};
    SDL_RenderTexture(r, bg, nullptr, &dst);
  } else {
    ui::fill(r, Rect(0, 0, kVirtualWidth, kVirtualHeight), Color::rgb(18, 14, 18));
  }
  ui::fill(r, Rect(0, 0, 1180, kVirtualHeight), Color::rgb(8, 8, 10, 180));
  ui::fill(r, Rect(0, 0, kVirtualWidth, kVirtualHeight), Color::rgb(6, 6, 8, 40));

  TTF_Font* titleFont = text_.black(142);
  const std::string title = tr("ВЗАПЕРТИ", "LOCKED");
  text_.draw_line(r, titleFont, title, 120, 128, kText);
  ui::fill(r, Rect(124, 300, 96, 6), kAccent);
  text_.draw_line(r, text_.regular(30), tr("визуальная новелла · Redmoon Games",
                                           "a visual novel · Redmoon Games"),
                  124, 330, kMuted);

  float y = 420.0f;
  auto add = [&](const std::string& id, const std::string& label, bool enabled) {
    Item item;
    item.id = id;
    item.label = label;
    item.rect = Rect(120, y, 560, 78);
    item.enabled = enabled;
    items_.push_back(item);
    y += 96.0f;
  };

  const bool canContinue = save_.valid && save_.lang == settings_.lang;
  if (canContinue) add("continue", tr("Продолжить", "Continue"), true);
  add("new", tr("Новая игра", "New game"), true);
  add("settings", tr("Настройки", "Settings"), true);
  add("achievements", tr("Достижения", "Achievements"), true);
  add("quit", tr("Выход", "Quit"), true);

  TTF_Font* small = text_.regular(24);
  text_.draw_line(r, small, std::string("v") + VZ_VERSION + "  ·  C++20 / SDL3", 120, 1004,
                  Color::rgb(120, 120, 128));
  text_.draw_line(r, small, tr("Сценарий и арт: Redmoon Games", "Story and art: Redmoon Games"), 120,
                  1040, Color::rgb(120, 120, 128));

  focus_ = items_.empty() ? 0 : std::clamp(focus_, 0, static_cast<int>(items_.size()) - 1);
  for (int i = 0; i < static_cast<int>(items_.size()); ++i) draw_item(items_[i], i == focus_);
}

void Game::draw_settings() {
  SDL_Renderer* r = app_.renderer();
  ui::fill(r, Rect(0, 0, kVirtualWidth, kVirtualHeight), Color::rgb(10, 10, 13));
  ui::fill(r, Rect(300, 150, 1320, 780), kPanel);
  ui::border(r, Rect(300, 150, 1320, 780), Color::rgb(255, 255, 255, 30), 1.0f);
  text_.draw_line(r, text_.black(64), tr("Настройки", "Settings"), 360, 190, kText);

  float y = 300.0f;
  auto label = [&](const char* ru, const char* en, float yy, const std::string& value) {
    text_.draw_line(r, text_.regular(34), tr(ru, en), 370, yy + 8, kText);
    if (!value.empty()) {
      const float w = text_.measure(text_.regular(34), value);
      text_.draw_line(r, text_.regular(34), value, 1170 - w, yy + 8, kMuted);
    }
  };
  auto ctrl = [&](const char* id, const char* caption, float x, float yy, float w) {
    Item item;
    item.id = id;
    item.label = caption;
    item.rect = Rect(x, yy, w, 50);
    items_.push_back(item);
  };

  const std::string musicPct = std::to_string(static_cast<int>(settings_.music * 100)) + "%";
  const std::string sfxPct = std::to_string(static_cast<int>(settings_.sfx * 100)) + "%";
  const std::string speedPct = std::to_string(static_cast<int>(settings_.cps)) + " cps";

  label("Музыка", "Music", y, musicPct);
  ctrl("music-", "−", 1200, y, 56);
  ctrl("music+", "+", 1272, y, 56);
  y += 64.0f;
  label("Звуки", "Sound", y, sfxPct);
  ctrl("sfx-", "−", 1200, y, 56);
  ctrl("sfx+", "+", 1272, y, 56);
  y += 64.0f;
  label("Скорость текста", "Text speed", y, speedPct);
  ctrl("speed-", "−", 1200, y, 56);
  ctrl("speed+", "+", 1272, y, 56);
  y += 64.0f;
  label("Язык", "Language", y, settings_.lang == "ru" ? "Русский" : "English");
  ctrl("lang", tr("Сменить", "Switch"), 1180, y, 300);
  y += 64.0f;
  label("Полный экран", "Fullscreen", y, settings_.fullscreen ? "on" : "off");
  ctrl("fullscreen", tr("Переключить", "Toggle"), 1180, y, 300);

  Item back;
  back.id = "back";
  back.label = tr("Назад", "Back");
  back.rect = Rect(370, 700, 260, 64);
  items_.push_back(back);

  text_.draw_line(r, text_.regular(20), std::string("script: ") + scriptStatus_, 372, 800,
                  Color::rgb(90, 90, 98));

  for (int i = 0; i < static_cast<int>(items_.size()); ++i) draw_item(items_[i], i == focus_);
}

void Game::draw_achievements() {
  SDL_Renderer* r = app_.renderer();
  ui::fill(r, Rect(0, 0, kVirtualWidth, kVirtualHeight), Color::rgb(10, 10, 13));
  text_.draw_line(r, text_.black(64), tr("Достижения", "Achievements"), 120, 100, kText);

  const int unlockedEndings = static_cast<int>(endings_.size());
  text_.draw_line(r, text_.regular(28),
                  tr(("Концовки: " + std::to_string(unlockedEndings) + " / 3").c_str(),
                     ("Endings: " + std::to_string(unlockedEndings) + " / 3").c_str()),
                  120, 190, kMuted);

  float y = 250.0f;
  for (int i = 1; i <= 3; ++i) {
    const bool got = std::find(endings_.begin(), endings_.end(), i) != endings_.end();
    ui::fill(r, Rect(120, y, 820, 96), got ? Color::rgb(40, 26, 24, 230) : Color::rgb(22, 22, 26, 200));
    ui::fill(r, Rect(120, y, 6, 96), got ? kAccent : Color::rgb(90, 90, 96));
    text_.draw_line(r, text_.regular(32), tr("Концовка ", "Ending ") + std::to_string(i) + (got ? "" : "  ·  ???"),
                    150, y + 30, got ? kText : kMuted);
    y += 112.0f;
  }

  y += 20.0f;
  text_.draw_line(r, text_.regular(28), tr("Достижения", "Achievements"), 120, y, kMuted);
  y += 46.0f;
  for (const auto& id : allAchievements_) {
    const bool got = std::find(achievements_.begin(), achievements_.end(), id) != achievements_.end();
    text_.draw_line(r, text_.regular(26), (got ? "● " : "○ ") + id, 130, y, got ? kText : Color::rgb(110, 110, 118));
    y += 36.0f;
    if (y > 940) break;
  }

  Item back;
  back.id = "back";
  back.label = tr("Назад", "Back");
  back.rect = Rect(120, 980, 240, 64);
  items_.push_back(back);
  draw_item(items_.back(), true);
}

void Game::draw_dialogue() {
  SDL_Renderer* r = app_.renderer();
  stage_.draw(r);

  if (const char* dbg = SDL_getenv("VZ_NO_UI"); dbg && std::string(dbg) == "1") return;

  if (!vm_.done()) {
    SDL_Texture* panel = assets_.texture_any("art/ui/textbox_text");
    if (panel) {
      const SDL_FRect dst{84, 543, 1752, 497};
      SDL_RenderTexture(r, panel, nullptr, &dst);
    } else {
      ui::fill(r, Rect(84, 543, 1752, 497), Color::rgb(0, 0, 0, 210));
    }

    const std::string speaker = speaker_name(vm_.speaker());
    if (!speaker.empty()) {
      SDL_Texture* plate = assets_.texture_any("art/ui/textbox_name");
      if (plate) {
        const SDL_FRect dst{180, 470, 560, 87};
        SDL_RenderTexture(r, plate, nullptr, &dst);
      } else {
        ui::fill(r, Rect(168, 468, 616, 95), Color::rgb(0, 0, 0, 220));
      }
      text_.draw_line(r, text_.regular(34), speaker, 262, 491, Color::rgb(16, 16, 20));
    }

    TTF_Font* body = text_.regular(40);
    const std::string visible = vm_.visible_text();
    const TextLayout layout = text_.layout(body, visible, 1460.0f);
    text_.draw(r, body, layout, 232, 664, 60, kText, -1);

    if (!vm_.typing() && !vm_.waiting_choice() && fmod(time_, 1.0f) < 0.65f) {
      ui::fill(r, Rect(1790, 985, 16, 16), kAccent);
    }
  }

  if (vm_.waiting_choice()) {
    ui::fill(r, Rect(0, 0, kVirtualWidth, kVirtualHeight), Color::rgb(0, 0, 0, 110));
    for (int i = 0; i < vm_.choice_count(); ++i) {
      const Rect rect = choice_rect(i);
      const bool hovered = rect.contains(app_.frame().mouseX, app_.frame().mouseY);
      ui::button(r, text_, rect, vm_.choice_label(i), hovered, vm_.choice_enabled(i), false, 34);
      if (hovered && vm_.choice_enabled(i) && app_.frame().click) vm_.choose(i);
    }
  }
}

void Game::draw_pause() {
  SDL_Renderer* r = app_.renderer();
  stage_.draw(r);
  ui::fill(r, Rect(0, 0, kVirtualWidth, kVirtualHeight), Color::rgb(0, 0, 0, 170));
  ui::fill(r, Rect(660, 300, 600, 470), kPanel);
  text_.draw_line(r, text_.black(56), tr("Пауза", "Paused"), 700, 340, kText);
  float y = 440.0f;
  auto add = [&](const std::string& id, const std::string& label) {
    Item item;
    item.id = id;
    item.label = label;
    item.rect = Rect(700, y, 520, 68);
    items_.push_back(item);
    y += 84.0f;
  };
  add("resume", tr("Продолжить", "Resume"));
  add("save", tr("Сохранить", "Save"));
  add("settings", tr("Настройки", "Settings"));
  add("menu", tr("В главное меню", "Main menu"));
  for (int i = 0; i < static_cast<int>(items_.size()); ++i) draw_item(items_[i], i == focus_);
}

void Game::draw_finale() {
  SDL_Renderer* r = app_.renderer();
  ui::fill(r, Rect(0, 0, kVirtualWidth, kVirtualHeight), Color::rgb(6, 6, 8));
  text_.draw_line(r, text_.black(120), tr("КОНЕЦ", "THE END"), 120, 300, kText);
  ui::fill(r, Rect(126, 470, 96, 6), kAccent);
  text_.draw_line(r, text_.regular(30), tr("Спасибо за игру. История «Взаперти» закончилась, но не история Макса.",
                                          "Thanks for playing. The story of Locked is over, but not Max's."),
                  126, 510, kMuted);
  Item back;
  back.id = "menu";
  back.label = tr("В главное меню", "Main menu");
  back.rect = Rect(126, 620, 420, 72);
  items_.push_back(back);
  draw_item(items_.back(), true);
}

std::string Game::speaker_name(const std::string& raw) const {
  const std::string key = to_lower(raw);
  const bool ru = settings_.lang == "ru";
  if (key == "plr" || key == "pl" || key == "mks" || key.empty()) return ru ? "Макс" : "Maks";
  if (key == "hsi" || key == "hs") return ru ? "Хоши" : "Hoshi";
  if (key == "rmg") return ru ? "Редмун-тян" : "Redmoon";
  if (key == "br") return ru ? "Бармен" : "Bartender";
  return raw;
}

Color Game::speaker_color(const std::string& raw) const {
  const std::string key = to_lower(raw);
  if (key == "hsi" || key == "hs") return Color::rgb(255, 128, 64);
  if (key == "rmg" || key == "???") return Color::rgb(255, 84, 84);
  if (key == "br") return Color::rgb(120, 210, 200);
  return Color::rgb(120, 196, 255);
}

}  // namespace vz
