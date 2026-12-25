#include "config.hpp"

#include <sstream>
#include <algorithm>

namespace rpg {
	Game::Game(World world) : world_(std::move(world)) {}

	std::vector<Event> Game::join(Id id) {
		auto name = "Player_" + std::to_string(id);
		players_.emplace(id, Player{ name, world_.start });
		auto events = notify(world_.start, id, name + " joined");
		const auto view = look(id);
		events.insert(events.end(), view.begin(), view.end());
		return events;
	}
	std::vector<Event> Game::leave(Id id) {
		const auto player = players_.find(id);
		if (player == players_.end()) return {};
		auto events = notify(player->second.room, id, player->second.name + " left");
		players_.erase(player);
		return events;
	}
	std::vector<Event> Game::command(Id id, const std::string& line) {
		auto& player = players_.at(id);
		std::istringstream input(line);
		std::string verb, argument, extra;
		input >> verb >> argument >> extra;
		if (verb == "help" && argument.empty())
			return { {id, "help | look | status | go <direction> | say <message> | name <nickname> | quit"} };
		if (verb == "look" && argument.empty())
			return look(id);
		if (verb == "status" && argument.empty())
			return { {id, player.name + " HP " + std::to_string(player.hp) + "/20"}};
		if (verb == "go" && !argument.empty() && extra.empty()) {
			const auto& exits = world_.rooms.at(player.room).exits;
			const auto exit = exits.find(argument);
			if (exit == exits.end()) return{ {id, "ERROR No exit that way"} };
			auto events = notify(player.room, id, player.name + " went " + argument);
			player.room = exit->second;
			const auto arrivals = notify(player.room, id, player.name + " arrived");
			const auto view = look(id);
			events.insert(events.end(), arrivals.begin(), arrivals.end());
			events.insert(events.end(), view.begin(), view.end());
			return events;
		}
		if (verb == "say" && !argument.empty()) {
			const auto first = line.find_first_not_of(" \t\r", line.find(verb) + verb.size());
			const auto message = line.substr(first);
			return notify(player.room, id, player.name + ": " + message);
		}
		if (verb == "name" && !argument.empty() && extra.empty()) {
			const auto used = std::any_of(players_.begin(), players_.end(), [&](const auto& entry) {
				return entry.first != id && entry.second.name == argument;
			});
			if (!validId(argument) || argument.compare(0, 7, "Player_") == 0 || used)
				return { {id, "ERROR Invalid or unavailable nickname"} };
			const auto events = notify(player.room, id, player.name + " is now " + argument);
			player.name = argument;
			return events;
		}
		return { {id, "ERROR Unknown command or arguments. Try help"} };
	}

	std::vector<Event> Game::look(Id id) const {
		const auto& player = players_.at(id);
		const auto& room = world_.rooms.at(player.room);
		std::string exits = "Exits:";
		for (const auto& entry : room.exits)
			exits += " " + entry.first;
		std::string nearby = "Nearby:";
		for (const auto& [otherId, other] : players_)
			if (otherId != id && other.room == player.room)
				nearby += " " + other.name;
		return { {id, room.title + " [" + player.room + "]"}, {id, room.description}, {id, exits}, {id, nearby} };
	}

	std::vector<Event> Game::notify(const std::string& room, Id except, const std::string& text) const {
		std::vector<Event> events;
		for (const auto& [id, player] : players_)
			if (id != except && (room.empty() || room == player.room))
				events.push_back({ id, text });
		return events;
	}

	World demoWorld() {
		return { "camp", {
			{"camp", {"Camp", "Camp description", {{"north", "ruins"}}}},
			{"ruins", {"Ruins", "Ruins description", {{"south", "camp"}, {"east", "vault"}}}},
			{"vault", {"Vault", "Vault description", {{"west", "ruins"}}}}
		}};
	}
}