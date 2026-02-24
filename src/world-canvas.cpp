#include <cstdio>
#include <algorithm>
#include <cmath>

#pragma warning(push, 0)
#include <FL/Fl.H>
#include <FL/fl_draw.H>
#pragma warning(pop)

#include "world-canvas.h"
#include "main-window.h"
#include "config.h"

// Background color for empty world space
#define WORLD_BG_R 0x30
#define WORLD_BG_G 0x30
#define WORLD_BG_B 0x30

// Map border color
#define MAP_BORDER_R 0x80
#define MAP_BORDER_G 0x80
#define MAP_BORDER_B 0x80

// Selected map highlight color
#define SELECT_R 0xFF
#define SELECT_G 0xFF
#define SELECT_B 0x00

// Map label color
#define LABEL_R 0xFF
#define LABEL_G 0xFF
#define LABEL_B 0xFF

World_Canvas::World_Canvas(int x, int y, int w, int h, Main_Window *mw) :
	Fl_Widget(x, y, w, h), _world_map(NULL), _main_window(mw),
	_scroll_x(0), _scroll_y(0), _zoom_level(2),
	_pan_ox(0), _pan_oy(0), _pan_cx(0), _pan_cy(0), _panning(false),
	_selected_map(NULL), _hovered_map(NULL),
	_dragging_map(false), _drag_start_wx(0), _drag_start_wy(0),
	_drag_mouse_ox(0), _drag_mouse_oy(0) {}

int World_Canvas::metatile_screen_size(void) const {
	switch (_zoom_level) {
	case 0: return 8;   // 2px per tile
	case 1: return 16;  // 4px per tile
	case 2: return 32;  // 8px per tile (1x, default)
	case 3: return 64;  // 16px per tile (2x)
	default: return 32;
	}
}

void World_Canvas::zoom_level(int z) {
	// Remember world coord at center of viewport before zoom
	int cx = x() + w() / 2;
	int cy = y() + h() / 2;
	int32_t wx, wy;
	screen_to_world(cx, cy, wx, wy);

	_zoom_level = std::max(0, std::min(3, z));

	// Re-center on the same world coordinate
	center_on_world(wx, wy);
	redraw();
}

void World_Canvas::world_to_screen(int32_t wx, int32_t wy, int &sx, int &sy) const {
	int ms = metatile_screen_size();
	sx = x() + (int)(wx * ms) - _scroll_x;
	sy = y() + (int)(wy * ms) - _scroll_y;
}

void World_Canvas::screen_to_world(int sx, int sy, int32_t &wx, int32_t &wy) const {
	int ms = metatile_screen_size();
	wx = (int32_t)std::floor((double)(sx - x() + _scroll_x) / ms);
	wy = (int32_t)std::floor((double)(sy - y() + _scroll_y) / ms);
}

void World_Canvas::center_on_world(int32_t wx, int32_t wy) {
	int ms = metatile_screen_size();
	_scroll_x = (int)(wx * ms) - w() / 2;
	_scroll_y = (int)(wy * ms) - h() / 2;
}

void World_Canvas::ensure_visible(void) {
	if (!_world_map || _world_map->num_maps() == 0) {
		_scroll_x = _scroll_y = 0;
		return;
	}
	int32_t min_x, min_y, max_x, max_y;
	_world_map->bounds(min_x, min_y, max_x, max_y);
	int32_t mid_x = (min_x + max_x) / 2;
	int32_t mid_y = (min_y + max_y) / 2;
	center_on_world(mid_x, mid_y);
}

void World_Canvas::draw(void) {
	// Clip to widget bounds
	fl_push_clip(x(), y(), w(), h());

	// Draw background
	draw_empty_background();

	if (_world_map) {
		// Draw each sub-map
		for (size_t i = 0; i < _world_map->num_maps(); i++) {
			const Sub_Map *sm = _world_map->const_sub_map(i);
			if (!sm->loaded()) continue;
			draw_sub_map(sm);
			draw_map_border(sm);
			draw_map_label(sm);
		}

		// Draw selection highlight on top
		if (_selected_map && _selected_map->loaded()) {
			draw_selection_highlight(_selected_map);
		}
	}

	fl_pop_clip();
}

void World_Canvas::draw_empty_background(void) {
	fl_color(WORLD_BG_R, WORLD_BG_G, WORLD_BG_B);
	fl_rectf(x(), y(), w(), h());
}

