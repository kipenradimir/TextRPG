#include "config.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <set>
#include <iostream>

namespace rpg {
	struct Section {
		std::size_t line = 0;
		std::string type;
		std::string id;
		std::map<std::string, std::string> values;
	};

	bool validId(const std::string& value) {
		return !value.empty() && value.size() <= 24 && std::all_of(value.begin(), value.end(),
			   [](unsigned char ch) {return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_';});
	}

	void fail(const std::string& path, std::size_t line, const std::string& message) {
		throw std::runtime_error(path + ":" + std::to_string(line) + ": " + message);
	}

	std::string trim(const std::string& value) {
		const auto first = value.find_first_not_of(" \t\r");
		return first == std::string::npos ? "" : value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
	}

	std::vector<Section> sections(const std::string& path) {
		std::ifstream input(path);
		if (!input) throw std::runtime_error("Cannot open world file: " + path);
		std::vector<Section> output;
		std::set<std::pair<std::string, std::string>> seen;
		std::size_t number = 0;
		std::string line;
		while (std::getline(input, line)) {
			number++;
			line = trim(line);
			if (line.empty() || line.front() == '#' || line.front() == ';') continue;
			if (line.size() > 1024 || line.find_first_of("\r\0", 0, 2) != std::string::npos)
				fail(path, number, "Invalid line");
			if (line.front() == '[' && line.back() == ']') {
				Section section;
				section.line = number;
				std::istringstream words(line.substr(1, line.size() - 2));
				std::string extra;
				words >> section.type >> section.id >> extra;
				if (section.type.empty() || !extra.empty() || (section.type == "world" ? !section.id.empty() : !validId(section.id)))
					fail(path, number, "Invalid section header");
				if (!seen.emplace(section.type, section.id).second)
					fail(path, number, "Duplicate section");
				output.push_back(std::move(section));
				continue;
			}
			const auto equals = line.find('=');
			if(equals == std::string::npos || output.empty())
				fail(path, number, "Expected key=value");
			auto key = trim(line.substr(0, equals));
			auto value = trim(line.substr(equals + 1));
			if(key.empty() || value.empty() || !output.back().values.emplace(key, value).second)
				fail(path, number, "Empty or duplucate key/value");
		}
		if(input.bad()) fail(path, number, "Cannot read the file");
		return output;
	}

	World loadWorld(const std::string& path) {
		World world;
		for (const auto& section : sections(path)) {
			if (section.type == "world") {
				if (section.values.size() != 1 || section.values.count("start") != 1)
					fail(path, section.line, "Expected start in [world]");
				world.start = section.values.at("start");
				continue;
			}
			if (section.type != "room")
				fail(path, section.line, "Unknown section " + section.type);
			Room room;
			for (const auto& [key, value] : section.values) {
				if (key == "title") room.title = value;
				else if (key == "description") room.description = value;
				else if (key.compare(0,5,"exit.") == 0 && validId(key.substr(5))) room.exits.emplace(key.substr(5), value);
				else fail(path, section.line, "Unknown room key " + key);
			}
			if(room.title.empty() || room.description.empty())
				fail(path, section.line, "Room requires title and description");
			world.rooms.emplace(section.id, std::move(room));
		}

		if (!world.rooms.count(world.start)) 
			throw std::runtime_error("Start room does not exists");
		for (const auto& [id, room] : world.rooms)
			for (const auto& [dir, dest] : room.exits)
				if(!world.rooms.count(dest))
					throw std::runtime_error(id + " exit " + dir + " points to a missing room " + dest);

		return world;
	}
}