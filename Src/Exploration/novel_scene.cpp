#include "Exploration/novel_scene.h"

#include <algorithm>

#include "Engine/assets.h"
#include "Engine/localization.h"
#include "Engine/text.h"
#include "Engine/ui.h"

namespace vz {
namespace {

constexpr Rect stage{0, 0, App::hd_width, App::hd_height};
constexpr Rect dialogueBox{156, 748, 1608, 246};
constexpr Color paper{244, 241, 238, 255};
constexpr Color accent{177, 217, 220, 255};

Rect choice_box(std::size_t index, std::size_t count) {
  return {dialogueBox.x, dialogueBox.y - 20.f - 54.f * float(count - index), dialogueBox.w, 48.f};
}

void draw_art(SDL_Renderer* renderer, Assets& assets, const std::string& path, Rect box, bool cover) {
  if (path.empty()) return;
  auto* texture = assets.texture(path);
  float width = 0, height = 0;
  if (!texture || !SDL_GetTextureSize(texture, &width, &height) || width <= 0 || height <= 0) return;
  const float scale = cover ? std::max(box.w / width, box.h / height) : std::min(box.w / width, box.h / height);
  const SDL_FRect destination{box.x + (box.w - width * scale) / 2, box.y + (box.h - height * scale) / 2,
                              width * scale, height * scale};
  SDL_ScaleMode previous;
  SDL_GetTextureScaleMode(texture, &previous);
  SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
  SDL_RenderTexture(renderer, texture, nullptr, &destination);
  SDL_SetTextureScaleMode(texture, previous);
}

}  // namespace

bool NovelScene::confirm(const App::Frame& frame) {
  if (last_line() && !choices.empty()) {
    const auto count = choices.size();
    if (frame.key == App::Key::Up) selected = (selected + count - 1) % count;
    if (frame.key == App::Key::Down) selected = (selected + 1) % count;
    if (frame.click) {
      for (std::size_t i = 0; i < count; ++i) {
        if (!choice_box(i, count).contains(frame.mouseX, frame.mouseY)) continue;
        selected = i;
        return true;
      }
    }
    return frame.key == App::Key::Enter || frame.key == App::Key::Space;
  }
  return frame.key == App::Key::Enter || frame.key == App::Key::Space ||
         (frame.click && stage.contains(frame.mouseX, frame.mouseY));
}

void NovelScene::draw(SDL_Renderer* renderer, Assets& assets, TextRenderer& text, const Localization& locale) const {
  // The scene can be played before its finished background is ready.
  constexpr SDL_FColor light{0.20f, 0.30f, 0.33f, 1.f};
  constexpr SDL_FColor dark{0.045f, 0.07f, 0.09f, 1.f};
  constexpr SDL_Vertex vertices[]{
      {{0, 0}, light, {}}, {{App::hd_width, 0}, light, {}},
      {{App::hd_width, App::hd_height}, dark, {}}, {{0, App::hd_height}, dark, {}}};
  constexpr int indices[]{0, 1, 2, 0, 2, 3};
  SDL_RenderGeometry(renderer, nullptr, vertices, 4, indices, 6);
  draw_art(renderer, assets, background, stage, true);
  const auto& line = lines[position.line];
  draw_art(renderer, assets, line.pose, {450, 30, 1020, 807}, false);
  ui::fill(renderer, dialogueBox, {13, 20, 25, 239});
  ui::fill(renderer, {dialogueBox.x, dialogueBox.y, dialogueBox.w, 2}, accent);
  text.draw_line(renderer, text.console(), locale.get(line.speaker), 204, 775, accent);
  const auto body = text.layout(text.novel(), locale.get(line.text), dialogueBox.w - 96);
  text.draw(renderer, text.novel(), body, 204, 824, 46, paper);

  if (last_line()) {
    for (std::size_t i = 0; i < choices.size(); ++i) {
      const auto box = choice_box(i, choices.size());
      ui::fill(renderer, box, i == selected ? Color{56, 83, 91, 250} : Color{13, 20, 25, 239});
      text.draw_line(renderer, text.console(), locale.get(choices[i].first), box.x + 48, box.y + 8, paper);
    }
  }
  const auto prompt = saveError ? source_text("Couldn’t save the scene. Press Enter to retry.")
      : last_line() && !choices.empty() ? source_text("↑ ↓  ·  Enter") : source_text("Enter  ·  Continue");
  text.draw_line(renderer, text.console(), locale.get(prompt), 204, 1018, accent);
}

}  // namespace vz
