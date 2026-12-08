#include <criterion/criterion.h>
#include <stdio.h>
#include <stdlib.h>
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

TestSuite(library, .init = setup, .fini = teardown);

static void
type_str(windowhandle *wh, const char *s){
  for(; *s != '\0'; s++)
    wh->curs.x += write_to_input_wh(wh, (unsigned char)*s);
}

static void make_input(windowhandle *wh, int cols){
  init_wh(wh, WH_INPUT);
  wh->win = newwin(3, cols, 0, 0);
  cr_assert_not_null(wh->win);
}

/* text inside the border, trailing blanks removed */
static void expect_inside(windowhandle *wh, const char *expected){
  char got[128];
  int n = getmaxx(wh->win) - 2;
  for(int x = 0; x < n; x++)
    got[x] = (char)(mvwinch(wh->win, 1, x + 1) & A_CHARTEXT);
  while(n > 0 && got[n-1] == ' ') n--;
  got[n] = '\0';
  cr_expect_str_eq(got, expected);
}


/* Put the cursor after the last character, scrolling if needed.
   width = number of visible columns. */
static void
cursor_to_end(windowhandle *wh, int width){
  int len = (int)strlen(wh->data.input.input);
  int cin = len >= width ? len - width + 1 : 0;
  wh->data.input.cin = cin;
  wh->curs.x = get_border_offset(wh) + len - cin;
}

/* Delete once, then move the cursor (or scroll) back, as a caller would. */
static int
backspace(windowhandle *wh){
  int rc = delete_to_input_wh(wh);
  for(int i = 0; i < rc; i++){
    if(wh->curs.x > get_border_offset(wh))
      wh->curs.x--;
    else if(wh->data.input.cin > 0)
      wh->data.input.cin--;
  }
  return rc;
}

Test(library, input_write_and_delete){
  windowhandle wh;
  init_wh(&wh, WH_INPUT);

  cr_expect_eq(backspace(&wh), 0); /* delete on empty is a no-op */
  cr_expect_str_eq(wh.data.input.input, "");

  type_str(&wh, "abcdefghijklmnopqrstuvwxyz0123456789"); /* past 24 */
  cr_expect_str_eq(wh.data.input.input, "abcdefghijklmnopqrstuvwxyz0123456789");

  cursor_to_end(&wh, 1000); /* wide enough that nothing scrolls */
  cr_expect_eq(backspace(&wh), 1);
  cr_expect_str_eq(wh.data.input.input, "abcdefghijklmnopqrstuvwxyz012345678");

  free(wh.data.input.input);
}

Test(library, input_tab_expands){
  windowhandle wh;
  init_wh(&wh, WH_INPUT);
  type_str(&wh, "a\tb");

  cr_assert_eq(strlen(wh.data.input.input), (size_t)TABSIZE + 2);
  cr_expect_eq(wh.data.input.input[0], 'a');
  cr_expect_eq(strspn(wh.data.input.input + 1, " "), (size_t)TABSIZE);
  cr_expect_eq(wh.data.input.input[TABSIZE + 1], 'b');

  free(wh.data.input.input);
}

Test(library, input_visible_again_after_deleting){
  windowhandle wh;
  make_input(&wh, 10); /* 8 columns inside */
  type_str(&wh, "abcdefghijklmnop");

  cursor_to_end(&wh, 8);
  input_wh_updater(&wh);

  for(int i = 0; i < 14; i++)
    cr_expect_eq(backspace(&wh), 1);
  cr_expect_str_eq(wh.data.input.input, "ab");

  input_wh_updater(&wh);
  expect_inside(&wh, "ab");

  free(wh.data.input.input);
}



Test(library, cursor_is_clamped_and_scrolls){
  int32_t rin = 0, cin = 0;
  cursor curs = {99, 0};
  binding_info_t info = {
    .flags = NCH_SCROLLABLE, .border_offset = 1, .my = 5, .mx = 10,
    .rmax = 10, .cmax = 5, .rin = &rin, .cin = &cin, .curs = &curs
  };
  bind_wh_cursor(&info);
  cr_expect_eq(curs.y, 3);
  cr_expect_eq(curs.x, 1);
  cr_expect_eq(rin, 1);
}

Test(library, bind_cursor_reports_changes){
  int32_t rin = 0, cin = 0;
  cursor curs = {99, 99};
  binding_info_t info = {
    .border_offset = 1, .my = 5, .mx = 10,
    .rmax = 10, .cmax = 5, .rin = &rin, .cin = &cin, .curs = &curs
  };
  cr_expect_neq(bind_wh_cursor(&info), 0);
}

