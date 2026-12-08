#include <ncurses.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>

#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <sys/param.h>
#include "nchelper.h"
#include "nch_dll.h"

static inline void queue_wh_if_visible(windowhandle *wh);
static void expand_tab(char *dest, size_t n);
static void sanitize(int c,char *dest, size_t n);


static inline void queue_wh_if_visible(windowhandle *wh){
  if(wh->flags & NCH_IS_VISIBLE) wnoutrefresh(wh->win);
}

void
init_wh(windowhandle *wh, wh_type type){
  /*Apply general settings*/
  wh->border_type = BORDER_ON;
  wh->curs = (cursor){0, 0};
  wh->flags = NCH_DEFAULT_FLAGS;
  wh->is_focused = 0;
  wh->win = NULL;
  memset(&wh->data, 0, sizeof(generic_wh_data));

  wh->type = type;
  switch(type){
    case WH_BUFFER:
      init_buffer_wh(wh);
      break;
    case WH_SELECTION:
      init_selection_wh(wh);
      break;
    case WH_CONTAINER:
      init_container_wh(wh);
      break;
    case WH_CHECKBUTTON:
      init_checkbutton_wh(wh);
      break;
    case WH_SUBMITBUTTON:
      init_submitbutton_wh(wh);
      break;
    case WH_INPUT:
      init_input_wh(wh);
      break;
    case WH_TEXTAREA:
      init_textarea_wh(wh);
      break;
    default:
      wh->updater = generic_wh_updater;
  }
}

void
init_buffer_wh(windowhandle *wh){
  wh->updater = buffer_wh_updater;
  wh->flags = NCH_DEFAULT_BUFFER_FLAGS;
}

void
init_selection_wh(windowhandle *wh){
  wh->updater = selection_wh_updater;
  wh->flags = NCH_DEFAULT_SELECTION_FLAGS;
}

void
init_container_wh(windowhandle *wh){
  wh->updater = container_wh_updater;
  wh->flags = NCH_DEFAULT_CONTAINER_FLAGS;
}

void
init_checkbutton_wh(windowhandle *wh){
  wh->updater = checkbutton_wh_updater;
  wh->flags = NCH_DEFAULT_CHECKBUTTON_FLAGS;
  wh->data.checkbutton.is_enabled = 1;
  wh->data.checkbutton.empty_char = ' ';
  wh->data.checkbutton.filled_char = 'x';
}

void
init_submitbutton_wh(windowhandle *wh){
  wh->updater = submitbutton_wh_updater;
  wh->flags = NCH_DEFAULT_SUBMITBUTTON_FLAGS;
  wh->data.submitbutton.is_enabled = 1;
}

void
init_input_wh(windowhandle *wh){
  wh->updater = input_wh_updater;
  wh->flags = NCH_DEFAULT_INPUT_FLAGS;
  wh->data.input.default_text = "";
  wh->data.input.input = (char *)calloc(1, sizeof(char *));
  wh->curs.x = get_border_offset(wh);
}

void
init_textarea_wh(windowhandle *wh){
  wh->updater = textarea_wh_updater;
  wh->flags = NCH_DEFAULT_TEXTAREA_FLAGS;
  nch_dll *list = calloc(1, sizeof(nch_dll));
  char *row = calloc(1, 1);
  nch_dll_add(list, row);

  wh->data.textarea.contents = list;
  wh->data.textarea.rmax = 1; //Give at least 1 row to type on
}

void
wh_focus(windowhandle *wh){
  curs_set((wh->flags & NCH_SHOW_CURSOR) != 0);
  wmove(wh->win, wh->curs.y, wh->curs.x);
  wnoutrefresh(wh->win);
}

void
wh_apply_decorations(const windowhandle *wh){
  curs_set(0);
  int mx = getmaxx(wh->win);
  const int hl  = (wh->flags & NCH_HIGHTLIGHT_ACTIVE) && wh->is_focused;
  const int dim = (wh->flags & NCH_DIM_INACTIVE) && !wh->is_focused;
  wbkgdset(wh->win, ' ' | (dim ? A_DIM : A_NORMAL));

  if(wh->border_type == BORDER_ON){
    if(hl) wattron(wh->win, NCH_HL_COL); 
    box(wh->win, 0, 0);
    wattroff(wh->win, NCH_HL_COL); 
  }
  if(wh->flags & NCH_SHOW_TITLE)
    mvwprintw(wh->win, 0, (mx - strlen(wh->title))/2, "%s", wh->title);
}

