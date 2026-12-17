#ifndef NCHELPER_H
#define NCHELPER_H
#define _XOPEN_SOURCE 700
#include <ncurses.h>
#include <curses.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#include <wchar.h>
#include <ctype.h>
#include "nch_dll.h"

#define mouse_event MEVENT //I don't like MEVENT bro
#define WHEEL_UP    BUTTON4_PRESSED
#define WHEEL_DOWN  BUTTON5_PRESSED
/*
 * windowhandle.flags 
 */
#define NCH_SHOW_TITLE          (UINT64_C(1) << 0)
#define NCH_ENABLE_MOUSE        (UINT64_C(1) << 1) 
#define NCH_DIM_INACTIVE        (UINT64_C(1) << 2) 
#define NCH_REVERSE_SCROLL      (UINT64_C(1) << 3) 
#define NCH_SHOW_CURSOR         (UINT64_C(1) << 4) 
#define NCH_IS_VISIBLE          (UINT64_C(1) << 5) 
#define NCH_SCROLLABLE          (UINT64_C(1) << 6)
#define NCH_XSCROLLABLE         (UINT64_C(1) << 7)
#define NCH_HIGHTLIGHT_ACTIVE   (UINT64_C(1) << 8)

#define NCH_SELECTION_WRAP      (UINT64_C(1) << 32)

#define NCH_DEFAULT_FLAGS              (NCH_SHOW_CURSOR    | NCH_IS_VISIBLE | NCH_HIGHTLIGHT_ACTIVE)
#define NCH_DEFAULT_BUFFER_FLAGS       (NCH_DEFAULT_FLAGS  | NCH_SCROLLABLE | NCH_XSCROLLABLE)
#define NCH_DEFAULT_SELECTION_FLAGS    ((NCH_DEFAULT_FLAGS | NCH_SCROLLABLE) & ~NCH_SHOW_CURSOR)
#define NCH_DEFAULT_CHECKBUTTON_FLAGS  ((NCH_DEFAULT_FLAGS | NCH_ENABLE_MOUSE) & ~NCH_SHOW_CURSOR)
#define NCH_DEFAULT_SUBMITBUTTON_FLAGS ((NCH_DEFAULT_FLAGS | NCH_ENABLE_MOUSE) & ~NCH_SHOW_CURSOR)
#define NCH_DEFAULT_CONTAINER_FLAGS    (((NCH_DEFAULT_FLAGS | NCH_SCROLLABLE | NCH_ENABLE_MOUSE)\
                                       & ~(NCH_SHOW_CURSOR | NCH_HIGHTLIGHT_ACTIVE)))
#define NCH_DEFAULT_INPUT_FLAGS        (NCH_DEFAULT_FLAGS  | NCH_ENABLE_MOUSE)
#define NCH_DEFAULT_TEXTAREA_FLAGS     (NCH_DEFAULT_FLAGS  | NCH_ENABLE_MOUSE | NCH_SCROLLABLE | NCH_XSCROLLABLE)

#define NCH_HL_PAIR 100
#define NCH_HL_COL COLOR_PAIR(NCH_HL_PAIR)


#define CTRL_A 0x01
#define CTRL_B 0x02
#define CTRL_C 0x03
#define CTRL_D 0x04
#define CTRL_E 0x05
#define CTRL_F 0x06
#define CTRL_G 0x07
#define CTRL_H 0x08
#define CTRL_I 0x09
#define CTRL_J 0X0A
#define CTRL_K 0x0B
#define CTRL_L 0x0C
#define CTRL_M 0x0D
#define CTRL_N 0x0E
#define CTRL_O 0x0F
#define CTRL_P 0x10
#define CTRL_Q 0x11
#define CTRL_R 0x12
#define CTRL_S 0x13
#define CTRL_T 0x14
#define CTRL_U 0x15
#define CTRL_V 0x16
#define CTRL_W 0x17
#define CTRL_X 0x18
#define CTRL_Y 0x19
#define CTRL_Z 0x1A
#define CTRL_(n)   abs('a' - 1 - tolower(n)) 

