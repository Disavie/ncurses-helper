#include <criterion/criterion.h>
#include <criterion/internal/assert.h>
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
