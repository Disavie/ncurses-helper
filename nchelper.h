#ifndef NCHELPER_H
#define NCHELPER_H
#include <ncurses.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>

#define mouse_event MEVENT //I don't like MEVENT bro
#define WHEEL_UP    BUTTON4_PRESSED
#define WHEEL_DOWN  BUTTON5_PRESSED
/*
 * windowhandle.flags 
 * 0 - 15  are general
 * 16 - 31 apply to scrollable
 * 32 - 47 apply to selection 
 */
#define NCH_SHOW_TITLE      0x01
#define NCH_ENABLE_MOUSE    0x02
#define NCH_DIM_INACTIVE    0x08 // not implemented

#define NCH_REVERSE_SCROLL  0xFF

#define NCH_SELECTION_WRAP (UINT64_C(1) << 32)


typedef struct{
  int8_t y;
  int8_t x;
}cursor;

WINDOW * create_window(int y, int x, int my, int mx);


typedef enum{
  WH_GENERIC = 0,
  WH_SCROLLABLE,
  WH_SELECTION,
}wh_type;

typedef enum{
  BORDER_OFF = 0,
  BORDER_ON,
  BORDER_TRANSPARENT,
}border_type;


typedef struct{
  uint8_t selection;
  char **entries; //??
  uint32_t entries_count;
}selection_wh_data;

typedef struct{
  char **contents;
  int32_t rin ;
  int32_t cin;
  int32_t rmax;
  int32_t cmax;
}scrollable_wh_data;

typedef union{
  scrollable_wh_data scrollable;
  selection_wh_data selection;
}generic_wh_data;

typedef struct windowhandle windowhandle;

typedef struct windowhandle{
  WINDOW *win;
  void (*updater)(windowhandle *win);
  wh_type type;
  generic_wh_data data;
  cursor curs;
  uint64_t flags;

  char *title;
  border_type border_type;

}windowhandle;

static inline int get_border_offset(const windowhandle *wh){
  return wh->border_type != BORDER_OFF;
}

/*
 * If ev takes place in wh, snaps the in-window cursor of @wh to the event @ev
 * otherwise, do nothing
 * wh must have NCH_ENABLE_MOUSE set
 */
static inline void snap_cursor_to_click(windowhandle *wh, mouse_event ev){
  if(!(wh->flags & NCH_ENABLE_MOUSE)){
    return;
  }
  if(!wmouse_trafo(wh->win, &ev.y, &ev.x, false)) return;
  wh->curs.y = ev.y;
  wh->curs.x = ev.x;
}

/*
 * Search @n items of @handles to see if the event @ev takes place in it.
 * returns the index in @handles that ev took place in, or -1 on failure
 */
int find_mouse_event_window(const windowhandle *handles, const size_t n, mouse_event ev);
/*
 * Scroll (-/+)@d steps in @wh
 * wh must be type Scrollable
 */
void scroll_wh(windowhandle *wh,int d);
/*
 * Apply decorations like border, title, etc. to @wh
 */
void wh_apply_decorations(const windowhandle *wh);
void selection_wh_updater(windowhandle *wh);
void generic_wh_updater(windowhandle *wh);
void scrollable_wh_updater(windowhandle *wh);
void fast_scrollable_wh_updater(windowhandle *wh);
#endif