#define KEY_DEL 0x7F
#define KEY_ESCAPE 27
#define KEY_TAB '\t'

/*
 * ncurses key definitions that dont seem to work
 */
#ifdef KEY_ENTER 
#undef KEY_ENTER
#define KEY_ENTER '\n'
#endif

/* There is a TABSIZE in ncurses library */
#define TABWIDTH 4 // <Replace tabs with n spaces
#define INPUT_MAX 256


typedef struct windowhandle windowhandle;
typedef struct{
  int16_t y;
  int16_t x;
}cursor;

WINDOW * create_window(int y, int x, int my, int mx);


typedef enum{
  WH_GENERIC = 0,
  WH_BUFFER,
  WH_SELECTION,
  WH_CONTAINER,
  WH_CONTAINER2,
  WH_CHECKBUTTON,
  WH_SUBMITBUTTON,
  WH_INPUT,           //analogous (thats spelled wrong) to html input (single line)
  WH_TEXTAREA         //analogus(?) textarea where it is multi-lines
}wh_type;


typedef enum{
  BORDER_OFF = 0,
  BORDER_ON,
  BORDER_TRANSPARENT,
}border_type;

typedef struct{
  char *input;              //upon init this gets malloc'd instantly, must be freed
  const char *default_text; //Text shown (in dim) when there is no input
  int32_t cin;
}input_wh_data;

typedef struct{
  nch_dll *contents;
  int32_t rin ;
  int32_t cin;
  int32_t rmax;
  int32_t cmax;
}textarea_wh_data;

typedef struct{
  /*functionality*/
  int is_enabled; // <Is the button allowed to be pushed?
  void (*action)(void *arg);

  /* [display_text] */
  const char *display_text;

}submitbutton_wh_data;

typedef struct{
  /*functionality*/
  int is_checked; // <Is it currently checked
  int is_enabled; // <Is the button allowed to be toggled?

  /* [ ] display_text */
  const char *display_text;
  char filled_char;
  char empty_char;

}checkbutton_wh_data;

typedef struct{
  windowhandle **children;
  size_t children_count;
  uint32_t active_child;
}container2_wh_data;

/*
 * Deprecated to not use I just don't feel like updating all the examples
 * instead use container_wh_data2, children is ** instead of just *
 */
typedef struct{
  windowhandle *children;
  size_t children_count;
  uint32_t active_child;
}container_wh_data;

typedef struct{
  uint32_t selection;
  wchar_t **entries; 
  uint32_t entries_count;
  int32_t cmax;
  int32_t rin ;
  int32_t cin;

}selection_wh_data;

typedef struct{
  wchar_t **contents;
  int32_t rin ;
  int32_t cin;
  int32_t rmax;
  int32_t cmax;
}buffer_wh_data;

typedef union{
  buffer_wh_data buffer;
  selection_wh_data selection;
  container_wh_data container;
  container2_wh_data container2;
  checkbutton_wh_data checkbutton;
  submitbutton_wh_data submitbutton;
  input_wh_data input;
  textarea_wh_data textarea;
}generic_wh_data;


typedef struct windowhandle{
  /* Common */
  WINDOW *win;
  void (*updater)(windowhandle *win);
  wh_type type;
  cursor curs;
  uint64_t flags;
  wchar_t *title;
  border_type border_type;
  uint8_t is_focused;

  generic_wh_data data;

}windowhandle;

/*
 * Helper struct that houses all info need to bind a cursor inside a window
 */
typedef struct{
  const uint64_t flags ;
  const int border_offset;
  const int my; 
  const int mx; 
  const int rmax; 
  const int cmax; 
  int *rin; 
  int *cin; 
  cursor *curs; 
}binding_info_t;
/*
 * Binds the cursor within the window
 * @return 0 if no params where altered (cursor was not bound. 
 * returns 1 if @rin, @cin, or @curs were altered
 */
int bind_wh_cursor(binding_info_t *info);

static inline int get_border_offset(const windowhandle *wh){
  return wh->border_type != BORDER_OFF;
}