WINDOW *
create_window(int y, int x, int my, int mx){
  WINDOW *win = newwin(my,mx,y,x);
  box(win,0,0);
  wrefresh(win);
  return win;
}


void 
generic_wh_updater(windowhandle *wh){
  werase(wh->win);
  wh_apply_decorations(wh);

}

void
update_wh_group(windowhandle *group, size_t n){
  for(size_t i = 0; i < n; i++){
    group[i].updater(&group[i]);
  }
}

int
toggle_checkbutton(windowhandle *wh){
  // I should add more of these but 
  //honestly I'm too lazy to go back 
  //and assert these for all my updaters
  //
  //fuck okay fine I'll do it
  assert(is_wh_type(wh, WH_CHECKBUTTON) == 1); 
  if(!(wh->data.checkbutton.is_enabled)){
    return 1;
  }
  wh->data.checkbutton.is_checked = (wh->data.checkbutton.is_checked) != 0 ? 0 : 1;
  return 0;
}

char *
wh_selction_select(windowhandle *wh){
  assert(is_wh_type(wh, WH_SELECTION) == 1); 
  char **data = wh->data.selection.entries;
  return wh->data.selection.entries[wh->data.selection.selection];
}


static void
sanitize(int c, char *dest, size_t n){

  switch(c){
    case KEY_TAB:
      expand_tab(dest, n);
      break;
    default:
      dest[0] = c;
  }
}

static void 
expand_tab(char *dest, size_t n){
  int i = 0;
  while(i < TABSIZE && i < n){
    dest[i] = ' ';
    i++;
  }
}

int
delete_to_input_wh(windowhandle *wh){
  assert(is_wh_type(wh, WH_INPUT));
  char *input = wh->data.input.input;
  size_t length = input != NULL ? strlen(input) : 0;
  if(length == 0) return 0;

  int col = wh->curs.x + wh->data.input.cin - get_border_offset(wh);
  if (col <= 0) return 0;

  size_t pos = MIN(col, length); //inline position
  str_del_inline(input, length, pos);

  return 1;
}

void
str_del_inline(char *s, const size_t len, const size_t pos){
  memmove(s + pos - 1, s + pos, len - pos + 1);
}

char *
str_insert(char *dest, const size_t dlen, const size_t pos, const char *src){
  size_t add = strlen(src);
  char *r = (char *)realloc(dest, sizeof(char) * (1 + add + dlen));
  if(r == NULL){
    endwin();
    perror("realloc");
    exit(EXIT_FAILURE);
  }
  if(dest == NULL) r[0] = 0;
  memmove(r + pos + add, r + pos,  dlen - pos + 1);
  memcpy(r + pos, src, add);
  return r;
}

int
write_to_input_wh(windowhandle *wh, int ch){
  assert(is_wh_type(wh, WH_INPUT));
  assert(ch != KEY_ENTER); //<Not the job of this function

  char *input = wh->data.input.input;
  size_t length = input != NULL ? strlen(input) : 0;

  char buf[INPUT_MAX] = {0};
  sanitize(ch, buf, INPUT_MAX);

  size_t add = strlen(buf);
  int col = wh->curs.x + wh->data.input.cin - get_border_offset(wh);
  size_t pos = MIN(MAX(col, 0), length);
  wh->data.input.input =str_insert(input, length, pos, buf);
  return add;
}


