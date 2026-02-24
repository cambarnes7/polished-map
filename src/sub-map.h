#ifndef SUB_MAP_H
#define SUB_MAP_H

#include <string>

#include "map.h"
#include "metatileset.h"

class Sub_Map {
private:
	std::string _blk_file;       // path to .blk file (relative to project dir)
	std::string _map_name;       // derived from filename (e.g., "Route29")
	std::string _directory;      // project root directory
	std::string _tileset_name;
	std::string _roof_name;
	Map _map;
	Metatileset _metatileset;
	int32_t _world_x, _world_y; // position in metatile units on world grid
	bool _selected;
	bool _loaded;
public:
	Sub_Map();
	~Sub_Map();
	// Accessors
	inline const std::string &blk_file(void) const { return _blk_file; }
	inline void blk_file(const std::string &f) { _blk_file = f; }
	inline const std::string &map_name(void) const { return _map_name; }
	inline void map_name(const std::string &n) { _map_name = n; }
	inline const std::string &directory(void) const { return _directory; }
	inline void directory(const std::string &d) { _directory = d; }
	inline const std::string &tileset_name(void) const { return _tileset_name; }
	inline void tileset_name(const std::string &t) { _tileset_name = t; }
	inline const std::string &roof_name(void) const { return _roof_name; }
	inline void roof_name(const std::string &r) { _roof_name = r; }
	inline Map &map(void) { return _map; }
	inline const Map &const_map(void) const { return _map; }
	inline Metatileset &metatileset(void) { return _metatileset; }
	inline const Metatileset &const_metatileset(void) const { return _metatileset; }
	inline int32_t world_x(void) const { return _world_x; }
	inline void world_x(int32_t x) { _world_x = x; }
	inline int32_t world_y(void) const { return _world_y; }
	inline void world_y(int32_t y) { _world_y = y; }
	inline void position(int32_t x, int32_t y) { _world_x = x; _world_y = y; }
	inline bool selected(void) const { return _selected; }
	inline void selected(bool s) { _selected = s; }
	inline bool loaded(void) const { return _loaded; }
	// Bounding box in metatile units
	inline int32_t right(void) const { return _world_x + (int32_t)_map.width(); }
	inline int32_t bottom(void) const { return _world_y + (int32_t)_map.height(); }
	inline uint8_t width(void) const { return _map.width(); }
	inline uint8_t height(void) const { return _map.height(); }
	// Load map and metatile data from project files
	std::string load(const char *blk_path, const char *directory,
		const char *tileset_name, const char *roof_name,
		uint8_t w, uint8_t h, Palettes pal);
	// Check if this sub-map overlaps another
	bool overlaps(const Sub_Map &other) const;
	// Check if a world coordinate falls within this sub-map
	bool contains(int32_t wx, int32_t wy) const;
	// Clear all data
	void clear(void);
};

#endif
