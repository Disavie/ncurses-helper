#ifndef NCHELPER_H
#define NCHELPER_H
#include <ncurses.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>

/*
 * windowhandle.flags 
 */
#define NCH_SHOW_TITLE 0x01



typedef struct{
  int8_t y;
  int8_t x;
}cursor;

WINDOW * create_window(int y, int x, int my, int mx);


typedef enum{
  WH_GENERIC = 0,
  WH_SCROLLABLE,
  WH_SELECTION_BOX,
}wh_type;

typedef enum{
  BORDER_OFF = 0,
  BORDER_ON,
  BORDER_TRANSPARENT,
}border_type;


typedef struct{
  uint8_t selection;
  char *entries; //??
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
  uint8_t flags;

  char *title;
  border_type border_type;

}windowhandle;

static inline int get_border_offset(const windowhandle *wh){
  return wh->border_type != BORDER_OFF;
}

void wh_apply_decorations(const windowhandle *wh);
void generic_wh_updater(windowhandle *wh);
void scrollable_wh_updater(windowhandle *wh);
void fast_scrollable_wh_updater(windowhandle *wh);
#endif
