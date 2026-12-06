#include <criterion/criterion.h>
#include <ncurses.h>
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



Test(border, offsets){

  windowhandle wh;
  init_wh(&wh, WH_GENERIC);
  cr_expect_eq(get_border_offset(&wh), 1);

  wh.border_type = BORDER_OFF;
  cr_expect_eq(get_border_offset(&wh), 0);

  wh.border_type = BORDER_TRANSPARENT;
  cr_expect_eq(get_border_offset(&wh), 1);
}


TestSuite(scroll, .init = setup, .fini = teardown);

static windowhandle make_buffer(void){
  windowhandle wh = {0};
  init_wh(&wh, WH_BUFFER);
  wh.win = newwin(5, 20, 0, 0);  
  cr_assert_not_null(wh.win);
  wh.data.buffer = (buffer_wh_data){ .rmax = 10 };
  return wh;
}

Test(scroll, moves_rin){
  windowhandle wh = make_buffer();

  scroll_wh(&wh, 3);
  cr_expect_eq(wh.data.buffer.rin, 3);

  scroll_wh(&wh, -2);
  cr_expect_eq(wh.data.buffer.rin, 1);
  delwin(wh.win);
}

Test(scroll, stays_in_bounds){
  windowhandle wh = make_buffer();

  scroll_wh(&wh, -1);
  cr_expect_eq(wh.data.buffer.rin, 0);

  scroll_wh(&wh, 10);
  cr_expect_eq(wh.data.buffer.rin, 7);
  delwin(wh.win);
}

Test(scroll, reversed){
  windowhandle wh;
  wh.win = newwin(5, 20, 0, 0);
  init_wh(&wh, WH_BUFFER);
  wh.flags |= NCH_REVERSE_SCROLL;
  wh.data.buffer = (buffer_wh_data){ .rin = 5, .rmax = 10 };

  scroll_wh(&wh, 2);
  cr_expect_eq(wh.data.buffer.rin, 3);
}

Test(scroll, container_scrolls_active_child){
  windowhandle kid = make_buffer();
  init_wh(&kid, WH_BUFFER);
  kid.data.buffer = (buffer_wh_data){ .rmax = 10 };

  windowhandle wh;
  init_wh(&wh, WH_CONTAINER);
  wh.data.container = (container_wh_data){ .children = &kid, .children_count = 1 };

  scroll_wh(&wh, 2);
  cr_expect_eq(kid.data.buffer.rin, 2);
}

Test(nch, snap_to_click){
  windowhandle wh;
  init_wh(&wh, WH_GENERIC);
  wh.flags |= NCH_ENABLE_MOUSE;
  wh.win = create_window(2, 3, 10, 20);

  mouse_event ev = { .y = 4, .x = 8 };
  snap_cursor_to_click(&wh, ev);
  cr_expect_eq(wh.curs.y, 2);
  cr_expect_eq(wh.curs.x, 5);

  delwin(wh.win);
}

Test(nch, snap_outside_does_nothing){
  windowhandle wh;
  init_wh(&wh, WH_GENERIC);
  wh.flags |= NCH_ENABLE_MOUSE;
  wh.win = create_window(2, 3, 10, 20);

  mouse_event ev = { .y = 0, .x = 0 };
  snap_cursor_to_click(&wh, ev);
  cr_expect_eq(wh.curs.y, 0);
  cr_expect_eq(wh.curs.x, 0);

  delwin(wh.win);
}

Test(nch, find_mouse_window){
  windowhandle wh;
  init_wh(&wh, WH_GENERIC);
  wh.flags |= NCH_ENABLE_MOUSE;
  wh.win = create_window(0, 0, 10, 20);

  mouse_event hit = { .y = 5, .x = 5 };
  mouse_event miss = { .y = 15, .x = 5 };
  cr_expect_eq(find_mouse_event_window(&wh, 1, hit), 0);
  cr_expect_eq(find_mouse_event_window(&wh, 1, miss), -1);

  delwin(wh.win);
}

Test(nch, find_mouse_sets_active_child){
  windowhandle kids[2];
  for(int i = 0; i < 2; i++){
    init_wh(&kids[i], WH_GENERIC);
    kids[i].flags |= NCH_ENABLE_MOUSE;
    kids[i].win = create_window(0, i * 10, 10, 10);
  }

  windowhandle wh;
  init_wh(&wh, WH_CONTAINER);
  wh.flags |= NCH_ENABLE_MOUSE;
  wh.win = create_window(0, 0, 10, 20);
  wh.data.container = (container_wh_data){ .children = kids, .children_count = 2 };

  mouse_event ev = { .y = 5, .x = 15 };
  cr_expect_eq(find_mouse_event_window(&wh, 1, ev), 0);
  cr_expect_eq(wh.data.container.active_child, 1);

  delwin(kids[0].win);
  delwin(kids[1].win);
  delwin(wh.win);
}
