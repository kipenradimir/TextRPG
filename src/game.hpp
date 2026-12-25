#pragma once

#include <string>
#include <map>
#include <vector>

namespace rpg {
	using Id = unsigned long long;

	struct Room {
		std::string title;
		std::string description;
		std::map<std::string, std::string> exits;
	};

	struct World {
		std::string start;
		std::map<std::string, Room> rooms;
	};

	struct Player {
		std::string name;
		std::string room;
		int hp = 20;
	};

	struct Event {
		Id recipient;
		std::string text;
	};

	class Game {
	private:
		World world_;
		std::map<Id, Player> players_;

		std::vector<Event> look(Id id) const;
		std::vector<Event> notify(const std::string& room, Id except, const std::string& text) const;
	public:
		Game(World world);

		std::vector<Event> join(Id id);
		std::vector<Event> leave(Id id);
		std::vector<Event> command(Id id, const std::string& line);
	};

	World demoWorld();
}