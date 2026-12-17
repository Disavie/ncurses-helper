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


Test(nch, create_window_geometry_and_border){
  int a = CTRL_('c');
  printf("%x\n\n", a);
  cr_expect_eq(CTRL_C, CTRL_('c'));
}