void World_Canvas::draw_sub_map(const Sub_Map *sm) {
	int ms = metatile_screen_size();
	int sx, sy;
	world_to_screen(sm->world_x(), sm->world_y(), sx, sy);

	int map_px_w = (int)sm->width() * ms;
	int map_px_h = (int)sm->height() * ms;

	// Visibility check: skip if entirely outside viewport
	if (sx + map_px_w < x() || sx > x() + w()) return;
	if (sy + map_px_h < y() || sy > y() + h()) return;

	const Metatileset &mts = sm->const_metatileset();
	const Map &map = sm->const_map();

	if (_zoom_level >= 2) {
		// At 1x or 2x zoom: use draw_metatile for full-fidelity rendering
		bool use_zoom = (_zoom_level == 3);
		for (uint8_t my = 0; my < map.height(); my++) {
			for (uint8_t mx = 0; mx < map.width(); mx++) {
				int bx = sx + (int)mx * ms;
				int by = sy + (int)my * ms;
				// Skip blocks outside viewport
				if (bx + ms < x() || bx > x() + w()) continue;
				if (by + ms < y() || by > y() + h()) continue;
				Block *b = map.block(mx, my);
				mts.draw_metatile(bx, by, b->id(), use_zoom, false);
			}
		}
	} else {
		// At sub-1x zoom: draw simplified colored rectangles per block
		// Use the first tile's average color for a rough approximation
		for (uint8_t my = 0; my < map.height(); my++) {
			for (uint8_t mx = 0; mx < map.width(); mx++) {
				int bx = sx + (int)mx * ms;
				int by = sy + (int)my * ms;
				if (bx + ms < x() || bx > x() + w()) continue;
				if (by + ms < y() || by > y() + h()) continue;
				Block *b = map.block(mx, my);
				uint8_t id = b->id();
				if (id < mts.size()) {
					// Sample center tile's color for the overview
					const Metatile *mt = const_cast<Metatileset &>(mts).metatile(id);
					const Tile *t = mt->tile(1, 1); // center-ish tile
					const Deep_Tile *dt = mts.const_tileset().const_tile_or_roof(t->index());
					// Sample center pixel
					const uchar *px = dt->const_colored_pixel(t->palette(), 4, 4);
					fl_color(px[0], px[1], px[2]);
				} else {
					fl_color(EMPTY_RGB);
				}
				fl_rectf(bx, by, ms, ms);
			}
		}
	}
}

void World_Canvas::draw_map_border(const Sub_Map *sm) {
	int ms = metatile_screen_size();
	int sx, sy;
	world_to_screen(sm->world_x(), sm->world_y(), sx, sy);
	int map_px_w = (int)sm->width() * ms;
	int map_px_h = (int)sm->height() * ms;

	fl_color(MAP_BORDER_R, MAP_BORDER_G, MAP_BORDER_B);
	fl_rect(sx, sy, map_px_w, map_px_h);
}

void World_Canvas::draw_map_label(const Sub_Map *sm) {
	if (_zoom_level < 1) return; // too small for labels

	int sx, sy;
	world_to_screen(sm->world_x(), sm->world_y(), sx, sy);

	fl_color(LABEL_R, LABEL_G, LABEL_B);
	fl_font(FL_HELVETICA, 10);
	fl_draw(sm->map_name().c_str(), sx + 2, sy + 10);
}

void World_Canvas::draw_selection_highlight(const Sub_Map *sm) {
	int ms = metatile_screen_size();
	int sx, sy;
	world_to_screen(sm->world_x(), sm->world_y(), sx, sy);
	int map_px_w = (int)sm->width() * ms;
	int map_px_h = (int)sm->height() * ms;

	fl_color(SELECT_R, SELECT_G, SELECT_B);
	fl_line_style(FL_SOLID, 2);
	fl_rect(sx - 1, sy - 1, map_px_w + 2, map_px_h + 2);
	fl_line_style(0); // reset
}