void
input_wh_updater(windowhandle *wh){
  assert(is_wh_type(wh, WH_INPUT) == 1);
  generic_wh_updater(wh);

  input_wh_data *d = (input_wh_data *)&wh->data;

  int my, mx;
  getmaxyx(wh->win,my, mx);
  int border_offset = get_border_offset(wh);

  //This shit is not allowed to be verically scrollable
  assert(is_wh_flag_set(wh, NCH_SCROLLABLE) == 0);

  const int width  = mx - (border_offset*2);
  int rin = 0;
  const char *line = (d->input != NULL && (strcmp(d->input,"") != 0)) ? d->input : d->default_text;
  int len = strlen(line);
  if(line == d->default_text){
    d->cin = 0;
    wh->curs.x = border_offset;
  }else{
    int idx = wh->curs.x - border_offset + d->cin;
    idx = MAX(0, MIN(idx, len));
    int max_cin = MAX(0, len - width + 1);
    int cin = MIN((int)d->cin, max_cin);
    cin = MIN(cin, idx);
    d->cin = cin;
    wh->curs.x = border_offset + idx - cin;
  }


  binding_info_t binfo = {
    .flags = wh->flags,
    .border_offset = border_offset,
    .my = my,
    .mx = mx,
    .rmax = 1,
    .cmax = len + 1,
    .rin = &rin,
    .cin = &d->cin,
    .curs = &wh->curs
  };

  bind_wh_cursor(&binfo);
  if(line == d->default_text)
    wattron(wh->win, A_DIM);
  int start = MIN((int)d->cin, (int)strlen(line));
  mvwprintw(wh->win, border_offset, border_offset, "%.*s", width, line + start);
  wattroff(wh->win, A_DIM);

  wmove(wh->win, wh->curs.y, wh->curs.x);
  queue_wh_if_visible(wh);
}

void
submitbutton_wh_updater(windowhandle *wh){
  assert(is_wh_type(wh, WH_SUBMITBUTTON) == 1);
  generic_wh_updater(wh);

  submitbutton_wh_data *d = (submitbutton_wh_data *)&wh->data;

  int mx = getmaxx(wh->win);
  int border_offset = get_border_offset(wh);

  if(d->is_enabled)wattroff(wh->win, A_DIM);
  else wattron(wh->win, A_DIM);
  //TODO generalize ^this maybe with flag? and but it into apply decorations

  const int width  = mx - (border_offset*2);
  const char *display_text = d->display_text != NULL ? d->display_text : "";
  //Note to self I should probably get into the habit of marking things that
  //can be const as const
  
  mvwprintw(wh->win, border_offset, border_offset, "%.*s", width, display_text);

  wmove(wh->win, wh->curs.y, wh->curs.x);
  queue_wh_if_visible(wh);
}

int
delete_to_textarea_wh(windowhandle *wh){
  assert(is_wh_type(wh, WH_TEXTAREA));
  textarea_wh_data *d = (textarea_wh_data *)&wh->data;

  nch_dll *contents = d->contents;
  if(contents->size == 0) return NOOP;

  int r = wh->curs.y + d->rin - get_border_offset(wh);
  assert(r >= 0 && (size_t)r < contents->size);
  nch_node_t *node = nch_node_at(contents, r);
  size_t length = strlen(node->data);

  int col = wh->curs.x + d->cin - get_border_offset(wh);
  if(col <= 0){
    if(r == 0) return NOOP;
    /* join this row onto the one above, then remove it */
    nch_node_t *prev = node->p;
    size_t plen = strlen(prev->data);
    prev->data = str_insert(prev->data, plen, plen, node->data);
    free(nch_dll_remove_at(contents, r)); /* returns the string */
    d->rmax = contents->size;
    return ROW_DEC;
  }
  if(length == 0) return NOOP;

  size_t pos = MIN((size_t)col, length);
  str_del_inline(node->data, length, pos);
  return COL_DEC;
}

