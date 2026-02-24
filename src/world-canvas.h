#ifndef WORLD_CANVAS_H
#define WORLD_CANVAS_H

#pragma warning(push, 0)
#include <FL/Fl_Widget.H>
#include <FL/fl_draw.H>
#pragma warning(pop)

#include "world-map.h"

class Main_Window;

class World_Canvas : public Fl_Widget {
private:
	World_Map *_world_map;
	Main_Window *_main_window;
	// Viewport
	int _scroll_x, _scroll_y;   // scroll offset in pixels (top-left of viewport)
	int _zoom_level;             // 0=quarter, 1=half, 2=1x (default), 3=2x
	// Panning state
	int _pan_ox, _pan_oy;       // original scroll position when pan started
	int _pan_cx, _pan_cy;       // cursor position when pan started
	bool _panning;
	// Selection
	Sub_Map *_selected_map;
	Sub_Map *_hovered_map;
	// Dragging
	bool _dragging_map;
	int32_t _drag_start_wx, _drag_start_wy;
	int _drag_mouse_ox, _drag_mouse_oy;
public:
	World_Canvas(int x, int y, int w, int h, Main_Window *mw);
	// Accessors
	inline World_Map *world_map(void) { return _world_map; }
	inline void world_map(World_Map *wm) { _world_map = wm; }
	inline Sub_Map *selected_map(void) const { return _selected_map; }
	inline void selected_map(Sub_Map *sm) { _selected_map = sm; }
	inline int zoom_level(void) const { return _zoom_level; }
	void zoom_level(int z);
	// Coordinate conversion
	int metatile_screen_size(void) const;
	void world_to_screen(int32_t wx, int32_t wy, int &sx, int &sy) const;
	void screen_to_world(int sx, int sy, int32_t &wx, int32_t &wy) const;
	// Scrolling
	void center_on_world(int32_t wx, int32_t wy);
	void ensure_visible(void);
	// Drawing and event handling
	void draw(void) override;
	int handle(int event) override;
private:
	void draw_sub_map(const Sub_Map *sm);
	void draw_map_border(const Sub_Map *sm);
	void draw_map_label(const Sub_Map *sm);
	void draw_selection_highlight(const Sub_Map *sm);
	void draw_empty_background(void);
};

#endif
