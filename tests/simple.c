#include <criterion/criterion.h>
#include <stdio.h>
#include <string.h>
#include "../src/nchelper.h"

static SCREEN *screen;
static FILE *term_in, *term_out;

static void setup(void){
  term_in  = fopen("/dev/null", "r");
  term_out = fopen("/dev/null", "w");
  cr_assert_not_null(term_in);
  cr_assert_not_null(term_out);
  screen = newterm("xterm", term_out, term_in);
  cr_assert_not_null(screen);
  set_term(screen);
}

static void teardown(void){
  endwin();
  delscreen(screen);
  fclose(term_in);
  fclose(term_out);
}

TestSuite(nch, .init = setup, .fini = teardown);

/* ---------- helpers ---------- */

static char *rows[] = { "row0", "row1", "row2", "row3", "row4",
                        "row5", "row6", "row7", "row8", "row9" };
static char *items[] = { "alpha", "beta", "gamma" };

static windowhandle make_wh(int y, int x, int h, int w){
  windowhandle wh;
  memset(&wh, 0, sizeof wh);
  wh.win = newwin(h, w, y, x);
  cr_assert_not_null(wh.win);
  return wh;
}

static windowhandle make_scroll(char **lines, int count, int h, int w, int cmax){
  windowhandle wh = make_wh(0, 0, h, w);
  wh.type = WH_BUFFER;
  wh.flags = NCH_DEFAULT_BUFFER_FLAGS;
  wh.data.buffer.contents = lines;
  wh.data.buffer.rmax = count;
  wh.data.buffer.cmax = cmax;
  return wh;
}

static windowhandle make_select(int h, border_type border){
  windowhandle wh = make_wh(0, 0, h, 20);
  wh.type = WH_SELECTION;
  wh.flags = NCH_DEFAULT_SELECTION_FLAGS;
  wh.border_type = border;
  wh.data.selection.entries = items;
  wh.data.selection.entries_count = 3;
  return wh;
}

static mouse_event click(int y, int x){
  mouse_event ev;
  memset(&ev, 0, sizeof ev);
  ev.y = y;
  ev.x = x;
  return ev;
}

static int window_contains(WINDOW *win, const char *needle){
  char line[512];
  for(int y = 0; y < getmaxy(win); y++){
    if(mvwinnstr(win, y, 0, line, sizeof line - 1) != ERR && strstr(line, needle))
      return 1;
  }
  return 0;
}

static int is_blank(WINDOW *win, int y, int x){
  return (mvwinch(win, y, x) & A_CHARTEXT) == ' ';
}


Test(border, offset_for_each_type){
  windowhandle wh = {0};
  wh.border_type = BORDER_OFF;
  cr_expect_eq(get_border_offset(&wh), 0);
  wh.border_type = BORDER_ON;
  cr_expect_eq(get_border_offset(&wh), 1);
  wh.border_type = BORDER_TRANSPARENT;
  cr_expect_eq(get_border_offset(&wh), 1);
}

/* ---------- creation and decorations ---------- */

Test(nch, create_window_geometry_and_border){
  WINDOW *win = create_window(2, 3, 10, 20);
  cr_assert_not_null(win);
  cr_expect_eq(getbegy(win), 2);
  cr_expect_eq(getbegx(win), 3);
  cr_expect_eq(getmaxy(win), 10);
  cr_expect_eq(getmaxx(win), 20);
  cr_expect_not(is_blank(win, 0, 0));
  delwin(win);
}

Test(nch, decorations_border_only_when_on){
  windowhandle wh = make_wh(0, 0, 5, 20);
  wh.border_type = BORDER_TRANSPARENT;
  wh_apply_decorations(&wh);
  cr_expect(is_blank(wh.win, 0, 0));
  wh.border_type = BORDER_ON;
  wh_apply_decorations(&wh);
  cr_expect_not(is_blank(wh.win, 0, 0));
  cr_expect_not(is_blank(wh.win, 4, 19));
  delwin(wh.win);
}