/*
 * If ev takes place in wh, snaps the in-window cursor of @wh to the event @ev
 * otherwise, do nothing
 * wh must have NCH_ENABLE_MOUSE set
 */
void snap_cursor_to_click(windowhandle *wh, mouse_event ev);

/*
 * You can probably figure out what these next four functions do
 * Gets the actual corner(s), used for laying adjacent windows
 */
static inline void get_top_left_corner(const windowhandle *wh, int *y, int *x){
  getbegyx(wh->win, *y, *x);
}
static inline void get_top_right_corner(const windowhandle *wh, int *y, int *x){
  int sy, sx;
  getbegyx(wh->win, sy, sx);
  *y = sy;
  *x = sx + getmaxx(wh->win);
}
static inline void get_bottom_right_corner(const windowhandle *wh, int *y, int *x){
  int sy, sx;
  getbegyx(wh->win, sy, sx);
  *y = sy + getmaxy(wh->win);
  *x = sx + getmaxx(wh->win);
}
static inline void get_bottom_left_corner(const windowhandle *wh, int *y, int *x){
  int sy, sx;
  getbegyx(wh->win, sy, sx);
  *y = sy + getmaxy(wh->win);
  *x = sx;
}

/*
 * You can probably figure out what these next four functions do
 * Gets inside corners used for layout inside containers
 */
static inline void get_inside_top_left_corner(const windowhandle *wh, int *y, int *x){
  int off = get_border_offset(wh);
  getbegyx(wh->win, *y, *x);
  *y += off;
  *x += off;
}
static inline void get_inside_top_right_corner(const windowhandle *wh, int *y, int *x){
  int off = get_border_offset(wh);
  int sy, sx;
  getbegyx(wh->win, sy, sx);
  *y = sy;
  *x = sx + getmaxx(wh->win);
  *y += off;
  *x -= off;
}
static inline void get_inside_bottom_right_corner(const windowhandle *wh, int *y, int *x){
  int off = get_border_offset(wh);
  int sy, sx;
  getbegyx(wh->win, sy, sx);
  *y = sy + getmaxy(wh->win);
  *x = sx + getmaxx(wh->win);
  *y -= off;
  *x -= off;
}
static inline void get_inside_bottom_left_corner(const windowhandle *wh, int *y, int *x){
  int off = get_border_offset(wh);
  int sy, sx;
  getbegyx(wh->win, sy, sx);
  *y = sy + getmaxy(wh->win);
  *x = sx;
  *y -= off;
  *x += off;
}
static inline void get_inside_size(const windowhandle *wh, int *h, int *w){
  int sy, sx;
  int miy, mix;

  get_inside_top_left_corner(wh, &sy, &sx);
  get_inside_bottom_right_corner(wh, &miy, &mix);
  *h = miy - sy;
  *w = mix - sx;
}

/*
 * Search @n items of @handles to see if the event @ev takes place in it.
 * returns the index in @handles that ev took place in, or -1 on failure
 *
 * Will search in WH_CONTAINER and set the active child, returns inside the container
 */
int find_mouse_event_window(windowhandle *handles, const size_t n, mouse_event ev);
/*
 * Scroll (-/+)@d steps in @wh
 * wh must be type Scrollable
 */
void scroll_wh(windowhandle *wh,int d);
/*
 * Apply decorations like border, title, etc. to @wh
 */
void wh_apply_decorations(const windowhandle *wh);

/*
 * Moves cursor to @wh, and sets the visibility is that window has
 * the appropriate flag set
 */
void wh_focus(windowhandle *wh);


/*
 * See below
 */
static inline int is_wh_type(const windowhandle *wh, wh_type type){
  return (wh->type == type);
}

/*
 * See below
 */
static inline int is_wh_flag_set(const windowhandle *wh, const uint64_t flags){
  return ((wh->flags & flags) != 0 );
}

/*
 * returns a pointer to the focused child in @wh
 * wh must be a container type
 */
windowhandle * get_focused_leaf(windowhandle *wh);
/*
 * if checkbutton is enabled, toggle it.
 * return 0 on successful toggle, otherwise return 1
 */
