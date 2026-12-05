#include <ncurses.h>
#include <stdint.h>
#include <unistd.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include "nchelper.h"

WINDOW *
create_window(int y, int x, int my, int mx){
  WINDOW *win = newwin(my,mx,y,x);
  box(win,0,0);
  wrefresh(win);
  return win;
}


void generic_wh_updater(windowhandle *wh){
  int my, mx;
  getmaxyx(wh->win,my, mx);
  //Keep cursor in bounds
  if(wh->curs.y < 1) wh->curs.y = 1;
  else if(wh->curs.y > my - 2) wh->curs.y = my -2 ;
  if(wh->curs.x < 1) wh->curs.x = 1;
  else if(wh->curs.x > mx - 2) wh->curs.x = mx -2 ;

  wmove(wh->win, wh->curs.y, wh->curs.x);
  wrefresh(wh->win);
}

void
scrollable_wh_updater(windowhandle *wh){

  scrollable_wh_data *d = (scrollable_wh_data *)&wh->data;
  werase(wh->win);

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

  int my, mx;
  getmaxyx(wh->win,my, mx);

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
  wrefresh(wh->win);
}

/*
void
fast_scrollable_wh_updater(windowhandle *wh){
  scrollable_wh_data *d = (scrollable_wh_data *)&wh->data;

  werase(wh->win);
  box(wh->win, 0, 0);
  int cy, cx;
  getyx(wh->win, cy, cx);

  int my, mx;
  getmaxyx(wh->win,my, mx);
  //Keep cursor in bounds
  if(cy < 1) {
    if(d->rin > 0){
      d->rin--;
      d->rout--;
    }
    cy = 1;
  } else if(cy > my - 2){
    if(d->rout < d->rmax){
      d->rin++;
      d->rout++;
    }
    cy = my -2 ;
  }
  if(cx < 1){
    if(d->cin > 0){
      d->cin--;
      d->cout--;
    }
    cx = 1;
  } else if(cx > mx - 2){
    if(d->cout < d->cmax){
      d->cin++;
      d->cout++;
    }
    cx = mx -2 ;
  }
  
  for(int row = 0; row < my - 2; row++){
    char *line = d->contents[d->rin + row];
    size_t len = strcspn(line, "\n");
    if(len <= d->cin)
        continue;
    int n = len - d->cin;
    if(n > mx - 2)
        n = mx - 2;
    mvwprintw(wh->win, row + 1, 1, "%.*s", n, line + d->cin);
  }
  wmove(wh->win, cy, cx);
  wrefresh(wh->win);
}
*/
