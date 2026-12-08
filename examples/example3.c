#include <assert.h>
#include <ncurses.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

#include "../src/nchelper.h"


static wchar_t *words2[];
static const int words_count2;
static wchar_t *sample_entries[];
static const int sample_entries_count;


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

void die(void *die){
  endwin();
  exit(1);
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
  wh.flags |= (NCH_ENABLE_MOUSE | NCH_SHOW_TITLE | NCH_REVERSE_SCROLL);
  wh.is_focused = 1;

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
    .entries = sample_entries,
    .entries_count = sample_entries_count,
    .selection = 0,
    .cmax = find_max_len(sample_entries, sample_entries_count),
 };
  int starty, startx;

  get_top_right_corner(&selectionbox, &starty, &startx);
  windowhandle input;
  init_wh(&input, WH_INPUT);
  input.win = create_window(starty, startx, 3, mx2/2);
  input.data.input.default_text = "type something";
  input.title = L"This is an input box";


  get_bottom_left_corner(&input, &starty, &startx);
  windowhandle input2;
  init_wh(&input2, WH_INPUT);
  input2.win = create_window(starty, startx, 3, mx2/2);
  input2.data.input.default_text = "type something again";
  input2.title = L"Input Box but xScroll";
  input2.flags |= NCH_XSCROLLABLE;

  get_bottom_left_corner(&input2, &starty, &startx);
  windowhandle textarea;
  init_wh(&textarea, WH_TEXTAREA);
  textarea.win = create_window(starty, startx, 10, mx2/2);
  textarea.title = L"TextArea";

  get_bottom_left_corner(&textarea, &starty, &startx);
  windowhandle exit_button;
  init_wh(&exit_button, WH_SUBMITBUTTON);
  const char  *const exittxt = "[exit]";
  exit_button.data.submitbutton.display_text = exittxt;
  exit_button.win = create_window(starty, startx + mx2/4 - strlen(exittxt), 3, 2+strlen(exittxt));
  exit_button.data.submitbutton.action = die;



  windowhandle container_of_buttons;
  init_wh(&container_of_buttons, WH_CONTAINER);
  get_bottom_left_corner(&selectionbox, &starty, &startx);
  container_of_buttons.win = create_window(starty,  startx, my2/2, mx2/2);
  container_of_buttons.title = L"Container Of The Buttons!";
  assert(is_wh_flag_set(&container_of_buttons, NCH_ENABLE_MOUSE) == 1);



  int width, height;
  get_inside_size(&container_of_buttons, &height, &width);
  get_inside_top_left_corner(&container_of_buttons, &starty, &startx);

  const char *b1_text = "Button 1";
  windowhandle b1;
  init_wh(&b1, WH_CHECKBUTTON);
  b1.win = create_window(starty,  startx, 3, width);
  b1.border_type = BORDER_ON;
  b1.title = L"This is the first button";
  b1.data.checkbutton.display_text = b1_text;
  b1.flags |= (NCH_SHOW_TITLE);

  get_bottom_left_corner(&b1, &starty, &startx);
  const char *b2_text = "Button 2 electric boogaloo";
  windowhandle b2;
  init_wh(&b2, WH_CHECKBUTTON);
  b2.win = create_window(starty,  startx, 3, width);
  b2.border_type = BORDER_ON;
  b2.title = L"This is another button";
  b2.data.checkbutton.display_text = b2_text;
  b2.flags |= (NCH_SHOW_TITLE);

  get_bottom_left_corner(&b2, &starty, &startx);
  const char *b3_text = "This button has no border";
  windowhandle b3;
  init_wh(&b3, WH_CHECKBUTTON);
  b3.win = create_window(starty,  startx, 1, width);
  b3.border_type = BORDER_OFF;
  b3.data.checkbutton.display_text = b3_text;


  container_of_buttons.data.container = (container_wh_data){
    .children = (windowhandle []){b1, b2, b3},
    .children_count = 3,
  };

  get_bottom_left_corner(&b3, &starty, &startx);
  const char *b4_text = "This button is disabled";
  windowhandle b4;
  init_wh(&b4, WH_CHECKBUTTON);
  b4.data.checkbutton.is_enabled = 0;
  b4.win = create_window(starty,  startx, 1, width);
  b4.border_type = BORDER_OFF;
  b4.data.checkbutton.display_text = b4_text;


  container_of_buttons.data.container = (container_wh_data){
    .children = (windowhandle []){b1, b2, b3, b4},
    .children_count = 4,
  };


  get_top_right_corner(&container_of_buttons, &starty, &startx);
  windowhandle scrollable_buffer;
  init_wh(&scrollable_buffer, WH_BUFFER);
  scrollable_buffer.win = create_window(starty, startx, my2/2, mx2/2);
  scrollable_buffer.flags |= (NCH_SHOW_TITLE | NCH_DIM_INACTIVE | NCH_REVERSE_SCROLL | NCH_ENABLE_MOUSE);
  scrollable_buffer.title = L"Mouse,Scrollable,NoXScroll";
  scrollable_buffer.data.buffer = (buffer_wh_data){
        .contents = (wchar_t **)words2,
        .rin = 0,
        .cin = 0,
        .rmax = words_count2,
        .cmax = find_max_len(words2, words_count2)
  };
  scrollable_buffer.flags &= ~NCH_XSCROLLABLE;


  wh.data.container = (container_wh_data){
  .children = (windowhandle []){selectionbox, input, input2, textarea, exit_button, container_of_buttons, scrollable_buffer},
  .children_count = 7,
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
      case 'h': handles[active].curs.x--; break;
      case 'l': handles[active].curs.x++; break;
      case 'j': handles[active].curs.y++; break;
      case 'k': handles[active].curs.y--; break;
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
  endwin();

  return EXIT_SUCCESS;
}

