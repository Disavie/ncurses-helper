#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

#include "../src/nchelper.h"


static char *words2[];
static const int words_count2;
static char *sample_entries[];
static const int sample_entries_count;


size_t
find_max_len(char **strs, size_t n){
  size_t i = 0;
  size_t max = 0;
  while(i < n){
    size_t len = strlen(strs[i]);
    max = len > max ?  len : max;
    i++;
  }
  return max;
}
//I think this is fucked I'll redo it tomorrow
void for_each(void **items, size_t size, size_t n, void (*operation)(void *item)){
  for(size_t i = 0; i < n; i++){
    operation(items+(i * size));
  }
}

int
main (int argc, char * argv[]){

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

  init_pair(1, COLOR_RED, -1);
  init_pair(2, COLOR_GREEN, -1);
  init_pair(3, COLOR_BLUE, -1);
  init_pair(4, COLOR_YELLOW, -1);
  static int c;
  refresh();

  static const int sy = 0;
  static const int sx = 0;

  windowhandle wh;
  init_wh(&wh, WH_CONTAINER);
  wh.win = create_window(sy, sx, LINES, COLS);
  wh.title = "Container 1";
  wh.border_type = BORDER_ON;
  wh.flags |= (NCH_ENABLE_MOUSE | NCH_SHOW_TITLE | NCH_REVERSE_SCROLL);

  int sy2, sx2;
  get_inside_top_left_corner(&wh, &sy2, &sx2);
  int my2, mx2;
  get_inside_size(&wh, &my2, &mx2);
  windowhandle c1;
  init_wh(&c1, WH_SELECTION);
  c1.win = create_window(sy2,  sx2, my2/2, mx2);
  c1.title = "Scrollable,Wrap,Mouse";
  c1.flags |= (NCH_SCROLLABLE | NCH_SHOW_TITLE | NCH_SELECTION_WRAP | NCH_ENABLE_MOUSE);
  c1.data.selection = (selection_wh_data){
    .entries = sample_entries,
    .entries_count = sample_entries_count,
    .selection = 0,
    .cmax = find_max_len(sample_entries, sample_entries_count),
 };


  int sy3, sx3;
  get_bottom_left_corner(&c1, &sy3, &sx3);
  windowhandle c2;
  init_wh(&c2, 0);
  c2.win = create_window(sy3,  sx3, my2/2, mx2/2);
  c2.border_type = BORDER_ON;
  c2.title = "Bordered Box";
  c2.flags |= (NCH_SHOW_TITLE | NCH_ENABLE_MOUSE);




  windowhandle c3;
  init_wh(&c3, WH_BUFFER);
  c3.win = create_window(sy3, sx3 + mx2/2, my2/2, mx2/2);
  c3.flags |= (NCH_SHOW_TITLE | NCH_DIM_INACTIVE | NCH_REVERSE_SCROLL | NCH_ENABLE_MOUSE);
  c3.title = "Mouse,Scrollable,NoXScroll";
  c3.data.buffer = (buffer_wh_data){
        .contents = (char **)words2,
        .rin = 0,
        .cin = 0,
        .rmax = words_count2,
        .cmax = find_max_len(words2, words_count2)
  };
  c3.flags &= ~NCH_XSCROLLABLE;


  wh.data.container = (container_wh_data){
  .children = (windowhandle []){c1, c2, c3},
  .children_count = 3,
  };
  wh.updater(&wh);

  wattron(wh.win, COLOR_PAIR(1));
 // wattron(wh2.win, COLOR_PAIR(2));
 // wattron(wh3.win, COLOR_PAIR(3));
 // wattron(wh4.win, COLOR_PAIR(4));
  int active = 0;
  windowhandle handles[1] = {wh};
  size_t len = sizeof(handles)/sizeof(handles[0]);

  for(int i = 0; i < len; i++)
    handles[i].updater(handles+i);
  mouse_event ev;
  for(;;){
    handles[active].updater(handles+active);
    wh_focus(&handles[active]);
    doupdate();

    c = getch();
    switch (c){
      case '\t':
        active = (active + 1) % len;
        break;
      case 'q':
        goto exit_loop;
      case 'h': handles[active].curs.x--; break;
      case 'l': handles[active].curs.x++; break;
      case 'j': handles[active].curs.y++; break;
      case 'k': handles[active].curs.y--; break;
      case KEY_MOUSE:
                if(getmouse(&ev) == OK){
                  int rc = find_mouse_event_window(handles, len, ev);
                  active = rc == -1 ? active : rc;
                  if(ev.bstate == BUTTON1_PRESSED || ev.bstate == BUTTON1_CLICKED){
                    snap_cursor_to_click(&handles[active], ev);
                  }
                  if(ev.bstate == WHEEL_UP){
                    scroll_wh(&handles[active], 1);
                  }if (ev.bstate == WHEEL_DOWN){
                    scroll_wh(&handles[active], -1);
                  }
                }
      default:;
    }
  }
exit_loop:
  delwin(wh.win);
  delwin(c1.win);
  endwin();

  return EXIT_SUCCESS;
}



