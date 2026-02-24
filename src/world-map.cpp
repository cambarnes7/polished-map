#include <cstdio>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <climits>

#pragma warning(push, 0)
#include <FL/filename.H>
#pragma warning(pop)

#include "world-map.h"
#include "config.h"
#include "utils.h"

World_Map::World_Map() : _sub_maps(), _world_file(), _directory(), _modified(false) {}

World_Map::~World_Map() {
	clear();
}

void World_Map::bounds(int32_t &min_x, int32_t &min_y, int32_t &max_x, int32_t &max_y) const {
	if (_sub_maps.empty()) {
		min_x = min_y = max_x = max_y = 0;
		return;
	}
	min_x = min_y = INT32_MAX;
	max_x = max_y = INT32_MIN;
	for (const Sub_Map *sm : _sub_maps) {
		min_x = std::min(min_x, sm->world_x());
		min_y = std::min(min_y, sm->world_y());
		max_x = std::max(max_x, sm->right());
		max_y = std::max(max_y, sm->bottom());
	}
}

World_Map::Result World_Map::add_sub_map(Sub_Map *sm) {
	if (!sm) return Result::WORLD_NULL;
	// Check overlap with all existing sub-maps
	for (const Sub_Map *existing : _sub_maps) {
		if (sm->overlaps(*existing)) {
			return Result::WORLD_OVERLAP;
		}
	}
	_sub_maps.push_back(sm);
	_modified = true;
	return Result::WORLD_OK;
}

void World_Map::remove_sub_map(size_t i) {
	if (i >= _sub_maps.size()) return;
	delete _sub_maps[i];
	_sub_maps.erase(_sub_maps.begin() + (ptrdiff_t)i);
	_modified = true;
}

bool World_Map::can_place(const Sub_Map *sm, int32_t wx, int32_t wy, const Sub_Map *exclude) const {
	if (!sm) return false;
	// Temporarily check a rectangle at (wx, wy) with sm's dimensions
	int32_t r = wx + (int32_t)sm->width();
	int32_t b = wy + (int32_t)sm->height();
	for (const Sub_Map *existing : _sub_maps) {
		if (existing == exclude) continue;
		// Check AABB overlap
		if (r <= existing->world_x() || existing->right() <= wx) continue;
		if (b <= existing->world_y() || existing->bottom() <= wy) continue;
		return false; // overlap
	}
	return true;
}

Sub_Map *World_Map::sub_map_at(int32_t wx, int32_t wy) const {
	for (Sub_Map *sm : _sub_maps) {
		if (sm->contains(wx, wy)) {
			return sm;
		}
	}
	return NULL;
}

size_t World_Map::index_of(const Sub_Map *sm) const {
	for (size_t i = 0; i < _sub_maps.size(); i++) {
		if (_sub_maps[i] == sm) return i;
	}
	return (size_t)-1;
}

World_Map::Result World_Map::read_world(const char *f, Palettes pal) {
	clear();

	std::ifstream ifs;
	open_ifstream(ifs, f);
	if (!ifs.is_open()) return Result::WORLD_BAD_FILE;

	// Derive project directory from .pwm file location
	char dir_buf[FL_PATH_MAX] = {};
	strncpy(dir_buf, f, FL_PATH_MAX - 1);
	// The .pwm file should be in the project root
	char *last_sep = NULL;
	for (char *p = dir_buf; *p; p++) {
		if (*p == '/' || *p == '\\') last_sep = p;
	}
	if (last_sep) {
		*(last_sep + 1) = '\0';
	} else {
		dir_buf[0] = '\0';
	}
	_directory = dir_buf;
	_world_file = f;

	while (ifs.good()) {
		std::string line;
		std::getline(ifs, line);

		// Skip comments and empty lines
		size_t start = line.find_first_not_of(" \t");
		if (start == std::string::npos) continue;
		if (line[start] == ';') continue;

		std::string trimmed = line.substr(start);

		// Parse "world_version N"
		if (trimmed.substr(0, 13) == "world_version") {
			// Version check (currently only v1)
			continue;
		}

		// Parse "map blk_file, tileset, roof, world_x, world_y, width, height"
		if (trimmed.substr(0, 4) != "map ") continue;

		std::istringstream lss(trimmed.substr(4));
		std::string blk_file, tileset, roof, sx, sy, sw, sh;
		std::getline(lss, blk_file, ','); trim(blk_file);
		std::getline(lss, tileset, ','); trim(tileset);
		std::getline(lss, roof, ','); trim(roof);
		std::getline(lss, sx, ','); trim(sx);
		std::getline(lss, sy, ','); trim(sy);
		std::getline(lss, sw, ','); trim(sw);
		std::getline(lss, sh, ';'); trim(sh); // allow trailing comment

		if (blk_file.empty() || tileset.empty() || sx.empty() || sy.empty() || sw.empty() || sh.empty()) {
			continue; // skip malformed lines
		}

		int32_t wx = (int32_t)std::stoi(sx);
		int32_t wy = (int32_t)std::stoi(sy);
		uint8_t w = (uint8_t)std::stoi(sw);
		uint8_t h = (uint8_t)std::stoi(sh);
		const char *roof_name = (roof == "(none)" || roof.empty()) ? NULL : roof.c_str();

		Sub_Map *sm = new Sub_Map();
		sm->position(wx, wy);
		std::string err = sm->load(blk_file.c_str(), _directory.c_str(), tileset.c_str(), roof_name, w, h, pal);
		if (!err.empty()) {
			// Failed to load this map, but continue loading others
			delete sm;
			continue;
		}

		// Add without overlap check during file load (trust the saved layout)
		_sub_maps.push_back(sm);
	}

	_modified = false;
	return _sub_maps.empty() ? Result::WORLD_BAD_FORMAT : Result::WORLD_OK;
}

bool World_Map::write_world(const char *f) {
	FILE *file = fl_fopen(f, "wb");
	if (!file) return false;

	fprintf(file, "; Polished World Map\n");
	fprintf(file, "world_version 1\n\n");

	for (const Sub_Map *sm : _sub_maps) {
		const char *roof = sm->roof_name().empty() ? "(none)" : sm->roof_name().c_str();
		fprintf(file, "map %s, %s, %s, %d, %d, %u, %u\n",
			sm->blk_file().c_str(),
			sm->tileset_name().c_str(),
			roof,
			(int)sm->world_x(), (int)sm->world_y(),
			(unsigned)sm->width(), (unsigned)sm->height());
	}

	fclose(file);
	_world_file = f;
	_modified = false;
	return true;
}

void World_Map::clear(void) {
	for (Sub_Map *sm : _sub_maps) {
		delete sm;
	}
	_sub_maps.clear();
	_world_file.clear();
	_directory.clear();
	_modified = false;
}
