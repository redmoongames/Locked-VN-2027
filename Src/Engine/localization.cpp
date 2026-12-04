#include "Engine/localization.h"

#include <SDL3/SDL.h>

#include <memory>

#include "Engine/assets.h"
#include "Engine/core.h"
#include "Engine/preferences.h"
#include "json.hpp"

namespace vz {
namespace {

std::string language_file() {
  if (const char* path = SDL_getenv("VZ_LANGUAGE_SAVE"); path && *path) return path;
  return preferences::path("language.txt");
}

int preferred_language() {
  const auto path = language_file();
  if (!path.empty()) {
    std::size_t length = 0;
    const std::unique_ptr<void, decltype(&SDL_free)> saved(SDL_LoadFile(path.c_str(), &length), SDL_free);
    if (saved) {
      const auto code = utf8_trim({static_cast<const char*>(saved.get()), length});
      if (const int index = Localization::find(code); index >= 0) return index;
    }
  }
  int count = 0;
  const std::unique_ptr<SDL_Locale*, decltype(&SDL_free)> locales(SDL_GetPreferredLocales(&count), SDL_free);
  for (int i = 0; locales && i < count; ++i) {
    if (const auto* language = locales.get()[i]->language) {
      if (const int index = Localization::find(language); index >= 0) return index;
    }
  }
  return Localization::find("en");
}

}  // namespace

Localization::Localization(const Assets& assets, std::string_view requested)
    : assets_(assets) {
  activate(requested.empty() ? preferred_language() : find(requested));
}

int Localization::find(std::string_view code) {
  const auto separator = code.find_first_of("-_");
  const auto base = to_lower(code.substr(0, separator));
  for (int i = 0; i < int(languages.size()); ++i) {
    const auto tag = languages[i].code;
    if (tag.substr(0, tag.find('-')) == base) return i;
  }
  return -1;
}

Localization::Catalog Localization::load(std::string_view code) const {
  Catalog catalog;
  std::string content;
  if (!assets_.read_text("Locales/" + std::string(code) + ".json", content)) {
    log_warn("Missing locale: %.*s", int(code.size()), code.data());
    return catalog;
  }
  const auto entries = nlohmann::json::parse(content, nullptr, false);
  if (!entries.is_object()) {
    log_warn("Invalid locale: %.*s", int(code.size()), code.data());
    return catalog;
  }
  for (const auto& [source, value] : entries.items()) {
    if (const auto* translation = value.get_ptr<const std::string*>(); translation && !utf8_trim(*translation).empty())
      catalog.emplace(source, *translation);
  }
  return catalog;
}

void Localization::activate(int index) {
  selected_ = index >= 0 ? index : find("en");
  const auto code = languages[selected_].code;
  current_ = code == "en" ? Catalog{} : load(code);
}

void Localization::select(int index) {
  if (index < 0 || index >= int(languages.size())) return;
  if (index != selected_) activate(index);
  const auto path = language_file();
  if (path.empty()) return;
  const auto code = languages[index].code;
  if (!preferences::write(path, code)) {
    log_warn("Could not save language preference: %s", SDL_GetError());
  }
}

std::string_view Localization::get(std::string_view source) const {
  if (const auto found = current_.find(source); found != current_.end()) return found->second;
  return source;
}

std::string Localization::format(std::string_view source, std::initializer_list<std::string_view> args) const {
  const auto pattern = get(source);
  std::string result;
  for (std::size_t i = 0; i < pattern.size(); ++i) {
    if (pattern[i] == '{' && i + 2 < pattern.size() && pattern[i + 2] == '}' &&
        pattern[i + 1] >= '0' && pattern[i + 1] <= '9') {
      const auto index = std::size_t(pattern[i + 1] - '0');
      if (index < args.size()) {
        result += args.begin()[index];
        i += 2;
        continue;
      }
    }
    result += pattern[i];
  }
  return result;
}

}  // namespace vz