Test(nch, decorations_title_centered){
  windowhandle wh = make_wh(0, 0, 5, 20);
  char buf[6];
  wh.title = "Hello";
  wh_apply_decorations(&wh);
  cr_expect_not(window_contains(wh.win, "Hello"));
  wh.flags = NCH_SHOW_TITLE;
  wh_apply_decorations(&wh);
  mvwinnstr(wh.win, 0, 7, buf, 5);
  cr_expect_str_eq(buf, "Hello");
  delwin(wh.win);
}

/* ---------- mouse ---------- */

Test(nch, snap_inside_uses_window_coordinates){
  windowhandle wh = make_wh(5, 10, 8, 20);
  wh.flags = NCH_ENABLE_MOUSE;
  snap_cursor_to_click(&wh, click(7, 14));
  cr_expect_eq(wh.curs.y, 2);
  cr_expect_eq(wh.curs.x, 4);
  snap_cursor_to_click(&wh, click(0, 0));
  cr_expect_eq(wh.curs.y, 2);
  cr_expect_eq(wh.curs.x, 4);
  delwin(wh.win);
}

Test(nch, snap_without_mouse_flag_does_nothing){
  windowhandle wh = make_wh(5, 10, 8, 20);
  snap_cursor_to_click(&wh, click(7, 14));
  cr_expect_eq(wh.curs.y, 0);
  cr_expect_eq(wh.curs.x, 0);
  delwin(wh.win);
}

Test(nch, find_window){
  windowhandle h[2] = { make_wh(0, 0, 5, 10), make_wh(10, 20, 5, 10) };
  h[0].flags = h[1].flags = NCH_ENABLE_MOUSE;
  cr_expect_eq(find_mouse_event_window(h, 2, click(1, 1)), 0);
  cr_expect_eq(find_mouse_event_window(h, 2, click(14, 29)), 1);
  cr_expect_eq(find_mouse_event_window(h, 2, click(5, 0)), -1);
  cr_expect_eq(find_mouse_event_window(h, 0, click(1, 1)), -1);
  h[1].flags = 0;
  cr_expect_eq(find_mouse_event_window(h, 2, click(11, 21)), -1);
  delwin(h[0].win);
  delwin(h[1].win);
}

/* ---------- scroll_wh ---------- */


Test(nch, scroll_moves_contents){
  windowhandle wh = make_scroll(rows, 10, 3, 20, 20);
  wh.flags |= NCH_ENABLE_MOUSE;
  scroll_wh(&wh, 3);
  cr_expect_eq(wh.data.buffer.rin, 3);
  scroll_wh(&wh, -2);
  cr_expect_eq(wh.data.buffer.rin, 1);
  scroll_wh(&wh, 0);
  cr_expect_eq(wh.data.buffer.rin, 1);
  delwin(wh.win);
}

Test(nch, scroll_stays_in_bounds){
  windowhandle wh = make_scroll(rows, 10, 3, 20, 20);
  scroll_wh(&wh, -1);
  cr_expect_eq(wh.data.buffer.rin, 0);
  scroll_wh(&wh, 10);
  cr_expect_eq(wh.data.buffer.rin, 7);
  scroll_wh(&wh, -100);
  cr_expect_eq(wh.data.buffer.rin, 0);
  delwin(wh.win);
}

Test(nch, scroll_reversed){
  windowhandle wh = make_scroll(rows, 10, 3, 20, 20);
  wh.flags |= NCH_REVERSE_SCROLL;
  wh.data.buffer.rin = 5;
  scroll_wh(&wh, 2);
  cr_expect_eq(wh.data.buffer.rin, 3);
  delwin(wh.win);
}

Test(nch, scroll_ignores_other_types){
  windowhandle wh = make_wh(0, 0, 3, 20);
  wh.type = WH_GENERIC;
  int y = wh.curs.y;
  scroll_wh(&wh, 2);
  cr_expect_eq(wh.curs.y, y);
  delwin(wh.win);
}