static wchar_t *words2[] = {
    L"notes on the game of go\n",
    L"this article is about the board game. it is not about the programming language or the verb.\n",
    L"a wooden board with black and white stones resting on the intersections.\n",
    L"a traditional go set\n",
    L"left to right: bowl of black stones, board, bowl of white stones\n",
    L"origin: china, more than 2500 years ago\n",
    L"genres \n",
    L"\n",
    L"board game\n",
    L"abstract strategy game\n",
    L"mind sport\n",
    L"\n",
    L"players 2\n",
    L"chance none\n",
    L"skills strategy, tactics, reading\n",
    L"\n",
    L"go is a board game for two players in which each side tries to surround more territory than the other. one player uses black stones and the other uses white stones, and they take turns placing a single stone on an empty intersection of the grid. the standard board has 19 horizontal and 19 vertical lines, giving 361 points, although smaller boards of 9x9 and 13x13 are popular with beginners and with players who want a shorter game.\n",
    L"\n",
    L"the game is very old. it began in china and later spread to korea and japan, where schools devoted to its study developed their own traditions of play and teaching. today it is played all over the world, both in clubs and online, and professional tournaments draw large audiences in east asia.\n",
    L"\n",
    L"although the rules can be explained in a few minutes, the number of possible positions is enormous. for many years this made go a very hard problem for computers. in 2016 the program alphago defeated lee sedol, one of the strongest players of his generation, in a five game match by a score of four to one.\n",
    L"rules\n",
    L"main idea: surround territory\n",
    L"\n",
    L"several rule sets are in use, including japanese, chinese, and american rules. they differ mainly in how the score is counted at the end of the game, and in most games they produce the same winner.\n",
    L"setup\n",
    L"setup at the start of a go game\n",
    L"\n",
    L"the board starts empty. black moves first, and white receives extra points, called komi, to make up for moving second. when one player is much stronger than the other, the weaker player takes black and may place several handicap stones on marked points before white makes a move.\n",
    L"\n",
    L"a b c d e f g h j \n",
    L"9 . . . . . . . . . 9\n",
    L"8 . . . . . . . . . 8\n",
    L"7 . . + . . . + . . 7\n",
    L"6 . . . . . . . . . 6\n",
    L"5 . . . . + . . . . 5\n",
    L"4 . . . . . . . . . 4\n",
    L"3 . . + . . . + . . 3\n",
    L"2 . . . . . . . . . 2\n",
    L"1 . . . . . . . . . 1\n",
    L"a b c d e f g h j \n",
    L"an empty 9x9 board with the star points marked\n",
    L"\n",
    L"movement\n",
    L"\n",
    L"stones do not move once they have been placed. each stone or connected group of stones needs at least one liberty, which is an empty point directly next to it along a line. when the last liberty of an enemy group is filled, that group is captured and removed from the board. a player may not make a move that leaves their own group without liberties unless the move captures something first.\n",
    L"\n",
    L"the ko rule stops the game from repeating forever. if one player captures a single stone in a ko shape, the opponent may not immediately recapture and recreate the previous position, and must play somewhere else for at least one turn.\n",
    L"\n",
    L"a player may pass instead of placing a stone. when both players pass one after the other, the game ends, dead stones are removed, and the score is counted."
};

static const int words_count2 = sizeof(words2) / sizeof(words2[0]);

static wchar_t *sample_entries[] = {
  L"entry 1",
  L"entry 2",
  L"entry 3",
  L"entry 4",
  L"entry 5",
  L"entry 6",
  L"entry 7",
  L"entry 8",
  L"entry 9",
  L"entry 10",
  L"entry 11",
  L"entry 12",
  L"entry 13",
  L"entry 14",
  L"entry 15",
  L"entry 16",
  L"entry 17",
  L"entry 18",
  L"entry 19",
  L"entry 20",
  L"entry 21",
  L"entry 22",
  L"entry 23",
  L"entry 24",
  L"entry 25",
  L"entry 26",
  L"entry 27",
  L"entry 28",
  L"entry 29",
  L"entry 30",
  L"entry 31",
  L"entry 32",
};
static const int sample_entries_count = sizeof(sample_entries) / sizeof(sample_entries[0]);