int
write_to_textarea_wh(windowhandle *wh, int ch){
  assert(is_wh_type(wh, WH_TEXTAREA));
  textarea_wh_data *d = (textarea_wh_data *)&wh->data;
  nch_dll *contents = d->contents;

  if(contents->size == 0){
    char *empty = calloc(1, 1);
    if(empty == NULL){
      endwin();
      perror("calloc");
      exit(EXIT_FAILURE);
    }
    nch_dll_add(contents, empty);
    d->rmax = contents->size;
  }

  int r = wh->curs.y + d->rin - get_border_offset(wh);
  assert(r >= 0 && (size_t)r < contents->size);
  nch_node_t *node = nch_node_at(contents, r);
  size_t length = strlen(node->data);
  int col = wh->curs.x + d->cin - get_border_offset(wh);
  size_t pos = MIN((size_t)MAX(col, 0), length);

  if(ch == KEY_ENTER || ch == '\n'){
    char *text = node->data;
    char *tail = malloc(length - pos + 1);
    if(tail == NULL){
      endwin();
      perror("malloc");
      exit(EXIT_FAILURE);
    }
    memcpy(tail, text + pos, length - pos + 1);
    text[pos] = '\0';
    nch_dll_insert(contents, tail, r + 1);
    d->rmax = contents->size;
    return ROW_INC;
  }

  char buf[INPUT_MAX] = {0};
  sanitize(ch, buf, INPUT_MAX);
  node->data = str_insert(node->data, length, pos, buf);
  return strlen(buf);
}

void
textarea_wh_updater(windowhandle *wh){
  assert(is_wh_type(wh, WH_TEXTAREA) == 1);
  generic_wh_updater(wh);

  textarea_wh_data *d = (textarea_wh_data *)&wh->data;

  int my, mx;
  getmaxyx(wh->win, my, mx);
  int border_offset = get_border_offset(wh);
  int width  = mx - (border_offset*2);
  int height = my - (border_offset*2);
  int rows = (int)d->contents->size;
  d->rmax = rows;

  //Find line
  int yidx = wh->curs.y - border_offset + d->rin;
  yidx = MAX(0, MIN(yidx, rows - 1));
  int max_rin = MAX(0, rows - height);
  int rin = MIN((int)d->rin, max_rin);
  rin = MIN(rin, yidx);
  d->rin = rin;
  wh->curs.y = border_offset + yidx - rin;

  const char *line = "";
  if(rows > 0)
    line = nch_node_at(d->contents, yidx)->data;
  int len = strlen(line);

  //Find inline location
  int idx = wh->curs.x - border_offset + d->cin;
  idx = MAX(0, MIN(idx, len));
  int max_cin = MAX(0, len - width + 1);
  int cin = MIN((int)d->cin, max_cin);
  cin = MIN(cin, idx);
  d->cin = cin;
  wh->curs.x = border_offset + idx - cin;

  binding_info_t binfo = {
    .flags = wh->flags,
    .border_offset = border_offset,
    .my = my,
    .mx = mx,
    .rmax = rows,
    .cmax = len + 1,
    .rin = &d->rin,
    .cin = &d->cin,
    .curs = &wh->curs
  };
  bind_wh_cursor(&binfo);

  //Print each visible row
  nch_node_t *node = d->rin < rows ? nch_node_at(d->contents, d->rin) : NULL;
  for(int row = 0; row < height && node != NULL; row++, node = node->n){
    const char *text = node->data;
    if(strlen(text) < (size_t)d->cin)
      continue;
    text += d->cin;
    for(int col = 0; col < width && text[col] != '\0' && text[col] != '\n'; col++)
      mvwaddch(wh->win, row + border_offset, col + border_offset,
               (unsigned char)text[col]);
  }

  wmove(wh->win, wh->curs.y, wh->curs.x);
  queue_wh_if_visible(wh);
}

void
checkbutton_wh_updater(windowhandle *wh){
  assert(is_wh_type(wh, WH_CHECKBUTTON) == 1);
  generic_wh_updater(wh);

  static const char *const button = "[ ]";
  checkbutton_wh_data *d = (checkbutton_wh_data *)&wh->data;

  int mx = getmaxx(wh->win);
  int border_offset = get_border_offset(wh);

  if(d->is_enabled)wattroff(wh->win, A_DIM);
  else wattron(wh->win, A_DIM);
  //TODO generalize ^this maybe with flag? and but it into apply decorations


  const int width  = mx - (border_offset*2);
  const int butt_hole_idx = strchr(button, ' ') - button; // <Haha  funniest name
  const char fill = d->is_checked == 0 ? d->empty_char : d->filled_char;
  const char *display_text = d->display_text != NULL ? d->display_text : "";
  const int text_width = width > strlen(button) ? width - strlen(button) : 0;
  //Note to self I should probably get into the habit of marking things that
  //can be const as const

  mvwprintw(wh->win, border_offset, border_offset, button);
  mvwprintw(wh->win, border_offset, strlen(button) + border_offset, "%.*s", text_width, display_text);
  mvwprintw(wh->win, border_offset, border_offset + butt_hole_idx, "%c", fill);

  wmove(wh->win, wh->curs.y, wh->curs.x);
  queue_wh_if_visible(wh);
}

