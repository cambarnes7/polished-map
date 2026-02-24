#ifndef WORLD_MAP_H
#define WORLD_MAP_H

#include <vector>
#include <string>

#include "sub-map.h"

class World_Map {
public:
	enum class Result { WORLD_OK, WORLD_OVERLAP, WORLD_BAD_FILE, WORLD_BAD_FORMAT, WORLD_NULL };
private:
	std::vector<Sub_Map *> _sub_maps;
	std::string _world_file;   // .pwm file path
	std::string _directory;    // project root directory
	bool _modified;
public:
	World_Map();
	~World_Map();
	// Accessors
	inline size_t num_maps(void) const { return _sub_maps.size(); }
	inline Sub_Map *sub_map(size_t i) { return _sub_maps[i]; }
	inline const Sub_Map *const_sub_map(size_t i) const { return _sub_maps[i]; }
	inline const std::string &world_file(void) const { return _world_file; }
	inline void world_file(const std::string &f) { _world_file = f; }
	inline const std::string &directory(void) const { return _directory; }
	inline void directory(const std::string &d) { _directory = d; }
	inline bool modified(void) const { return _modified; }
	inline void modified(bool m) { _modified = m; }
	// Bounding box of entire world in metatile units
	void bounds(int32_t &min_x, int32_t &min_y, int32_t &max_x, int32_t &max_y) const;
	// Management
	Result add_sub_map(Sub_Map *sm);
	void remove_sub_map(size_t i);
	bool can_place(const Sub_Map *sm, int32_t wx, int32_t wy, const Sub_Map *exclude = NULL) const;
	Sub_Map *sub_map_at(int32_t wx, int32_t wy) const;
	size_t index_of(const Sub_Map *sm) const;
	// File I/O
	Result read_world(const char *f, Palettes pal);
	bool write_world(const char *f);
	// Cleanup
	void clear(void);
};

#endif
