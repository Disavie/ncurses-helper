#include <assert.h>
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

#include "../src/nchelper.h"


static char *words[];
static const int words_count;
static char *words2[];
static const int words_count2;
static char *words3[];
static const int words_count3;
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
  windowhandle selectionbox;
  init_wh(&selectionbox, WH_SELECTION);
  selectionbox.win = create_window(sy2,  sx2, my2/2, mx2);
  selectionbox.title = "Scrollable,Wrap,Mouse";
  selectionbox.flags |= (NCH_SCROLLABLE | NCH_SHOW_TITLE | NCH_SELECTION_WRAP | NCH_ENABLE_MOUSE);
  selectionbox.data.selection = (selection_wh_data){
    .entries = sample_entries,
    .entries_count = sample_entries_count,
    .selection = 0,
    .cmax = find_max_len(sample_entries, sample_entries_count),
 };


  windowhandle container_of_buttons;
  int starty, startx;
  init_wh(&container_of_buttons, WH_CONTAINER);
  get_bottom_left_corner(&selectionbox, &starty, &startx);
  container_of_buttons.win = create_window(starty,  startx, my2/2, mx2/2);
  container_of_buttons.title = "Container Of The Buttons!";
  assert(is_wh_flag_set(&container_of_buttons, NCH_ENABLE_MOUSE) == 1);


  int width, height;
  get_inside_size(&container_of_buttons, &height, &width);
  get_inside_top_left_corner(&container_of_buttons, &starty, &startx);

  const char *b1_text = "Button 1";
  windowhandle b1;
  init_wh(&b1, WH_CHECKBUTTON);
  b1.win = create_window(starty,  startx, 3, width);
  b1.border_type = BORDER_ON;
  b1.title = "This is the first button";
  b1.data.checkbutton.display_text = b1_text;
  b1.flags |= (NCH_SHOW_TITLE);

  get_bottom_left_corner(&b1, &starty, &startx);
  const char *b2_text = "Button 2 electric boogaloo";
  windowhandle b2;
  init_wh(&b2, WH_CHECKBUTTON);
  b2.win = create_window(starty,  startx, 3, width);
  b2.border_type = BORDER_ON;
  b2.title = "This is another button";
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
  scrollable_buffer.title = "Mouse,Scrollable,NoXScroll";
  scrollable_buffer.data.buffer = (buffer_wh_data){
        .contents = (char **)words2,
        .rin = 0,
        .cin = 0,
        .rmax = words_count2,
        .cmax = find_max_len(words2, words_count2)
  };
  scrollable_buffer.flags &= ~NCH_XSCROLLABLE;


  wh.data.container = (container_wh_data){
  .children = (windowhandle []){selectionbox, container_of_buttons, scrollable_buffer},
  .children_count = 3,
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
                  windowhandle *awh = &handles[active];
                  if(ev.bstate == BUTTON1_PRESSED || ev.bstate == BUTTON1_CLICKED){
                    //Find the child that was clicked inside the container
                    while(is_wh_type(awh, WH_CONTAINER)){
                      awh = &awh->data.container.children[awh->data.container.active_child];
                    }
                    if(is_wh_type(awh, WH_CHECKBUTTON)){
                      awh->data.checkbutton.toggle(awh);
                    }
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
  delwin(selectionbox.win);
  endwin();

  return EXIT_SUCCESS;
}


static char *words[] = {
    "from wikipedia, the free encyclopedia\n",
    "this article is about western chess. for other chess games or other uses, see chess (disambiguation).\n",
    "chessa selection of white and black chess pieces on a checkered surface.\n",
    "part of a staunton chess set\n",
    "left to right: white king, black rook, black queen, white pawn, black knight, white bishop\n",
    "years active c. 1475 to present[1] (predecessors c. 900 years earlier)\n",
    "genres \n",
    "\n",
    "board game\n",
    "abstract strategy game\n",
    "mind sport\n",
    "\n",
    "players 2\n",
    "chance none\n",
    "skills strategy, tactics\n",
    "\n",
    "chess is a board game for two players, played on a square board consisting of 64 squares arranged in an 8x8 grid. the players, referred to as white and black, each control sixteen pieces: one king, one queen, two rooks, two bishops, two knights, and eight pawns, with each piece type having a different pattern of movement. an enemy piece may be captured (removed from the board) by moving ones own piece onto the square it occupies. the objective of the game is to checkmate (threaten with inescapable capture) the enemy king. there are also several ways a game can end in a draw.\n",
    "\n",
    "the recorded history of chess dates back to the emergence of chaturanga in 7th-century india. chaturanga is also thought to be an ancestor of similar games like janggi, xiangqi, and shogi. after its introduction to persia, it spread to the arab world and then to europe. the modern rules of chess emerged in europe at the end of the 15th century, becoming standardized and gaining universal acceptance by the end of the 19th century. today, chess is one of the worlds most popular games, with millions of players worldwide.\n",
    "\n",
    "organized chess arose in the 19th century. international chess competitions today are governed by fide (french: fédération internationale des échecs, international chess federation). the first universally recognized world chess champion, wilhelm steinitz, claimed his title in 1886; gukesh dommaraju is the current world champion, having won the title in 2024.\n",
    "this article uses algebraic notation to describe chess moves.\n",
    "\n",
    "a large body of chess theory has developed since the games inception. aspects of art are found in chess composition, and chess has in turn influenced western culture and the arts, and has relevance to other fields such as mathematics, computer science, and psychology. one of the goals of early computer scientists was to create a chess-playing machine. in 1997, deep blue became the first computer to win a match against a reigning world champion when it defeated garry kasparov. modern chess engines are significantly stronger than human players and have greatly influenced the development of chess theory. chess, however, is not a solved game.\n",
    "rules\n",
    "main article: rules of chess\n",
    "\n",
    "the rules of chess are published by fide (french: fédération internationale des échecs, international chess federation), world governing body of chess, in its handbook.[2] rules published by national governing bodies, or by unaffiliated chess organizations, commercial publishers, etc., may differ in some details. for example, the united states chess federation (uscf) diverged from fide in the 1980s over differences in time-keeping rules.[3]\n",
    "setup\n",
    "setup at the start of a chess game\n",
    "\n",
    "chess sets come in a wide variety of styles. the staunton pattern is the most common, and is usually required for competition.[4] chess sets come with pieces in two colors, referred to as white and black, regardless of their actual color; the players controlling the color sets are referred to as white and black, respectively. each set comes with at least the following 16 pieces in both colors: one king, one queen, two rooks, two bishops, two knights, and eight pawns.[2]\n",
    "\n",
    "the game is played on a square board of eight rows (called ranks) and eight columns (called files). although it does not affect gameplay, by convention the 64 squares alternate in color and are referred to as light and dark squares.[2]\n",
    "a b c d e f g h \n",
    "8 \n",
    "a8 black rook\n",
    "b8 black knight\n",
    "c8 black bishop\n",
    "d8 black queen\n",
    "e8 black king\n",
    "f8 black bishop\n",
    "g8 black knight\n",
    "h8 black rook\n",
    "a7 black pawn\n",
    "b7 black pawn\n",
    "c7 black pawn\n",
    "d7 black pawn\n",
    "e7 black pawn\n",
    "f7 black pawn\n",
    "g7 black pawn\n",
    "h7 black pawn\n",
    "a2 white pawn\n",
    "b2 white pawn\n",
    "c2 white pawn\n",
    "d2 white pawn\n",
    "e2 white pawn\n",
    "f2 white pawn\n",
    "g2 white pawn\n",
    "h2 white pawn\n",
    "a1 white rook\n",
    "b1 white knight\n",
    "c1 white bishop\n",
    "d1 white queen\n",
    "e1 white king\n",
    "f1 white bishop\n",
    "g1 white knight\n",
    "h1 white rook\n",
    "8\n",
    "7 7\n",
    "6 6\n",
    "5 5\n",
    "4 4\n",
    "3 3\n",
    "2 2\n",
    "1 1\n",
    "a b c d e f g h \n",
    "initial position: (first row) rook, knight, bishop, queen, king, bishop, knight, rook; (second row) pawns\n",
    "\n",
    "to start the game, whites pieces are placed on the first rank in the following order, from left to right: rook, knight, bishop, queen, king, bishop, knight, rook. pawns are placed on each square of the second rank. blacks position mirrors whites, with equivalent pieces on every file.[2] the board is oriented so that the right-hand corner nearest each player is a light square; as a result the white queen always starts on a light square, while the black queen starts on a dark square. this may be remembered by the phrases white on the right and queen on her color.[5]\n",
    "\n",
    "in informal games, colors may be decided either by mutual agreement, or by lot. the rules of chess do not prescribe any particular method for deciding colors by lot, but a common traditional method is to conceal a white pawn in one hand and a black pawn in the other and have the opponent choose.[6]\n",
    "\n",
    "in competitions, the piece colors are normally allocated to players by the organizers, but occasionally are decided by lot, for example in the first round of a player vs. player match or a team vs team match. in this case, the organizers are free to use any method they wish to decide the colors, from a simple coin toss or card draw, to more creative methods. for example, at the u.s. china chess summit, a friendly match between the two countries played in seattle in 2001, the first round colors were decided by a game of jenga, won by the chinese.[7]\n",
    "movement\n",
    "\n",
    "white moves first, after which players alternate turns. one piece is moved per turn (except when castling, during which two pieces are moved). in the diagrams, dots mark the squares to which each type of piece can move if unoccupied by friendly pieces and there are no intervening pieces of either color (except the knight, which leaps over any intervening pieces). with the sole exception of en passant, a piece captures an enemy piece by moving to the square it occupies, removing it from play and taking its place. the pawn is the only piece that does not capture the way it moves, and it is the only piece that moves and captures in only one direction (forwards from the players perspective). a piece is said to control empty squares on which it could capture, attack squares with enemy pieces it could capture, and defend squares with pieces of the same color on which it could recapture. moving is compulsory; a player may not skip a turn."
};
static const int words_count = sizeof(words) / sizeof(words[0]);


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

static char *words3[] = {
    "notes on the game of backgammon\n",
    "this article is about the board game for two players. it covers the board, setup, and basic movement.\n",
    "a folding board with long narrow triangles, two sets of checkers, and dice.\n",
    "a travel backgammon set\n",
    "left to right: dice cup, light checkers, doubling cube, dark checkers\n",
    "origin: descended from much older race games\n",
    "genres \n",
    "\n",
    "board game\n",
    "race game\n",
    "dice game\n",
    "\n",
    "players 2\n",
    "chance dice rolling\n",
    "skills strategy, tactics, probability\n",
    "\n",
    "backgammon is a race between two players who move their checkers around a board according to the roll of two dice. each player tries to bring all of their checkers into their own home board and then remove them. the first player to remove every checker wins. luck decides which numbers come up, but skill decides how those numbers are used, and over a long match the stronger player will usually come out ahead.\n",
    "\n",
    "race games played with dice and counters are among the oldest games known. the form of backgammon played today took shape over many centuries, and the doubling cube, which raises the stakes during a game, was added in the 1920s.\n",
    "\n",
    "the game is popular in many parts of the world, especially around the eastern mediterranean, where it is a common sight in cafes. computer programs have also studied it closely and changed how experts think about many opening moves.\n",
    "rules\n",
    "main idea: race your checkers home\n",
    "\n",
    "the board has 24 narrow triangles called points. they are grouped into four sets of six, and a raised strip down the middle is called the bar.\n",
    "setup\n",
    "setup at the start of a backgammon game\n",
    "\n",
    "each player has 15 checkers. counting from their own side, a player places two checkers on the 24 point, five on the 13 point, three on the 8 point, and five on the 6 point. the two players move in opposite directions.\n",
    "\n",
    "13 14 15 16 17 18 | 19 20 21 22 23 24\n",
    "x  .  .  .  o  .  | o  .  .  .  .  x\n",
    "x  .  .  .  o  .  | o  .  .  .  .  x\n",
    "x  .  .  .  o  .  | o  .  .  .  .  .\n",
    "x  .  .  .  .  .  | o  .  .  .  .  .\n",
    "x  .  .  .  .  .  | o  .  .  .  .  .\n",
    "                  |\n",
    "o  .  .  .  .  .  | x  .  .  .  .  .\n",
    "o  .  .  .  .  .  | x  .  .  .  .  .\n",
    "o  .  .  .  x  .  | x  .  .  .  .  .\n",
    "o  .  .  .  x  .  | x  .  .  .  .  o\n",
    "o  .  .  .  x  .  | x  .  .  .  .  o\n",
    "12 11 10 9  8  7  | 6  5  4  3  2  1\n",
    "the starting position seen from the side of player x\n",
    "\n",
    "movement\n",
    "\n",
    "the two dice are treated as separate moves, which may be made with one checker or two. a checker may not land on a point held by two or more enemy checkers. rolling doubles lets the player make four moves of the number shown instead of two.\n",
    "\n",
    "a single checker on a point is called a blot. if an enemy checker lands on it, the blot is moved to the bar and must enter again from the start before its owner may move any other checker.\n",
    "\n",
    "once all 15 checkers are in the home board, the player may begin bearing them off. the game ends as soon as one player has removed them all."
};

static const int words_count3 = sizeof(words3) / sizeof(words3[0]);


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