void
container_wh_updater(windowhandle *wh){
  assert(is_wh_type(wh, WH_CONTAINER) == 1);
  container_wh_data *d = (container_wh_data *)&wh->data;

  generic_wh_updater(wh);

  //Refresh container?
  if(wh->flags & NCH_IS_VISIBLE) wnoutrefresh(wh->win);

  windowhandle *active = &d->children[d->active_child];
  for(int i = 0; i < d->children_count; i++){
    d->children[i].is_focused = wh->is_focused && i == d->active_child;
  }

  //Pass cursor info to child to let them handle it
  active->curs = wh->curs;
  update_wh_group(d->children, d->children_count);

  //Where does the child want its cursor
  wh->curs = active->curs;

  //Refresh active child?
  if(active->flags & NCH_IS_VISIBLE){
    wmove(active->win, active->curs.y, active->curs.x);
  }
  queue_wh_if_visible(active);
}


int
bind_wh_cursor(binding_info_t *info){

  const cursor curs_cpy = *info->curs; 
  const int rin_cpy = *info->rin;
  const int cin_cpy = *info->cin;

  const int width = info->mx - (info->border_offset *2);
  const int height = info->my - (info->border_offset *2);
  const int bottom = info->border_offset + MAX(MIN(height, info->rmax), 1) - 1;
  const int right = info->border_offset + width - 1;

  //Vertical axis
  if(info->curs->y < info->border_offset){
    info->curs->y = info->border_offset;
    if(info->flags & NCH_SCROLLABLE){
      if(*info->rin > 0)
        (*info->rin)--;
      else if((info->flags & NCH_SELECTION_WRAP) != 0){
        (*info->rin) = MAX(info->rmax - height, 0);
        info->curs->y = bottom;
      }
    }
  } else if(info->curs->y > bottom){
    info->curs->y = bottom;
    if(info->flags & NCH_SCROLLABLE){
      if((*info->rin) + height < info->rmax)
        (*info->rin)++;
      else if((info->flags & NCH_SELECTION_WRAP) != 0){
        *info->rin = 0;
        info->curs->y = info->border_offset;
      }
    }
  }

  //Horizontal Axis
  if(info->curs->x < info->border_offset){
    if(info->flags & NCH_XSCROLLABLE)
      if((*info->cin) > 0)
        (*info->cin)--;
    info->curs->x = info->border_offset;
  } else if(info->curs->x > right){
    if(info->flags & NCH_XSCROLLABLE)
      if((*info->cin) + width < info->cmax)
        (*info->cin)++;
    info->curs->x = right;
  }
  return curs_cpy.y != info->curs->y || curs_cpy.x != info->curs->x
      || rin_cpy != *info->rin || cin_cpy != *info->cin;
}