Test(nch, scroll_then_update_keeps_position){
  windowhandle wh = make_scroll(rows, 10, 3, 20, 20);
  wh.flags |= NCH_ENABLE_MOUSE;
  scroll_wh(&wh, 3);
  buffer_wh_updater(&wh);
  cr_expect_eq(wh.curs.y, 0);
  cr_expect_eq(wh.data.buffer.rin, 3);
  delwin(wh.win);
}

/* ---------- selection updater ---------- */

Test(nch, selection_draws_and_highlights){
  windowhandle wh = make_select(6, BORDER_ON);
  wh.curs.y = 2;
  selection_wh_updater(&wh);
  cr_expect(window_contains(wh.win, "alpha"));
  cr_expect(window_contains(wh.win, "gamma"));
  cr_expect_eq(wh.data.selection.selection, 1);
  cr_expect(mvwinch(wh.win, 2, 1) & A_REVERSE);
  cr_expect_not(mvwinch(wh.win, 1, 1) & A_REVERSE);
  delwin(wh.win);
}

Test(nch, selection_clamps_with_border){
  windowhandle wh = make_select(6, BORDER_ON);
  wh.curs.y = 10;
  selection_wh_updater(&wh);
  cr_expect_eq(wh.data.selection.selection, 2);
  wh.curs.y = 0;
  selection_wh_updater(&wh);
  cr_expect_eq(wh.data.selection.selection, 0);
  delwin(wh.win);
}
Test(nch, selection_wraps_with_border){
  windowhandle wh = make_select(6, BORDER_ON);
  wh.flags |= (NCH_SCROLLABLE | NCH_SELECTION_WRAP);
  wh.curs.y = 0;
  selection_wh_updater(&wh);
  cr_expect_eq(wh.data.selection.selection, 2);
  wh.curs.y = 4;
  selection_wh_updater(&wh);
  cr_expect_eq(wh.data.selection.selection, 0);
  delwin(wh.win);
}

Test(nch, selection_clamps_without_border){
  windowhandle wh = make_select(6, BORDER_OFF);
  wh.curs.y = 10;
  selection_wh_updater(&wh);
  cr_expect_eq(wh.data.selection.selection, 2);
  delwin(wh.win);
}


Test(nch, selection_wraps_up_without_border){
  windowhandle wh = make_select(6, BORDER_OFF);
  wh.flags |= (NCH_SCROLLABLE | NCH_SELECTION_WRAP);
  wh.curs.y = -1;
  selection_wh_updater(&wh);
  cr_expect_eq(wh.data.selection.selection, 2);
  delwin(wh.win);
}

Test(nch, selection_does_not_draw_over_border){
  windowhandle wh = make_select(3, BORDER_ON);   /* room for one entry */
  selection_wh_updater(&wh);
  cr_expect_not(window_contains(wh.win, "beta"));
  delwin(wh.win);
} /* ---------- scrollable updaters (both versions) ---------- */
static void check_draw(void (*update)(windowhandle *)){
  windowhandle wh = make_scroll(rows, 10, 3, 20, 20);
  wh.data.buffer.rin = 4;
  update(&wh);
  cr_expect(window_contains(wh.win, "row4"));
  cr_expect(window_contains(wh.win, "row6"));
  cr_expect_not(window_contains(wh.win, "row3"));
  cr_expect_not(window_contains(wh.win, "row7"));
  delwin(wh.win);
}

static void check_vertical(void (*update)(windowhandle *)){
  windowhandle wh = make_scroll(rows, 10, 3, 20, 20);
  wh.curs.y = -1;
  update(&wh);
  cr_expect_eq(wh.data.buffer.rin, 0);
  cr_expect_eq(wh.curs.y, 0);
  wh.curs.y = 3;
  update(&wh);
  cr_expect_eq(wh.data.buffer.rin, 1);
  cr_expect_eq(wh.curs.y, 2);
  wh.data.buffer.rin = 7;              /* last full page */
  wh.curs.y = 3;
  update(&wh);
  cr_expect_eq(wh.data.buffer.rin, 7);
  wh.curs.y = -1;
  update(&wh);
  cr_expect_eq(wh.data.buffer.rin, 6);
  delwin(wh.win);
}