Test(library, scroll_is_clamped){
  windowhandle wh;
  init_wh(&wh, WH_SELECTION);
  wh.flags = NCH_SCROLLABLE;
  wh.win = newwin(5, 10, 0, 0); /* 3 rows inside */
  wh.data.selection.entries_count = 10;

  scroll_wh(&wh, -5);
  cr_expect_eq(wh.data.selection.rin, 0);
  scroll_wh(&wh, 100);
  cr_expect_eq(wh.data.selection.rin, 7);
}

Test(library, mouse_finds_nested_leaf){
  windowhandle root, inner, kids[2], mid[1];
  init_wh(&kids[0], WH_CHECKBUTTON);
  init_wh(&kids[1], WH_CHECKBUTTON);
  kids[0].win = newwin(3, 20, 2, 2);
  kids[1].win = newwin(3, 20, 5, 2);

  init_wh(&inner, WH_CONTAINER);
  inner.win = newwin(10, 30, 1, 1);
  inner.data.container = (container_wh_data){.children = kids, .children_count = 2};
  mid[0] = inner;

  init_wh(&root, WH_CONTAINER);
  root.win = newwin(20, 60, 0, 0);
  root.data.container = (container_wh_data){.children = mid, .children_count = 1};

  mouse_event ev = {.y = 6, .x = 4};
  cr_expect_eq(find_mouse_event_window(&root, 1, ev), 0);
  cr_expect_eq(get_focused_leaf(&root), &kids[1]);

  ev = (mouse_event){.y = 23, .x = 79};
  cr_expect_eq(find_mouse_event_window(&root, 1, ev), -1);
}

static void expect_zeroed(const windowhandle *wh){
  const unsigned char *p = (const unsigned char *)wh;
  for(size_t i = 0; i < sizeof(*wh); i++)
    cr_assert_eq(p[i], 0, "byte %zu not cleared", i);
}


static void fill_textarea(windowhandle *wh){
  memset(wh, 0, sizeof(*wh));
  wh->type = WH_TEXTAREA;
  wh->data.textarea.rmax = 3;
  wh->data.textarea.contents = calloc(3, sizeof(*wh->data.textarea.contents));
  cr_assert_not_null(wh->data.textarea.contents);

  wh->data.textarea.contents[0] = malloc(sizeof("one"));
  cr_assert_not_null(wh->data.textarea.contents[0]);
  strcpy(wh->data.textarea.contents[0], "one");

  wh->data.textarea.contents[2] = malloc(sizeof("three"));
  cr_assert_not_null(wh->data.textarea.contents[2]);
  strcpy(wh->data.textarea.contents[2], "three");
  /* row 1 stays NULL */
}

Test(library, delete_simple_types_clears_handle){
  const int types[] = {WH_BUFFER, WH_SELECTION, WH_CHECKBUTTON, WH_SUBMITBUTTON};
  for(size_t i = 0; i < sizeof(types)/sizeof(types[0]); i++){
    windowhandle wh;
    init_wh(&wh, types[i]);
    wh.win = newwin(3, 10, 0, 0);
    delete_wh(&wh);
    expect_zeroed(&wh);
  }
}

Test(library, delete_input){
  windowhandle wh;
  make_input(&wh, 10);
  wh.curs.x = get_border_offset(&wh);
  type_str(&wh, "hello");
  delete_wh(&wh);
  expect_zeroed(&wh);
}

Test(library, delete_input_never_typed){
  windowhandle wh;
  init_wh(&wh, WH_INPUT); /* no window either */
  delete_wh(&wh);
  expect_zeroed(&wh);
}

Test(library, delete_textarea){
  windowhandle wh;
  fill_textarea(&wh);
  wh.win = newwin(5, 10, 0, 0);
  delete_wh(&wh);
  expect_zeroed(&wh);
}

Test(library, delete_nested_container){
  windowhandle root, kids[2], leaf[1];

  make_input(&leaf[0], 10);
  init_wh(&kids[0], WH_CONTAINER);
  kids[0].data.container = (container_wh_data){.children = leaf, .children_count = 1};
  fill_textarea(&kids[1]);

  init_wh(&root, WH_CONTAINER);
  root.data.container = (container_wh_data){.children = kids, .children_count = 2};

  delete_wh(&root);

  expect_zeroed(&root);
  expect_zeroed(&kids[0]);
  expect_zeroed(&kids[1]);
  expect_zeroed(&leaf[0]);
}

Test(library, delete_empty_container){
  windowhandle wh;
  init_wh(&wh, WH_CONTAINER);
  wh.data.container = (container_wh_data){.children = NULL, .children_count = 0};
  delete_wh(&wh);
  expect_zeroed(&wh);
}