void 
selection_wh_updater(windowhandle *wh){
  assert(is_wh_type(wh, WH_SELECTION) == 1);
  generic_wh_updater(wh);

  selection_wh_data *d = (selection_wh_data *)&wh->data;

  int my, mx;
  getmaxyx(wh->win,my, mx);
  int border_offset = get_border_offset(wh);

  int width  = mx - (border_offset*2);
  int height = my - (border_offset*2);

  binding_info_t binfo = {
    .flags = wh->flags,
    .border_offset = border_offset,
    .my = my,
    .mx = mx,
    .rmax = d->entries_count,
    .cmax = d->cmax,
    .rin = &d->rin,
    .cin = &d->cin,
    .curs = &wh->curs
  };
  bind_wh_cursor(&binfo);
  //Update selection
  d->selection = d->rin + wh->curs.y - border_offset;

  //Print each row in the selection list
  for(int row = 0; row < height && d->rin + row < d->entries_count; row++){
    int i = d->rin + row;
    const char *line = d->entries[i];
    int start = MIN((int)d->cin, (int)strlen(line));
    if(d->selection == i) wattron(wh->win, A_REVERSE);
    mvwprintw(wh->win, row + border_offset, border_offset, "%-*.*s", width, width, line + start);
    wattroff(wh->win, A_REVERSE);
  }

  wmove(wh->win, wh->curs.y, wh->curs.x);
  queue_wh_if_visible(wh);
}

void
buffer_wh_updater(windowhandle *wh){
  assert(is_wh_type(wh, WH_BUFFER) == 1);
  generic_wh_updater(wh);

  buffer_wh_data *d = (buffer_wh_data *)&wh->data;

  int my, mx;
  getmaxyx(wh->win,my, mx);
  int border_offset = get_border_offset(wh);

  int width  = mx - (border_offset*2);
  int height = my - (border_offset*2);

  binding_info_t binfo = {
    .flags = wh->flags,
    .border_offset = border_offset,
    .my = my,
    .mx = mx,
    .rmax = d->rmax,
    .cmax = d->cmax,
    .rin = &d->rin,
    .cin = &d->cin,
    .curs = &wh->curs
  };
  bind_wh_cursor(&binfo);

  //Print each row in the buffer
  for(int row = 0; row < height && d->rin + row < d->rmax; row++){
    if(strlen(d->contents[d->rin + row]) < d->cin)
      continue;
    for(int col = 0; col < width; col++){
      int c = d->contents[d->rin + row][d->cin + col];
      if( c == '\0' || c == '\n')
        break;
      mvwaddch(wh->win, row + border_offset, col + border_offset, c);
    }
  }

  wmove(wh->win, wh->curs.y, wh->curs.x);
  queue_wh_if_visible(wh);
}

void //I gotta figure out what to do with this maybe just delete atp 
fast_scrollable_wh_updater(windowhandle *wh){

  buffer_wh_data *d = (buffer_wh_data *)&wh->data;
  werase(wh->win);
  int my, mx;
  getmaxyx(wh->win,my, mx);
  int border_offset = get_border_offset(wh);
  wh_apply_decorations(wh);

  int width  = mx - (border_offset*2);
  int height = my - (border_offset*2);
  int right = border_offset + width - 1;
  int bottom = border_offset + height - 1;
  //Keep cursor in bounds
  if(wh->curs.y < border_offset) {
    if(d->rin > 0){
      d->rin--;
    }
    wh->curs.y = border_offset;
  } else if(wh->curs.y > bottom){
    if(d->rin + height < d->rmax){
      d->rin++;
    }
    wh->curs.y = bottom;
  }

  if(wh->curs.x < border_offset){
    if(d->cin > 0){
      d->cin--;
    }
    wh->curs.x = border_offset;
  } else if(wh->curs.x > right){
    if(d->cin + width < d->cmax){
      d->cin++;
    }
    wh->curs.x = right;
  }

  for(int row = 0; row < height && d->rin + row < d->rmax; row++){
    const char *line = d->contents[d->rin + row];
    int n = (int)strcspn(line, "\n") - (int)d->cin;
    if(n <= 0)
        continue;
    if(n > width)
        n = width;
    mvwprintw(wh->win, row + border_offset, border_offset, "%.*s", n, line + d->cin);
  }

  wmove(wh->win, wh->curs.y, wh->curs.x);
  queue_wh_if_visible(wh);
}


int
find_mouse_event_window(windowhandle *handles, const size_t n, mouse_event ev){
  for(size_t i = 0;i < n; i++){
    windowhandle *wh = &handles[i];
    if(!(wh->flags & NCH_ENABLE_MOUSE) || !(wenclose(wh->win, ev.y, ev.x)))
      continue;

    if(wh->type == WH_CONTAINER){
      windowhandle *children = wh->data.container.children;
      int child_count = wh->data.container.children_count;
      int rc = find_mouse_event_window(children, child_count, ev);
      if(rc != -1)
        wh->data.container.active_child = rc;
    }
    return i;
  }
  return -1;
}


