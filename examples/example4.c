#include <assert.h>
#include <ncurses.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <locale.h>
#include <wchar.h>

#include "../src/nchelper.h"


size_t
find_max_len(wchar_t **strs, size_t n){
  size_t i = 0;
  size_t max = 0;
  while(i < n){
    size_t len = wcslen(strs[i]);
    max = len > max ?  len : max;
    i++;
  }
  return max;
}

size_t
split_str(wchar_t **dests, wchar_t *src){
  size_t i = 0;
  wchar_t *save;
  wchar_t *line = wcstok(src, L"\n", &save);
  while(line != NULL){
    dests[i] = line;
    line  = wcstok(NULL, L"\n", &save);
    i++;
  }
  return i;
}

void die(void *die){
  endwin();
  exit(1);
}

int
main (int argc, char * argv[]){

  setlocale(LC_ALL, "");
  initscr();
  noecho(); // echo()
  cbreak(); //or use raw()
  keypad(stdscr, true); //<  Allow function keys
  if(has_colors() == FALSE){
    endwin();
    printf("colors unavail for this terminal");
  }
  start_color();
  use_default_colors();
  mousemask(ALL_MOUSE_EVENTS & ~REPORT_MOUSE_POSITION,NULL);

  nch_set_hl_color(-1, -1);
  static int c;
  refresh();

  static const int sy = 0;
  static const int sx = 0;

  windowhandle wh;
  init_wh(&wh, WH_CONTAINER);
  wh.win = create_window(sy, sx, LINES, COLS);
  wh.title = L"Container 1";
  wh.border_type = BORDER_ON;
  wh.is_focused = 1;

  wchar_t buf[4096] = {0};
  FILE *fd = fopen("./examples/example4.c", "r");
  if(fd == NULL){
    perror("fopen");
    die(NULL);
  }
  size_t iniaasdnasdj = 0;
#define ENTRIES_MAX 100
  wchar_t *entries[ENTRIES_MAX];
  while(fgetws(buf, 4096, fd) && iniaasdnasdj < ENTRIES_MAX){
    entries[iniaasdnasdj] = malloc((wcslen(buf) + 1) * sizeof(wchar_t));
    wcscpy(entries[iniaasdnasdj], buf);
    iniaasdnasdj++;
  }
  fclose(fd);


  int sy2, sx2;
  get_inside_top_left_corner(&wh, &sy2, &sx2);
  int my2, mx2;
  get_inside_size(&wh, &my2, &mx2);
  windowhandle selectionbox;
  init_wh(&selectionbox, WH_SELECTION);
  selectionbox.win = create_window(sy2,  sx2, my2/2, mx2/2);
  selectionbox.title = L"Scrollable,Wrap,Mouse";
  selectionbox.flags |= (NCH_SCROLLABLE | NCH_SHOW_TITLE | NCH_SELECTION_WRAP | NCH_ENABLE_MOUSE);
  selectionbox.data.selection = (selection_wh_data){
    .entries = entries,
    .entries_count = iniaasdnasdj,
    .selection = 0,
    .cmax = find_max_len(entries, iniaasdnasdj),
 };
  int starty, startx;


  get_top_right_corner(&selectionbox, &starty, &startx);
  windowhandle textarea;
  init_wh(&textarea, WH_TEXTAREA);
  textarea.win = create_window(starty, startx, my2, mx2/2);
  textarea.title = L"TextArea";
  textarea.flags |= NCH_SHOW_TITLE;



  wh.data.container = (container_wh_data){
  .children = (windowhandle []){selectionbox, textarea},
  .children_count = 2,
  };
  wh.updater(&wh);

  int active = 0;
  windowhandle handles[1] = {wh};
  size_t len = sizeof(handles)/sizeof(handles[0]);

  for(int i = 0; i < len; i++)
    handles[i].updater(handles+i);
  mouse_event ev;
  for(;;){
    handles[active].updater(handles+active);
    wh_focus(get_focused_leaf(&handles[active]));
    doupdate();

    c = getch();
    switch (c){
      case 'q':
        goto exit_loop;
      case KEY_LEFT: handles[active].curs.x--; break;
      case KEY_RIGHT: handles[active].curs.x++; break;
      case KEY_DOWN: handles[active].curs.y++; break;
      case KEY_UP: handles[active].curs.y--; break;
      case KEY_BACKSPACE:
                {
                  windowhandle *awh = get_focused_leaf(&handles[active]);
                  if(is_wh_type(awh, WH_INPUT)){
                    int c = delete_to_input_wh(awh);
                    handles[active].curs.x -= c;
                  }else if(is_wh_type(awh, WH_TEXTAREA)){
                    int rc = delete_to_textarea_wh(awh);
                    if(rc == ROW_DEC){
                      handles[active].curs.y --;
                      handles[active].curs.x = INT16_MAX;
                    }else{
                      handles[active].curs.x -= rc;
                    }
                  }
                  break;
                }
      case KEY_MOUSE:
                if(getmouse(&ev) == OK){
                  int rc = find_mouse_event_window(handles, len, ev);
                  active = rc == -1 ? active : rc;
                  if(ev.bstate == BUTTON1_PRESSED || ev.bstate == BUTTON1_CLICKED){
                    //Find the child that was clicked inside the container
                    windowhandle *awh = get_focused_leaf(&handles[active]);
                    if(is_wh_type(awh, WH_CHECKBUTTON)){
                      toggle_checkbutton(awh);
                    }else if (is_wh_type(awh, WH_SUBMITBUTTON)){
                      awh->data.submitbutton.action(NULL);
                    }
                    snap_cursor_to_click(&handles[active], ev);
                  }
                  if(ev.bstate == WHEEL_UP){
                    scroll_wh(&handles[active], 1);
                  }if (ev.bstate == WHEEL_DOWN){
                    scroll_wh(&handles[active], -1);
                  }
                }
                break;
      default:
                {
                  windowhandle *awh = get_focused_leaf(&handles[active]);
                  if(is_wh_type(awh, WH_INPUT)){
                    int rc = write_to_input_wh(awh, c);
                    handles[active].curs.x += rc;
                  }else if(is_wh_type(awh, WH_TEXTAREA)){
                    int rc = write_to_textarea_wh(awh, c);
                    if(rc == ROW_INC){
                      handles[active].curs.y++;
                    }else{
                      handles[active].curs.x += rc;
                    }
                  }
                }
    }
  }
exit_loop:
  for(int i = 0; i < len; i++)
    delete_wh(&handles[i]);
  for(int i = 0; i < iniaasdnasdj; i++){
    free(entries[i]);
  }
  endwin();

  return EXIT_SUCCESS;
}


