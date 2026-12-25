#include "config.hpp"

#include <iostream>

void show(const std::vector<rpg::Event>& events) {
	for (const auto& event : events)
		std::cout << event.text << '\n';
}

int main(int argc, char** argv) {
	try {
		if (argc > 2) {
			throw std::invalid_argument("Usage: rpg_local [world_file]");
		}
		rpg::Game game(rpg::loadWorld(argc > 1 ? argv[1] : "world/demo.ini"));
		rpg::Id player = 1;
		show(game.join(player));
		std::string line;
		while (std::getline(std::cin, line) && line != "quit")
			show(game.command(player, line));
	}
	catch (const std::exception& error) {
		std::cerr << "Game: " << error.what() << '\n';
		return 1;
	}
}