int toggle_checkbutton(windowhandle *wh);

/*
 * writes the the thingymajig, you get it
 * returns number of characters written/deleted
 */
int write_to_input_wh(windowhandle *wh, int ch);
int delete_to_input_wh(windowhandle *wh);


enum cursor_move_dir{
  ROW_DEC = -2,
  COL_INC = -1,
  NOOP    =  0,
  COL_DEC =  1,
  ROW_INC =  2
};
/*
 * simlar to above, except instead of returning the number of characters
 * that were inserted/delete, returns an enum that specifies
 * the direction of change in cursor
 */
int write_to_textarea_wh(windowhandle *wh, int ch);
int delete_to_textarea_wh(windowhandle *wh);


/*
 * @wh selection box
 * @target entry we are trying to find, matches exactly
 *
 * @return index in data.entries of target
 *  or -1 if not found
 * To Do: add a lazy find
 */
int selction_wh_find_entry(const windowhandle * wh, const wchar_t * target);
/*
 * @wh selection box
 * @target entry we are trying to find, matches exactly
 *
 * @return index first entry that contains substr target
 *  or -1 if not found
 */
int selction_wh_lazy_find_entry(const windowhandle * wh, const wchar_t * target);
/*
 * @wh selection
 * @index index to change to
 *
 * Changes the selection of wh to index, scrolls if flag is set
 */
void change_selection(windowhandle *wh, const int index);
/*
 *Initializes @wh with default values
 * sets the type to @type and inferences the updater based on the type
 * flags are set to NCH_DEFAULT_FLAGS
 * cursor is placed at 0, 0
 * will pass to the type-specific init to set default type-specific flags
 */
void init_wh(windowhandle *wh, wh_type type);
void init_buffer_wh(windowhandle *wh);
void init_selection_wh(windowhandle *wh);
void init_container_wh(windowhandle *wh);
void init_checkbutton_wh(windowhandle *wh);
void init_container2_wh(windowhandle *wh);
void init_submitbutton_wh(windowhandle *wh);
void init_input_wh(windowhandle *wh);
void init_textarea_wh(windowhandle *wh);


/*
 * Each updater asserts its type then upcalls to 
 * generic_wh_updater to apply common updater functionality
 *
 */
void generic_wh_updater(windowhandle *wh);
void selection_wh_updater(windowhandle *wh);
void buffer_wh_updater(windowhandle *wh);
void fast_scrollable_wh_updater(windowhandle *wh); // ? Is shit need to fix
void container_wh_updater(windowhandle *wh);
void container2_wh_updater(windowhandle *wh);
void checkbutton_wh_updater(windowhandle *wh);
void submitbutton_wh_updater(windowhandle *wh);
void input_wh_updater(windowhandle *wh);
void textarea_wh_updater(windowhandle *wh);


/*
 * Deletes the @wh->win
 * If any of the wh->data.<type> contains malloc'd data
 * that stuff also gets freed (hopefully...)
 *
 */
void delete_wh(windowhandle *wh);
void delete_buffer_wh(windowhandle *wh);
void delete_selection_wh(windowhandle *wh);
void delete_container_wh(windowhandle *wh);
void delete_container2_wh(windowhandle *wh);
void delete_checkbutton_wh(windowhandle *wh);
void delete_submitbutton_wh(windowhandle *wh);
void delete_input_wh(windowhandle *wh);
void delete_textarea_wh(windowhandle *wh);



/* Misc/util functions */

static inline void nch_set_hl_color(short fg, short bg) { init_pair(NCH_HL_PAIR, fg, bg); }
/*
 * Inserts src at dest+pos. dest must be null or allocated
 * called realloc and returns a pointer to the 'string-inserted string'
 * What a dumb sentence i just wrote
 */
char * str_insert(char *dest, const size_t dlen, const size_t pos, const char *src);
void str_del_inline(char *s, const size_t len, const size_t pos);
void mem_shift_neg_at(void *ps, size_t size, ssize_t count);
void mem_shift_pos_at(void * ps, size_t size, size_t count);

#endif
