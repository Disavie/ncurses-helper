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
static Cursor curs;


void generic_wh_updater(windowhandle *wh){
  int my, mx;
  getmaxyx(wh->win,my, mx);

  //Keep cursor in bounds
  if(curs.y < 1) curs.y = 1;
  else if(curs.y > my - 2) curs.y = my -2 ;
  if(curs.x < 1) curs.x = 1;
  else if(curs.x > mx - 2) curs.x = mx -2 ;

  wmove(wh->win, curs.y, curs.x);
  wrefresh(wh->win);
}

void
scrollable_wh_updater(windowhandle *wh){

  scrollable_wh_data *d = (scrollable_wh_data *)&wh->data;
  werase(wh->win);
  box(wh->win, 0, 0);

  int my, mx;
  getmaxyx(wh->win,my, mx);
  //Keep cursor in bounds
  if(curs.y < 1) {
    if(d->rin > 0){
      d->rin--;
      d->rout--;
    }
    curs.y = 1;
  } else if(curs.y > my - 2){
    if(d->rout < d->rmax){
      d->rin++;
      d->rout++;
    }
    curs.y = my -2 ;
  }
  if(curs.x < 1){
    if(d->cin > 0){
      d->cin--;
      d->cout--;
    }
    curs.x = 1;
  } else if(curs.x > mx - 2){
    if(d->cout < d->cmax){
      d->cin++;
      d->cout++;
    }
    curs.x = mx -2 ;
  }
  for(int row = 0; row < my - 2; row++){
    if(strlen(d->contents[d->rin + row]) < d->cin)
      continue;
    for(int col = 0; col < mx - 2; col++){
      int c = d->contents[d->rin + row][d->cin + col];
      if( c == '\0' || c == '\n')
        break;
      mvwaddch(wh->win, row + 1, col + 1, c);
    }
  }
  wmove(wh->win, curs.y, curs.x);
  wrefresh(wh->win);
}

void
fastscrollablewindowhandleupdater(windowhandle *wh){
  scrollable_wh_data *d = (scrollable_wh_data *)&wh->data;

  werase(wh->win);
  box(wh->win, 0, 0);

  int my, mx;
  getmaxyx(wh->win,my, mx);
  //Keep cursor in bounds
  if(curs.y < 1) {
    if(d->rin > 0){
      d->rin--;
      d->rout--;
    }
    curs.y = 1;
  } else if(curs.y > my - 2){
    if(d->rout < d->rmax){
      d->rin++;
      d->rout++;
    }
    curs.y = my -2 ;
  }
  if(curs.x < 1){
    if(d->cin > 0){
      d->cin--;
      d->cout--;
    }
    curs.x = 1;
  } else if(curs.x > mx - 2){
    if(d->cout < d->cmax){
      d->cin++;
      d->cout++;
    }
    curs.x = mx -2 ;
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
  wmove(wh->win, curs.y, curs.x);
  wrefresh(wh->win);
}
