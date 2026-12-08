#include <assert.h>
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

#include "../src/nchelper.h"


static wchar_t *words[];
static const int words_count;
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
  WINDOW *w;

  static const int sy = 0;
  static const int sx = 0;
  windowhandle wh;
  init_wh(&wh, WH_BUFFER);
  assert(is_wh_flag_set(&wh, NCH_SHOW_CURSOR) == 1);
  wh.win = create_window(sy, sx, LINES/2, COLS/2);
  wh.type = WH_BUFFER;
  wh.title = L"MouseEnable,ReverseScroll,ShowCursor";
  wh.flags |= (NCH_ENABLE_MOUSE | NCH_SHOW_TITLE | NCH_REVERSE_SCROLL | NCH_SHOW_CURSOR);
  wh.data.buffer = (buffer_wh_data){
        .contents = (wchar_t **)words,
        .rin = 0,
        .cin = 0,
        .rmax = words_count,
        .cmax = find_max_len(words, words_count)
  };
  wh.updater(&wh);


  const int sy2 = getmaxy(wh.win);
  const int sx2 = 0;
  w = create_window(sy2, sx2, LINES/2, COLS/2);
  windowhandle wh2 = {
    .win = w,
    .type = WH_BUFFER,
    .border_type = BORDER_TRANSPARENT,
    .updater = buffer_wh_updater,
    .flags = NCH_SHOW_TITLE | NCH_ENABLE_MOUSE |NCH_IS_VISIBLE | NCH_DIM_INACTIVE,
    .title = L"DimInactive",
    .curs = {0,0},
    .data = {
      .buffer = {
        .contents = (wchar_t **)words2,
        .rin = 0,
        .cin = 0,
        .rmax = words_count2,
        .cmax = find_max_len(words2, words_count2)
      }
    }
  };
  assert(is_wh_flag_set(&wh2, NCH_ENABLE_MOUSE) == 1);
  wh2.updater(&wh2);

  const int sy3 = 0;
  const int sx3 = getmaxx(wh.win);
  w = create_window(sy3, sx3, LINES/2, COLS/2);
  windowhandle wh3 = {
    .win = w,
    .type = WH_SELECTION,
    .border_type = BORDER_ON,
    .updater = selection_wh_updater,
    .title = L"mouse enabled, cursor to click",
    .flags = NCH_SHOW_TITLE | NCH_ENABLE_MOUSE |NCH_SELECTION_WRAP | NCH_IS_VISIBLE,
    .curs = {0,0},
    .data = {
      .selection = {
        .entries = (wchar_t **)sample_entries,
        .selection = 0,
        .entries_count = sample_entries_count
      }
    }
  };
  wh3.updater(&wh3);

  const int sy4 = getmaxy(wh.win);
  const int sx4 = getmaxx(wh.win);
  w = create_window(sy4, sx4, LINES/2, COLS/2);
  windowhandle wh4 = {
    .win = w,
    .type = WH_GENERIC,
    .border_type = BORDER_OFF,
    .updater = generic_wh_updater,
    .title = L"window 4",
    .flags = NCH_SHOW_TITLE ,
    .curs = {0,0},
  };
  wh4.updater(&wh4);


  wattron(wh.win, COLOR_PAIR(1));
  wattron(wh2.win, COLOR_PAIR(2));
  wattron(wh3.win, COLOR_PAIR(3));
  wattron(wh4.win, COLOR_PAIR(4));
  int active = 3;
  windowhandle handles[4] = {wh, wh2, wh3, wh4};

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
  delwin(wh2.win);
  delwin(wh3.win);
  endwin();

  return EXIT_SUCCESS;
}


