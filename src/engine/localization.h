#pragma once

#include <array>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>

namespace vz {

class Assets;

struct Language {
  std::string_view code, name, badge;
};

inline constexpr std::array languages{
    Language{"ru", "Русский", "RU"}, Language{"en", "English", "EN"},
    Language{"es", "Español", "ES"}, Language{"de", "Deutsch", "DE"},
    Language{"fr", "Français", "FR"}, Language{"pt-BR", "Português (Brasil)", "PT"},
};

// Marks English text for the catalog checker without translating it here.
constexpr const char* source_text(const char* english) { return english; }

class Localization {
 public:
  Localization(const Assets&, std::string_view requested);
  static int find(std::string_view code);
  int selected() const { return selected_; }
  void select(int index);
  std::string_view get(std::string_view source) const;
  std::string format(std::string_view source, std::initializer_list<std::string_view> args) const;

 private:
  using Catalog = std::map<std::string, std::string, std::less<>>;
  Catalog load(std::string_view code) const;
  void activate(int index);

  const Assets& assets_;
  Catalog current_;
  int selected_ = 0;
};

}  // namespace vz
