#pragma once

#include "game.hpp"

namespace rpg {
	World loadWorld(const std::string& path);
	bool validId(const std::string& value);
}