static char *words2[] = {
    "notes on the game of go\n",
    "this article is about the board game. it is not about the programming language or the verb.\n",
    "a wooden board with black and white stones resting on the intersections.\n",
    "a traditional go set\n",
    "left to right: bowl of black stones, board, bowl of white stones\n",
    "origin: china, more than 2500 years ago\n",
    "genres \n",
    "\n",
    "board game\n",
    "abstract strategy game\n",
    "mind sport\n",
    "\n",
    "players 2\n",
    "chance none\n",
    "skills strategy, tactics, reading\n",
    "\n",
    "go is a board game for two players in which each side tries to surround more territory than the other. one player uses black stones and the other uses white stones, and they take turns placing a single stone on an empty intersection of the grid. the standard board has 19 horizontal and 19 vertical lines, giving 361 points, although smaller boards of 9x9 and 13x13 are popular with beginners and with players who want a shorter game.\n",
    "\n",
    "the game is very old. it began in china and later spread to korea and japan, where schools devoted to its study developed their own traditions of play and teaching. today it is played all over the world, both in clubs and online, and professional tournaments draw large audiences in east asia.\n",
    "\n",
    "although the rules can be explained in a few minutes, the number of possible positions is enormous. for many years this made go a very hard problem for computers. in 2016 the program alphago defeated lee sedol, one of the strongest players of his generation, in a five game match by a score of four to one.\n",
    "rules\n",
    "main idea: surround territory\n",
    "\n",
    "several rule sets are in use, including japanese, chinese, and american rules. they differ mainly in how the score is counted at the end of the game, and in most games they produce the same winner.\n",
    "setup\n",
    "setup at the start of a go game\n",
    "\n",
    "the board starts empty. black moves first, and white receives extra points, called komi, to make up for moving second. when one player is much stronger than the other, the weaker player takes black and may place several handicap stones on marked points before white makes a move.\n",
    "\n",
    "a b c d e f g h j \n",
    "9 . . . . . . . . . 9\n",
    "8 . . . . . . . . . 8\n",
    "7 . . + . . . + . . 7\n",
    "6 . . . . . . . . . 6\n",
    "5 . . . . + . . . . 5\n",
    "4 . . . . . . . . . 4\n",
    "3 . . + . . . + . . 3\n",
    "2 . . . . . . . . . 2\n",
    "1 . . . . . . . . . 1\n",
    "a b c d e f g h j \n",
    "an empty 9x9 board with the star points marked\n",
    "\n",
    "movement\n",
    "\n",
    "stones do not move once they have been placed. each stone or connected group of stones needs at least one liberty, which is an empty point directly next to it along a line. when the last liberty of an enemy group is filled, that group is captured and removed from the board. a player may not make a move that leaves their own group without liberties unless the move captures something first.\n",
    "\n",
    "the ko rule stops the game from repeating forever. if one player captures a single stone in a ko shape, the opponent may not immediately recapture and recreate the previous position, and must play somewhere else for at least one turn.\n",
    "\n",
    "a player may pass instead of placing a stone. when both players pass one after the other, the game ends, dead stones are removed, and the score is counted."
};

static const int words_count2 = sizeof(words2) / sizeof(words2[0]);


static char *sample_entries[] = {
  "entry 1",
  "entry 2",
  "entry 3",
  "entry 4",
  "entry 5",
  "entry 6",
  "entry 7",
  "entry 8",
  "entry 9",
  "entry 10",
  "entry 11",
  "entry 12",
  "entry 13",
  "entry 14",
  "entry 15",
  "entry 16",
  "entry 17",
  "entry 18",
  "entry 19",
  "entry 20",
  "entry 21",
  "entry 22",
  "entry 23",
  "entry 24",
  "entry 25",
  "entry 26",
  "entry 27",
  "entry 28",
  "entry 29",
  "entry 30",
  "entry 31",
  "entry 32",
};
static const int sample_entries_count = sizeof(sample_entries) / sizeof(sample_entries[0]);

