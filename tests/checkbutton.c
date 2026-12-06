#include <criterion/criterion.h>
#include <signal.h>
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

TestSuite(checkbutton, .init = setup, .fini = teardown);

static void make_cb(windowhandle *wh, const char *text, int width){
  init_wh(wh, WH_CHECKBUTTON);
  wh->win = newwin(3, width, 0, 0);
  cr_assert_not_null(wh->win);
  wh->data.checkbutton.display_text = text;
}

static int border_of(WINDOW *win){
  chtype mask = A_CHARTEXT | A_ALTCHARSET;
  return (mvwinch(win, 0, 0) & mask) == (ACS_ULCORNER & mask);
}

/* compares the first content row, inside the border if there is one */
static void expect_text(WINDOW *win, const char *expected){
  char got[128], want[128];
  int off = border_of(win);
  int width = getmaxx(win) - 2 * off;
  for(int x = 0; x < width; x++)
    got[x] = (char)(mvwinch(win, off, off + x) & A_CHARTEXT);
  got[width] = '\0';
  snprintf(want, sizeof want, "%-*s", width, expected);
  cr_expect_str_eq(got, want);
}

Test(checkbutton, toggle){
  windowhandle wh;
  make_cb(&wh, "a", 20);
  cr_expect_eq(toggle_checkbutton(&wh), 0);
  cr_expect_eq(wh.data.checkbutton.is_checked, 1);
  cr_expect_eq(toggle_checkbutton(&wh), 0);
  cr_expect_eq(wh.data.checkbutton.is_checked, 0);

  wh.data.checkbutton.is_enabled = 0;
  cr_expect_eq(toggle_checkbutton(&wh), 1);
  cr_expect_eq(wh.data.checkbutton.is_checked, 0);
}

Test(checkbutton, wrong_type_aborts, .signal = SIGABRT){
  windowhandle wh;
  init_wh(&wh, WH_GENERIC);
  toggle_checkbutton(&wh);
}

Test(checkbutton, render){
  windowhandle wh;
  make_cb(&wh, "hello", 20);
  checkbutton_wh_updater(&wh);
  expect_text(wh.win, "[ ]hello");

  wh.data.checkbutton.is_checked = 1;
  checkbutton_wh_updater(&wh);
  expect_text(wh.win, "[x]hello");

  wh.data.checkbutton.display_text = NULL;
  checkbutton_wh_updater(&wh);
  expect_text(wh.win, "[x]");
}

Test(checkbutton, truncates_long_text){
  windowhandle wh;
  make_cb(&wh, "abcdefghijklmnop", 10);
  checkbutton_wh_updater(&wh);
  int off = border_of(wh.win);
  expect_text(wh.win, off ? "[ ]abcde" : "[ ]abcdefg");
  /* nothing may spill onto the next row */
  chtype below = mvwinch(wh.win, off + 1, 1) & A_CHARTEXT;
  cr_expect_eq(below, off ? (ACS_HLINE & A_CHARTEXT) : (chtype)' ');
}

Test(checkbutton, default_flags){
  windowhandle wh;
  init_wh(&wh, WH_CHECKBUTTON);
  cr_expect_eq(is_wh_flag_set(&wh, NCH_ENABLE_MOUSE), 1);
  cr_expect_eq(is_wh_flag_set(&wh, NCH_SHOW_CURSOR), 0);
}
