#include <cstdio>

#pragma warning(push, 0)
#include <FL/filename.H>
#pragma warning(pop)

#include "sub-map.h"
#include "config.h"

Sub_Map::Sub_Map() : _blk_file(), _map_name(), _directory(), _tileset_name(), _roof_name(),
	_map(), _metatileset(), _world_x(0), _world_y(0), _selected(false), _loaded(false) {}

Sub_Map::~Sub_Map() {
	clear();
}

std::string Sub_Map::load(const char *blk_path, const char *directory,
	const char *tileset_name, const char *roof_name,
	uint8_t w, uint8_t h, Palettes pal) {
	clear();

	_blk_file = blk_path ? blk_path : "";
	_directory = directory ? directory : "";
	_tileset_name = tileset_name ? tileset_name : "";
	_roof_name = roof_name ? roof_name : "";

	// Derive map name from blk filename
	if (blk_path) {
		const char *basename = fl_filename_name(blk_path);
		if (basename) {
			_map_name = basename;
			// Strip extension(s) from name (e.g., "Route29.20x18.johto_modern.blk" -> "Route29")
			size_t dot = _map_name.find('.');
			if (dot != std::string::npos) {
				_map_name = _map_name.substr(0, dot);
			}
		}
	}

	// Set map dimensions and read blocks
	_map.size(w, h);

	char full_blk[FL_PATH_MAX] = {};
	snprintf(full_blk, FL_PATH_MAX, "%s%s", directory, blk_path);
	Map::Result mr = _map.read_blocks(full_blk);
	if (mr != Map::Result::MAP_OK && mr != Map::Result::MAP_TOO_SHORT && mr != Map::Result::MAP_TOO_LONG) {
		return std::string("Error reading ") + blk_path + "!\n\n" + Map::error_message(mr);
	}

	// Load metatile data (tileset graphics, metatiles, attributes, collisions)
	std::string err = _metatileset.load_from_project(directory, tileset_name, roof_name, pal);
	if (!err.empty()) {
		return err;
	}

	_loaded = true;
	return ""; // success
}

bool Sub_Map::overlaps(const Sub_Map &other) const {
	// Two axis-aligned rectangles overlap iff they overlap on both axes
	if (right() <= other.world_x() || other.right() <= _world_x) return false;
	if (bottom() <= other.world_y() || other.bottom() <= _world_y) return false;
	return true;
}

bool Sub_Map::contains(int32_t wx, int32_t wy) const {
	return wx >= _world_x && wx < right() && wy >= _world_y && wy < bottom();
}

void Sub_Map::clear(void) {
	_map.clear();
	_metatileset.clear();
	_blk_file.clear();
	_map_name.clear();
	_directory.clear();
	_tileset_name.clear();
	_roof_name.clear();
	_world_x = _world_y = 0;
	_selected = false;
	_loaded = false;
}