static void check_horizontal(void (*update)(windowhandle *)){
  char *lines[] = { "abcdefghij", "x" };
  windowhandle wh = make_scroll(lines, 2, 3, 5, 10);
  wh.curs.x = 5;
  update(&wh);
  cr_expect_eq(wh.data.buffer.cin, 1);
  cr_expect_eq(wh.curs.x, 4);
  cr_expect(window_contains(wh.win, "bcdef"));
  cr_expect_not(window_contains(wh.win, "x"));
  wh.curs.x = -1;
  update(&wh);
  cr_expect_eq(wh.data.buffer.cin, 0);
  cr_expect(window_contains(wh.win, "abcde"));
  delwin(wh.win);
}


Test(nch, is_flagset){
  windowhandle wh;
  init_wh(&wh, WH_GENERIC);
  cr_expect_eq(is_wh_flag_set(&wh, NCH_DEFAULT_FLAGS), 1);
  cr_expect_eq(is_wh_flag_set(&wh, NCH_XSCROLLABLE), 0);
  cr_expect_eq(is_wh_flag_set(&wh, NCH_SCROLLABLE), 0);
  uint64_t not_enabled = ~NCH_DEFAULT_FLAGS;
  cr_expect_eq(is_wh_flag_set(&wh, not_enabled), 0);
}


Test(nch, is_type){
  windowhandle wh;
  init_wh(&wh, WH_GENERIC);
  cr_expect_eq(is_wh_type(&wh, WH_GENERIC), 1);
  cr_expect_eq(is_wh_type(&wh, WH_BUFFER), 0);
  cr_expect_eq(is_wh_type(&wh, WH_CONTAINER), 0);
  cr_expect_eq(is_wh_type(&wh, WH_SELECTION), 0);
}


Test(nch, scrollable_draw)      { check_draw(buffer_wh_updater); }
Test(nch, scrollable_vertical)  { check_vertical(buffer_wh_updater); }
Test(nch, scrollable_horizontal){ check_horizontal(buffer_wh_updater); }
Test(nch, fast_draw)            { check_draw(fast_scrollable_wh_updater); }
Test(nch, fast_vertical)        { check_vertical(fast_scrollable_wh_updater); }
Test(nch, fast_horizontal)      { check_horizontal(fast_scrollable_wh_updater); }

#include <criterion/criterion.h>
#include "../src/nchelper.h"

static void increment(void *item){
  (*(int *)item)++;
}

Test(for_each, visits_every_element_once){
  int nums[] = {1, 2, 3, 4};
  int want[] = {2, 3, 4, 5};
  for_each(nums, sizeof nums[0], 4, increment);
  cr_expect_arr_eq(nums, want, sizeof want);
}

Test(for_each, stops_after_n){
  int nums[] = {1, 2, 3, 4};
  int want[] = {2, 3, 3, 4};
  for_each(nums, sizeof nums[0], 2, increment);
  cr_expect_arr_eq(nums, want, sizeof want);
}

Test(for_each, zero_items_never_calls){
  int num = 7;
  for_each(&num, sizeof num, 0, increment);
  cr_expect_eq(num, 7);
}

typedef struct{
  char pad[13];
  int hits;
} odd_t;

static void hit(void *item){
  ((odd_t *)item)->hits++;
}

Test(for_each, uses_element_size_as_stride){
  odd_t items[3] = {0};
  for_each(items, sizeof items[0], 3, hit);
  for(int i = 0; i < 3; i++)
    cr_expect_eq(items[i].hits, 1);
}

static const void *seen[3];
static int seen_count;

static void record(void *item){
  seen[seen_count++] = item;
}

Test(for_each, passes_element_addresses_in_order){
  const char *words[] = {"a", "b", "c"};
  for_each(words, sizeof words[0], 3, record);
  cr_assert_eq(seen_count, 3);
  for(int i = 0; i < 3; i++)
    cr_expect_eq(seen[i], (const void *)&words[i]);
}