void
snap_cursor_to_click(windowhandle *wh, mouse_event ev){
  if(!(wh->flags & NCH_ENABLE_MOUSE)){
    return;
  }

  if(is_wh_type(wh, WH_CONTAINER)){
    container_wh_data *d = &wh->data.container;
    if(d->active_child < d->children_count){
      windowhandle *child = &d->children[d->active_child];
      if((child->flags & NCH_ENABLE_MOUSE) &&
          wenclose(child->win, ev.y, ev.x)){
        snap_cursor_to_click(child, ev);  
        wh->curs = child->curs;          
        return;
      }
    }
  }
  if(!wmouse_trafo(wh->win, &ev.y, &ev.x, false)) return;
  wh->curs.y = ev.y;
  wh->curs.x = ev.x;
}

void
scroll_wh(windowhandle *wh, int dy){
  if(is_wh_type(wh, WH_CONTAINER)){
    scroll_wh(&wh->data.container.children[wh->data.container.active_child], dy);
    return;
  }
  if(!(wh->flags & NCH_SCROLLABLE)) return;

  if(wh->flags & NCH_REVERSE_SCROLL) dy *= -1;

  int32_t *rin;
  int count;
  switch(wh->type){
    case WH_BUFFER:
      rin = &wh->data.buffer.rin;
      count = wh->data.buffer.rmax;
      break;
    case WH_SELECTION:
      rin = &wh->data.selection.rin;
      count = (int)wh->data.selection.entries_count;
      break;
    case WH_TEXTAREA: 
      rin = &wh->data.buffer.rin;
      count = wh->data.textarea.contents->size;
      break;
    default:
      assert(false && "Attempted to scroll on a non-scrollable item");
      return;
  }

  int height = getmaxy(wh->win) - 2 * get_border_offset(wh);
  int max = MAX(count - height, 0);
  *rin = MAX(0, MIN(*rin + dy, max));
}

windowhandle *
get_focused_leaf(windowhandle *wh){
  while(is_wh_type(wh, WH_CONTAINER))
    wh = &wh->data.container.children[wh->data.container.active_child];
  return wh;
}
void
for_each(void *items, size_t size, size_t n, void (*operation)(void *item)){
  for(size_t i = 0; i < n; i++){
    operation(items+(i * size));
  }
}

void
delete_wh(windowhandle *wh){
  switch(wh->type){
    case WH_BUFFER:
      delete_buffer_wh(wh);
      break;
    case WH_SELECTION:
      delete_selection_wh(wh);
      break;
    case WH_CONTAINER:
      delete_container_wh(wh);
      break;
    case WH_CHECKBUTTON:
      delete_checkbutton_wh(wh);
      break;
    case WH_SUBMITBUTTON:
      delete_submitbutton_wh(wh);
      break;
    case WH_INPUT:
      delete_input_wh(wh);
      break;
    case WH_TEXTAREA:
      delete_textarea_wh(wh);
      break;
    default:;
  }
  delwin(wh->win);
  memset(wh, 0 , sizeof(*wh));
}

void
delete_buffer_wh(windowhandle *wh){
  ;
}
void delete_selection_wh(windowhandle *wh){
  ;
}
static void __delete_wh(void *w){
  delete_wh(w);
}
void delete_container_wh(windowhandle *wh){
  for_each(wh->data.container.children, sizeof(windowhandle),
      wh->data.container.children_count,
      __delete_wh);
}
void delete_checkbutton_wh(windowhandle *wh){
  ;
}
void delete_submitbutton_wh(windowhandle *wh){
 ;
}
void delete_input_wh(windowhandle *wh){
  free(wh->data.input.input);
}
void delete_textarea_wh(windowhandle *wh){
  nch_free_dll(wh->data.textarea.contents, free);
}
