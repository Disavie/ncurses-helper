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

Test(init, basic_init){
  windowhandle wh;
  init_wh(&wh, WH_GENERIC);
  cr_expect_eq(wh.updater, generic_wh_updater);
  cr_expect_eq(wh.type, WH_GENERIC);
  cr_expect_eq(wh.flags, NCH_DEFAULT_FLAGS);
  cr_expect_eq(wh.border_type, BORDER_ON);
  delete_wh(&wh);

}

Test(init, scrollable_init){
  windowhandle wh;
  init_wh(&wh, WH_BUFFER);
  cr_expect_eq(wh.updater, buffer_wh_updater);
  cr_expect_eq(wh.type, WH_BUFFER);
  cr_expect_eq(wh.flags, NCH_DEFAULT_BUFFER_FLAGS);
  cr_expect_eq(wh.border_type, BORDER_ON);

}
Test(init, selection_init){
  windowhandle wh;
  init_wh(&wh, WH_SELECTION);
  cr_expect_eq(wh.updater, selection_wh_updater);
  cr_expect_eq(wh.type, WH_SELECTION);
  cr_expect_eq(wh.flags, NCH_DEFAULT_SELECTION_FLAGS);
  cr_expect_eq(wh.border_type, BORDER_ON);
  delete_wh(&wh);

}

Test(init, basic_null){
  windowhandle wh;
  init_wh(&wh, 0);
  cr_expect_eq(wh.updater, generic_wh_updater);
  cr_expect_eq(wh.type, WH_GENERIC);
  cr_expect_eq(wh.flags, NCH_DEFAULT_FLAGS);
  cr_expect_eq(wh.border_type, BORDER_ON);
  delete_wh(&wh);
}
Test(init, textarea){
  windowhandle wh;
  init_wh(&wh, WH_TEXTAREA);
  cr_expect_eq(wh.updater, textarea_wh_updater);
  cr_expect_eq(wh.type, WH_TEXTAREA);
  cr_expect_eq(wh.flags, NCH_DEFAULT_TEXTAREA_FLAGS);
  cr_expect_eq(wh.border_type, BORDER_ON);
  cr_expect_eq(wh.data.textarea.cin, 0);
  cr_expect_eq(wh.data.textarea.cmax, 0);
  cr_expect_eq(wh.data.textarea.rin, 0);
  cr_expect_eq(wh.data.textarea.rmax, 1);
  delete_wh(&wh);

}

Test(init, basic_container){
  windowhandle wh;
  init_wh(&wh, WH_CONTAINER);
  cr_expect_eq(wh.updater, container_wh_updater);
  cr_expect_eq(wh.type, WH_CONTAINER);
  cr_expect_eq(wh.flags, NCH_DEFAULT_CONTAINER_FLAGS);
  cr_expect_eq(wh.border_type, BORDER_ON);
  delete_wh(&wh);
}

Test(init, basic_checkbutton){
  windowhandle wh;
  init_wh(&wh, WH_CHECKBUTTON);
  cr_expect_eq(wh.updater, checkbutton_wh_updater);
  cr_expect_eq(wh.type, WH_CHECKBUTTON);
  cr_expect_eq(wh.flags, NCH_DEFAULT_CHECKBUTTON_FLAGS);
  cr_expect_eq(wh.border_type, BORDER_ON);
  delete_wh(&wh);
}


Test(nch, corners){
  windowhandle wh;
  init_wh(&wh, 0);
  initscr();
  wh.win = create_window(0, 0, 50, 50);
  int y, x;
  get_top_left_corner(&wh, &y, &x);
  cr_expect_eq(y, 0);
  cr_expect_eq(x, 0);

  get_top_right_corner(&wh, &y, &x);
  cr_expect_eq(y, 0);
  cr_expect_eq(x, 50);

  get_bottom_left_corner(&wh, &y, &x);
  cr_expect_eq(y, 50);
  cr_expect_eq(x, 0);

  get_bottom_right_corner(&wh, &y, &x);
  cr_expect_eq(y, 50);
  cr_expect_eq(x, 50);

  delwin(wh.win);
}




Test(nch, inside_corners){
  windowhandle wh;
  init_wh(&wh, 0);
  wh.win = create_window(0, 0, 50, 50);
  int y, x;
  get_inside_top_left_corner(&wh, &y, &x);
  cr_expect_eq(y, 1);
  cr_expect_eq(x, 1);

  get_inside_top_right_corner(&wh, &y, &x);
  cr_expect_eq(y, 1);
  cr_expect_eq(x, 49);

  get_inside_bottom_left_corner(&wh, &y, &x);
  cr_expect_eq(y, 49);
  cr_expect_eq(x, 1);

  get_inside_bottom_right_corner(&wh, &y, &x);
  cr_expect_eq(y, 49);
  cr_expect_eq(x, 49);

  delwin(wh.win);
}

Test(nch, inside_corners_borderless){
  windowhandle wh;
  init_wh(&wh, 0);
  wh.border_type = BORDER_OFF;

  wh.win = create_window(0, 0, 50, 50);
  int y, x;
  get_inside_top_left_corner(&wh, &y, &x);
  cr_expect_eq(y, 0);
  cr_expect_eq(x, 0);

  get_inside_top_right_corner(&wh, &y, &x);
  cr_expect_eq(y, 0);
  cr_expect_eq(x, 50);

  get_inside_bottom_left_corner(&wh, &y, &x);
  cr_expect_eq(y, 50);
  cr_expect_eq(x, 0);

  get_inside_bottom_right_corner(&wh, &y, &x);
  cr_expect_eq(y, 50);
  cr_expect_eq(x, 50);

  delwin(wh.win);
}

Test(nch, inside_size){
  windowhandle wh;
  init_wh(&wh, 0);
  wh.win = create_window(0, 0, 10, 20);
  int h, w;
  get_inside_size(&wh, &h, &w);
  cr_expect_eq(h, 8);
  cr_expect_eq(w, 18);

  delwin(wh.win);
}



