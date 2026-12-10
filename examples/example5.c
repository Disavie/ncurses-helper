#include <assert.h>
#include <errno.h>
#include <linux/limits.h>
#include <ncurses.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <locale.h>
#include <wchar.h>
#include <dirent.h>
#include <sys/types.h>
#include "../src/nchelper.h"
#ifndef __USE_MISC
#define DT_REG 8
#define DT_DIR 4
#define DT_LNK 10
#endif


void path();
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

  path();
  wchar_t buf[4096] = {0};
  FILE *fd = fopen("/tmp/path_out", "r");
  if(fd == NULL){
    perror("fopen");
    die(NULL);
  }
  size_t entries_count = 0;
#define ENTRIES_MAX 500
  wchar_t *entries[ENTRIES_MAX];
  while(fgetws(buf, 4096, fd) && entries_count < ENTRIES_MAX){
    entries[entries_count] = malloc((wcslen(buf) + 1) * sizeof(wchar_t));
    wcscpy(entries[entries_count], buf);
    entries_count++;
  }
  fclose(fd);


  windowhandle selectionbox;
  init_wh(&selectionbox, WH_SELECTION);
  selectionbox.win = create_window(sy,  sx, LINES, COLS);
  selectionbox.title = L"Double Click or Return to Run - [q]uit";
  selectionbox.flags |= (NCH_REVERSE_SCROLL | NCH_SELECTION_WRAP | NCH_ENABLE_MOUSE);
  selectionbox.border_type = BORDER_ON;
  selectionbox.data.selection = (selection_wh_data){
    .entries = entries,
    .entries_count = entries_count,
    .cmax = find_max_len(entries, entries_count),
 };


  int active = 0;
  windowhandle handles[] = {selectionbox};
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
      case KEY_ENTER:
        {
          windowhandle *a = &handles[active];
          if(is_wh_type(a, WH_SELECTION)){
            wchar_t *s = a->data.selection.entries[a->data.selection.selection];
            char d[NAME_MAX] = {0};
            wcstombs(d, s, NAME_MAX);
            d[strcspn(d, "\r\n")] = '\0';
            fprintf(stderr, "[%s]", d);
            endwin();
             char * const args[] = {d, NULL};
            int rc = execvp(args[0], args);
            if(rc == -1){
              char *e = strerror(errno);
              fprintf(stderr, "%s: [%s]\n", e, d);
            }
            exit(1);
          }
          break;
        }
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
  for(int i = 0; i < entries_count; i++){
    free(entries[i]);
  }
  endwin();

  return EXIT_SUCCESS;
}

void 
path(){
  const char *p =  getenv("PATH");
  if(p  == NULL){
    perror("getenv");
  }

  char *p_cpy = malloc(strlen(p) * sizeof(char) + 1); 
  memcpy(p_cpy, p, strlen(p) * sizeof(char) + 1);
  p_cpy[strlen(p)] = 0;

  FILE *fd = fopen("/tmp/path_out", "w");

  char *path_entry = strtok(p_cpy,  ":");
  while(path_entry != NULL){

    DIR *dir = opendir(path_entry);
    if(dir == NULL){
      char *e = strerror(errno);
      fprintf(stderr, "%s: %s\n", e, path_entry);
      path_entry = strtok(NULL, ":");
      continue;
    }

    struct dirent *d;
    errno = 0;
    while(1){
      d = readdir(dir);
      if(d == NULL){
        if(errno != 0){
          char *e = strerror(errno);
          fprintf(stderr, "Uh oh: %s\n", e);
          return;
        }
        break;
      }
      if(d->d_type == DT_LNK || d->d_type == DT_REG)
        fprintf(fd, "%s\n", d->d_name);
    }
    closedir(dir);
    path_entry = strtok(NULL, ":");
  }
  free(p_cpy);
  fclose(fd);
  return;
}

