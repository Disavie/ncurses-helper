#include <ncurses.h>
#include <stdint.h>
#include <unistd.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include "nchelper.h"

void
wh_apply_decorations(windowhandle *wh){
  int my, mx;
  getmaxyx(wh->win,my, mx);
  if(wh->flags & NCH_SHOW_TITLE)
    mvwprintw(wh->win, 0, (mx - strlen(wh->title))/2, "%s", wh->title);
  if(wh->flags & NCH_DRAW_BORDER)
    box(wh->win, 0, 0);
}

WINDOW *
create_window(int y, int x, int my, int mx){
  WINDOW *win = newwin(my,mx,y,x);
  box(win,0,0);
  wrefresh(win);
  return win;
}


void generic_wh_updater(windowhandle *wh){
  werase(wh->win);
  int my, mx;
  getmaxyx(wh->win,my, mx);


  int border_offset = 0;
  switch(wh->border_type){
    case BORDER_OFF:
      break;
    case BORDER_ON:
      box(wh->win, 0, 0);
    case BORDER_TRANSPARENT:
      border_offset = 1;
      break;
  }
  wh_apply_decorations(wh);

  int width  = mx - (border_offset*2);
  int height = my - (border_offset*2);
  int right = border_offset + width - 1;
  int bottom = border_offset + height - 1;
  //Keep cursor in bounds
  if(wh->curs.y < border_offset) wh->curs.y = border_offset;
  else if(wh->curs.y > bottom) wh->curs.y = bottom ;
  if(wh->curs.x < border_offset) wh->curs.x = border_offset;
  else if(wh->curs.x > right) wh->curs.x = right;

  wmove(wh->win, wh->curs.y, wh->curs.x);
  wnoutrefresh(wh->win);
}

void
scrollable_wh_updater(windowhandle *wh){

  scrollable_wh_data *d = (scrollable_wh_data *)&wh->data;
  werase(wh->win);

  int my, mx;
  getmaxyx(wh->win,my, mx);

  int border_offset = 0;
  switch(wh->border_type){
    case BORDER_OFF:
      break;
    case BORDER_ON:
      box(wh->win, 0, 0);
    case BORDER_TRANSPARENT:
      border_offset = 1;
      break;
  }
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
  wnoutrefresh(wh->win);
}

void
fast_scrollable_wh_updater(windowhandle *wh){

  scrollable_wh_data *d = (scrollable_wh_data *)&wh->data;
  werase(wh->win);
  int my, mx;
  getmaxyx(wh->win,my, mx);
  int border_offset = 0;
  switch(wh->border_type){
    case BORDER_OFF:
      break;
    case BORDER_ON:
      box(wh->win, 0, 0);
    case BORDER_TRANSPARENT:
      border_offset = 1;
      break;
  }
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
    int n = strlen(line) - (int)d->cin;
    if(n <= 0)
        continue;
    if(n > width)
        n = width;
    mvwprintw(wh->win, row + border_offset, border_offset, "%.*s", n, line + d->cin);
  }

  wmove(wh->win, wh->curs.y, wh->curs.x);
  wnoutrefresh(wh->win);
}
