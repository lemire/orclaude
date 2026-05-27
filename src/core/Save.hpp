#pragma once
#include <string>

namespace orion {

class Game;

bool save_game(const Game& game, const std::string& path, std::string* err = nullptr);
bool load_game(Game& game, const std::string& path, std::string* err = nullptr);

inline constexpr const char* DEFAULT_SAVE_PATH = "orion_save.json";

} // namespace orion