static wchar_t *words[] = {
    L"from wikipedia, the free encyclopedia\n",
    L"this article is about western chess. for other chess games or other uses, see chess (disambiguation).\n",
    L"chessa selection of white and black chess pieces on a checkered surface.\n",
    L"part of a staunton chess set\n",
    L"left to right: white king, black rook, black queen, white pawn, black knight, white bishop\n",
    L"years active c. 1475 to present[1] (predecessors c. 900 years earlier)\n",
    L"genres \n",
    L"\n",
    L"board game\n",
    L"abstract strategy game\n",
    L"mind sport\n",
    L"\n",
    L"players 2\n",
    L"chance none\n",
    L"skills strategy, tactics\n",
    L"\n",
    L"chess is a board game for two players, played on a square board consisting of 64 squares arranged in an 8x8 grid. the players, referred to as white and black, each control sixteen pieces: one king, one queen, two rooks, two bishops, two knights, and eight pawns, with each piece type having a different pattern of movement. an enemy piece may be captured (removed from the board) by moving ones own piece onto the square it occupies. the objective of the game is to checkmate (threaten with inescapable capture) the enemy king. there are also several ways a game can end in a draw.\n",
    L"\n",
    L"the recorded history of chess dates back to the emergence of chaturanga in 7th-century india. chaturanga is also thought to be an ancestor of similar games like janggi, xiangqi, and shogi. after its introduction to persia, it spread to the arab world and then to europe. the modern rules of chess emerged in europe at the end of the 15th century, becoming standardized and gaining universal acceptance by the end of the 19th century. today, chess is one of the worlds most popular games, with millions of players worldwide.\n",
    L"\n",
    L"organized chess arose in the 19th century. international chess competitions today are governed by fide (french: fédération internationale des échecs, international chess federation). the first universally recognized world chess champion, wilhelm steinitz, claimed his title in 1886; gukesh dommaraju is the current world champion, having won the title in 2024.\n",
    L"this article uses algebraic notation to describe chess moves.\n",
    L"\n",
    L"a large body of chess theory has developed since the games inception. aspects of art are found in chess composition, and chess has in turn influenced western culture and the arts, and has relevance to other fields such as mathematics, computer science, and psychology. one of the goals of early computer scientists was to create a chess-playing machine. in 1997, deep blue became the first computer to win a match against a reigning world champion when it defeated garry kasparov. modern chess engines are significantly stronger than human players and have greatly influenced the development of chess theory. chess, however, is not a solved game.\n",
    L"rules\n",
    L"main article: rules of chess\n",
    L"\n",
    L"the rules of chess are published by fide (french: fédération internationale des échecs, international chess federation), world governing body of chess, in its handbook.[2] rules published by national governing bodies, or by unaffiliated chess organizations, commercial publishers, etc., may differ in some details. for example, the united states chess federation (uscf) diverged from fide in the 1980s over differences in time-keeping rules.[3]\n",
    L"setup\n",
    L"setup at the start of a chess game\n",
    L"\n",
    L"chess sets come in a wide variety of styles. the staunton pattern is the most common, and is usually required for competition.[4] chess sets come with pieces in two colors, referred to as white and black, regardless of their actual color; the players controlling the color sets are referred to as white and black, respectively. each set comes with at least the following 16 pieces in both colors: one king, one queen, two rooks, two bishops, two knights, and eight pawns.[2]\n",
    L"\n",
    L"the game is played on a square board of eight rows (called ranks) and eight columns (called files). although it does not affect gameplay, by convention the 64 squares alternate in color and are referred to as light and dark squares.[2]\n",
    L"a b c d e f g h \n",
    L"8 \n",
    L"a8 black rook\n",
    L"b8 black knight\n",
    L"c8 black bishop\n",
    L"d8 black queen\n",
    L"e8 black king\n",
    L"f8 black bishop\n",
    L"g8 black knight\n",
    L"h8 black rook\n",
    L"a7 black pawn\n",
    L"b7 black pawn\n",
    L"c7 black pawn\n",
    L"d7 black pawn\n",
    L"e7 black pawn\n",
    L"f7 black pawn\n",
    L"g7 black pawn\n",
    L"h7 black pawn\n",
    L"a2 white pawn\n",
    L"b2 white pawn\n",
    L"c2 white pawn\n",
    L"d2 white pawn\n",
    L"e2 white pawn\n",
    L"f2 white pawn\n",
    L"g2 white pawn\n",
    L"h2 white pawn\n",
    L"a1 white rook\n",
    L"b1 white knight\n",
    L"c1 white bishop\n",
    L"d1 white queen\n",
    L"e1 white king\n",
    L"f1 white bishop\n",
    L"g1 white knight\n",
    L"h1 white rook\n",
    L"8\n",
    L"7 7\n",
    L"6 6\n",
    L"5 5\n",
    L"4 4\n",
    L"3 3\n",
    L"2 2\n",
    L"1 1\n",
    L"a b c d e f g h \n",
    L"initial position: (first row) rook, knight, bishop, queen, king, bishop, knight, rook; (second row) pawns\n",
    L"\n",
    L"to start the game, whites pieces are placed on the first rank in the following order, from left to right: rook, knight, bishop, queen, king, bishop, knight, rook. pawns are placed on each square of the second rank. blacks position mirrors whites, with equivalent pieces on every file.[2] the board is oriented so that the right-hand corner nearest each player is a light square; as a result the white queen always starts on a light square, while the black queen starts on a dark square. this may be remembered by the phrases white on the right and queen on her color.[5]\n",
    L"\n",
    L"in informal games, colors may be decided either by mutual agreement, or by lot. the rules of chess do not prescribe any particular method for deciding colors by lot, but a common traditional method is to conceal a white pawn in one hand and a black pawn in the other and have the opponent choose.[6]\n",
    L"\n",
    L"in competitions, the piece colors are normally allocated to players by the organizers, but occasionally are decided by lot, for example in the first round of a player vs. player match or a team vs team match. in this case, the organizers are free to use any method they wish to decide the colors, from a simple coin toss or card draw, to more creative methods. for example, at the u.s. china chess summit, a friendly match between the two countries played in seattle in 2001, the first round colors were decided by a game of jenga, won by the chinese.[7]\n",
    L"movement\n",
    L"\n",
    L"white moves first, after which players alternate turns. one piece is moved per turn (except when castling, during which two pieces are moved). in the diagrams, dots mark the squares to which each type of piece can move if unoccupied by friendly pieces and there are no intervening pieces of either color (except the knight, which leaps over any intervening pieces). with the sole exception of en passant, a piece captures an enemy piece by moving to the square it occupies, removing it from play and taking its place. the pawn is the only piece that does not capture the way it moves, and it is the only piece that moves and captures in only one direction (forwards from the players perspective). a piece is said to control empty squares on which it could capture, attack squares with enemy pieces it could capture, and defend squares with pieces of the same color on which it could recapture. moving is compulsory; a player may not skip a turn."
};
static const int words_count = sizeof(words) / sizeof(words[0]);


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
  L"entry 4"
};
static const int sample_entries_count = sizeof(sample_entries) / sizeof(sample_entries[0]);