int World_Canvas::handle(int event) {
	switch (event) {
	case FL_PUSH: {
		if (Fl::event_button() == FL_MIDDLE_MOUSE) {
			// Start panning
			_panning = true;
			_pan_ox = _scroll_x;
			_pan_oy = _scroll_y;
			_pan_cx = Fl::event_x();
			_pan_cy = Fl::event_y();
			fl_cursor(FL_CURSOR_MOVE);
			return 1;
		}
		if (Fl::event_button() == FL_LEFT_MOUSE && _world_map) {
			int32_t wx, wy;
			screen_to_world(Fl::event_x(), Fl::event_y(), wx, wy);
			Sub_Map *clicked = _world_map->sub_map_at(wx, wy);

			if (clicked && clicked == _selected_map) {
				// Start dragging the selected map
				_dragging_map = true;
				_drag_start_wx = clicked->world_x();
				_drag_start_wy = clicked->world_y();
				_drag_mouse_ox = Fl::event_x();
				_drag_mouse_oy = Fl::event_y();
				fl_cursor(FL_CURSOR_MOVE);
				return 1;
			}

			// Select the clicked map (or deselect if clicking empty space)
			_selected_map = clicked;
			redraw();
			return 1;
		}
		break;
	}
	case FL_DRAG: {
		if (_panning) {
			int dx = Fl::event_x() - _pan_cx;
			int dy = Fl::event_y() - _pan_cy;
			_scroll_x = _pan_ox - dx;
			_scroll_y = _pan_oy - dy;
			redraw();
			return 1;
		}
		if (_dragging_map && _selected_map && _world_map) {
			int ms = metatile_screen_size();
			int dx_px = Fl::event_x() - _drag_mouse_ox;
			int dy_px = Fl::event_y() - _drag_mouse_oy;
			// Convert pixel delta to metatile delta (with rounding)
			int32_t new_wx = _drag_start_wx + (int32_t)std::round((double)dx_px / ms);
			int32_t new_wy = _drag_start_wy + (int32_t)std::round((double)dy_px / ms);
			// Only move if the new position doesn't overlap
			if (_world_map->can_place(_selected_map, new_wx, new_wy, _selected_map)) {
				_selected_map->position(new_wx, new_wy);
				_world_map->modified(true);
				redraw();
			}
			return 1;
		}
		break;
	}
	case FL_RELEASE: {
		if (_panning) {
			_panning = false;
			fl_cursor(FL_CURSOR_DEFAULT);
			return 1;
		}
		if (_dragging_map) {
			_dragging_map = false;
			fl_cursor(FL_CURSOR_DEFAULT);
			return 1;
		}
		break;
	}
	case FL_MOUSEWHEEL: {
		if (Fl::event_ctrl()) {
			// Zoom with Ctrl+scroll
			int new_zoom = _zoom_level + (Fl::event_dy() < 0 ? 1 : -1);
			zoom_level(new_zoom);
			return 1;
		}
		// Regular scroll: pan
		_scroll_x += Fl::event_dx() * 30;
		_scroll_y += Fl::event_dy() * 30;
		redraw();
		return 1;
	}
	case FL_ENTER:
		return 1;
	case FL_LEAVE:
		_hovered_map = NULL;
		return 1;
	case FL_MOVE: {
		if (_world_map) {
			int32_t wx, wy;
			screen_to_world(Fl::event_x(), Fl::event_y(), wx, wy);
			Sub_Map *hover = _world_map->sub_map_at(wx, wy);
			if (hover != _hovered_map) {
				_hovered_map = hover;
				// Could update status bar here
			}
		}
		return 1;
	}
	case FL_FOCUS:
	case FL_UNFOCUS:
		return 1;
	case FL_KEYDOWN: {
		int key = Fl::event_key();
		if (key == '+' || key == '=') {
			zoom_level(_zoom_level + 1);
			return 1;
		}
		if (key == '-') {
			zoom_level(_zoom_level - 1);
			return 1;
		}
		int scroll_amount = metatile_screen_size() * 2;
		if (key == FL_Left) { _scroll_x -= scroll_amount; redraw(); return 1; }
		if (key == FL_Right) { _scroll_x += scroll_amount; redraw(); return 1; }
		if (key == FL_Up) { _scroll_y -= scroll_amount; redraw(); return 1; }
		if (key == FL_Down) { _scroll_y += scroll_amount; redraw(); return 1; }
		if (key == FL_Delete && _selected_map && _world_map) {
			size_t idx = _world_map->index_of(_selected_map);
			if (idx != (size_t)-1) {
				_selected_map = NULL;
				_world_map->remove_sub_map(idx);
				redraw();
				return 1;
			}
		}
		break;
	}
	}
	return Fl_Widget::handle(event);
}
