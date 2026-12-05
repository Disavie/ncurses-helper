#ifndef NCHELPER_H
#define NCHELPER_H

#include <ncurses.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>


typedef struct{
  uint8_t y;
  uint8_t x;
}Cursor;
static Cursor curs;

WINDOW * create_window(int y, int x, int my, int mx);


typedef enum{
  GENERIC = 0,
  SCROLLABLE,
  SELECTION_BOX,
}wh_type;

typedef enum{
  ON = 0,
  OFF,
  TRANSPARENT,
}border_type;


typedef struct{
  uint8_t selection;
  char *entries; //??
}selection_wh_data;

typedef struct{
  char **contents;
  uint8_t rin ;
  uint8_t rout;
  uint8_t cin;
  uint8_t cout;
  uint8_t rmax;
  uint8_t cmax;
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
  char *title;
  border_type border_type;

}windowhandle;


void generic_wh_updater(windowhandle *wh);
void scrollable_wh_updater(windowhandle *wh);
void fast_scrollable_wh_updater(windowhandle *wh);
#endif
