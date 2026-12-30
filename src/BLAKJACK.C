#ifdef GCWINNT
/***************************************************************************
 *                                                                         *
 *   BLAKJACK.C                                                            *
 *                                                                         *
 *   Video BlackJack 3.00 for Worldgroup 3 (NT), by Tessier                *
 *   Technologies.                                                         *
 *                                                                         *
 *   A user plays BlackJack against the dealer, for credits.  This is the  *
 *   module for terminals; BJAGENT.C serves the Windows client and has     *
 *   the rules that both share.                                            *
 *                                                                         *
 *   Rebuilt from TTIBJ.DLL: the names and comments are ours, those of     *
 *   the messages come from TTIBJ.MSG.  "Original:" marks behaviour that   *
 *   looks like a mistake and is kept.                                     *
 *                                                                         *
 ***************************************************************************/
#else
/***************************************************************************
 *                                                                         *
 *   BLAKJACK.C                                                            *
 *                                                                         *
 *   Video BlackJack 3.00 for Worldgroup 3 (DOS), by Tessier               *
 *   Technologies.                                                         *
 *                                                                         *
 *   A user plays BlackJack against the dealer, for credits.  This is the  *
 *   module for terminals; BJAGENT.C serves the Windows client and has     *
 *   the rules that both share.                                            *
 *                                                                         *
 *   Rebuilt from TTIBJ.DLL: the names and comments are ours, those of     *
 *   the messages come from TTIBJ.MSG.  "Original:" marks behaviour that   *
 *   looks like a mistake and is kept.                                     *
 *                                                                         *
 ***************************************************************************/
#endif

#include "gcomm.h"
#include "majorbbs.h"
#ifdef GCWINNT
                                  /* The next three are not needed here,   */
                                  /*   but BCC32 lays out the stack of     */
                                  /*   print_card() otherwise without them */
#include "cvtapi.h"
#include "gcsp.h"
#include "gcspsrv.h"
#endif
#include "ttibj.h"
#include "blakjack.h"

#define VERSION   "3.00"
#define CLIENTVER "1.11"
#define TOTALS    "ttibjbet.txt"  /* where the totals are kept             */

                                  /* substates of the module               */
#define SUBENTER  0               /*   the module was just selected        */
                                  /*   else the number of the last message */

                                  /* rows and columns of the screen        */
#define YOURROW   2               /*   first card of the player's hands    */
#define YOURCOL   3
#define HANDWIDE  15              /*   from a hand to the next             */
#define DEALROW   16              /*   cards of the dealer                 */
#define DEALCOL   23
#define CARDWIDE  6               /*   from a card of his to the next      */

                                  /* how to draw a card: print_card()      */
#define BLUE      0               /*   on blue                             */
#define RED       1               /*   on red                              */
#define FACEDOWN  2               /*   its back                            */
#define NOCARD    3               /*   clear the place of a card           */

                                  /* what to clear: clear_area()           */
#define YOURAREA  0               /*   the player's hands                  */
#define DEALAREA  1               /*   the dealer's hand                   */
#define TEXTAREA  2               /*   the prompts                         */
#define LINEAREA  3               /*   the line between the hands          */

                                  /* cards are 9 columns by 7 rows         */
#define DOWN      "\33[1B\33[9D"
#define BLANK     "         "
#define ONE       "    %s    " DOWN
#define TWO       "  %s   %s  " DOWN
#define THREE     "  %s %s %s  " DOWN
#define EMPTY     BLANK DOWN

#define HEART     "\3"            /* the suits in the PC character set     */
#define DIAMOND   "\4"
#define CLUB      "\5"
#define SPADE     "\6"

GBOOL blackjack_input(void);
void new_table(void);
void blackjack_finish(void);
void clear_area(int area);
void go_to(int row,int col);
int print_card(int style,int card);
void blackjack_cleanup(void);
void save_totals(void);
void take_bet(void);
void ask_play(void);
void hit_hand(void);
void double_bet(void);
void play_dealer(void);
void next_hand(void);
void split_hand(void);
long settle_bets(void);
void show_scores(void);
void blackjack_hangup(void);

struct module blackjack_module = {/* module interface block                */
     "",                          /*   name, from TTIBJ.MDF at start       */
     NULL,                        /*   user logon supplemental routine     */
     blackjack_input,             /*   input routine if selected           */
     dfsthn,                      /*   status-input routine if selected    */
     NULL,                        /*   "injoth" routine for this module    */
     NULL,                        /*   user logoff supplemental routine    */
     blackjack_hangup,            /*   hangup (lost carrier) routine       */
     blackjack_cleanup,           /*   midnight cleanup routine            */
     NULL,                        /*   delete-account routine              */
     blackjack_finish             /*   finish-up (sys shutdown) routine    */
};

struct bjuser *users;             /* the record of each user               */
struct bjuser record;             /* a record for the high scores          */
DFAFILE *user_file;               /* TTIBJ2.DAT                            */
long bet_min;                     /* option BETMIN                         */
long bet_max;                     /* option BETMAX                         */
long total_bet;                   /* credits bet since the last cleanup    */
long total_won;                   /* credits won since the last cleanup    */
long ever_bet;                    /* credits bet since the first start     */
long ever_won;                    /* credits won since the first start     */
#ifdef GCWINNT
GBOOL use_credits;                /* option USECRD: credits of the system  */
#else
int use_credits;                  /* option USECRD: credits of the system  */
#endif
char activation[15];              /* option ACTCOD                         */
int blackjack_state;              /* module number                         */
HMCVFILE blackjack_msgs;          /* TTIBJ.MCV                             */
#ifdef GCWINNT
GBOOL use_log;                    /* option USETXT: write LOGFILE          */
#else
int use_log;                      /* option USETXT: write LOGFILE          */
#endif

struct player {                   /* volatile data of a user               */
     struct table table;
#ifdef GCWINNT
     GBOOL shuffled;              /*   1 = the shoe is ready               */
     GBOOL can_split;             /*   1 = may split the current hand      */
#else
     int can_split;               /*   1 = may split the current hand      */
#endif
};

#define bjptr     ((struct player *)vdaptr)
#define TABLE     (bjptr->table)
#define DEALER    (TABLE.dealer)
#define CURRENT   (TABLE.current)
#define HAND      (TABLE.hands[CURRENT])
#define NEXTHAND  (TABLE.hands[CURRENT+1])
#define USER      (users[usrnum])

void EXPORT
init__ttibj(void)                 /* start the module up                   */
{
     FILE *fp;

     stzcpy(blackjack_module.descrp,gmdnam("ttibj.mdf"),MNMSIZ);
     blackjack_state=register_module(&blackjack_module);
     blackjack_msgs=opnmsg("ttibj.mcv");
     setmbk(blackjack_msgs);
     dclvda(sizeof(struct player));
     users=(struct bjuser *)alczer(nterms*sizeof(struct bjuser));
     user_file=dfaOpen("ttibj2.dat",sizeof(struct bjuser),NULL);
     bet_max=lngopt(BETMAX,1L,9999999L);
     bet_min=lngopt(BETMIN,1L,9999999L);
     use_credits=ynopt(USECRD);
     use_log=ynopt(USETXT);
     stlcpy(activation,rawmsg(ACTCOD),sizeof(activation));
     client_init();
     if ((fp=fopen(TOTALS,"rt")) != NULL) {
          fscanf(fp,"%ld",&total_bet);
          fscanf(fp,"%ld",&total_won);
          fscanf(fp,"%ld",&ever_bet);
          fscanf(fp,"%ld",&ever_won);
          fclose(fp);
     }
     else {
          total_bet=0;
          total_won=0;
     }
     if (is_registered()) {
          shocst(spr("Video BJ v%s/%s active.",VERSION,CLIENTVER),
                 "Video BlackJack v%s/%s.",VERSION,CLIENTVER);
     }
     else {
          shocst(spr("Video BlackJack v%s not registered.",VERSION),
                 "Video BlackJack v%s.",VERSION);
     }
}

GBOOL
blackjack_input(void)             /* a line from a user of the module      */
{
     int choice;

     setmbk(blackjack_msgs);
     switch (usrptr->substt) {
     case SUBENTER:
          if (!is_registered()) {
               if (usrptr->flags&MASTER) {
                    prfmsg(SYSREG);
               }
               else {
                    prfmsg(NOTREG);
               }
               outprf(usrnum);
               return(0);
          }
          usrptr->flags|=NOINJO;
          btumil(usrnum,5);
          load_user();
          new_table();
          prfmsg(BOARD);
          show_scores();
          prfmsg(usrptr->substt=ENTERBET,l2as(my_credits()));
          break;
     case ENTERBET:
          if (margc == 1 && sameas(margv[0],"X")) {
               save_user();
               usrptr->flags&=~NOINJO;
               prfmsg(BYE);
               outprf(usrnum);
               return(0);
          }
          new_table();
          take_bet();
          break;
     case CHOOSE:
          choice=atol(margv[0]);
          if (choice < 1 || choice > 5 || choice == 4) {
               ask_play();
               break;
          }
          if (choice == 1) {
               hit_hand();
               break;
          }
          if (choice == 2 && HAND.count == 2) {
               double_bet();
               break;
          }
          if (choice == 3 && bjptr->can_split) {
               split_hand();
               break;
          }
          if (choice == 5) {
               next_hand();
               break;
          }
          ask_play();
          break;
     case YOUWIN:
          new_table();
          clear_area(TEXTAREA);
          prfmsg(usrptr->substt=ENTERBET,l2as(my_credits()));
          break;
     }
     outprf(usrnum);
     clrprf();
     return(1);
}

void
new_table(void)                   /* clear the table for the next round    */
{
#ifdef GCWINNT
     if (bjptr->shuffled == 0) {
#else
     if (TABLE.shuffled == 0) {
#endif
          shuffle(TABLE.shoe);
#ifdef GCWINNT
          bjptr->shuffled=1;
#else
          TABLE.shuffled=1;
#endif
     }
     CURRENT=0;
     TABLE.numhands=1;
     memset(&DEALER,0,sizeof(DEALER));
     memset(TABLE.hands,0,sizeof(TABLE.hands));
}

void
blackjack_finish(void)            /* system shutdown                       */
{
     clsmsg(blackjack_msgs);
     dfaClose(user_file);
}

void
clear_area(int area)              /* clear a part of the screen            */
{
     int row;

     prf("\33[1;36;40m");
     switch (area) {
     case YOURAREA:
          for (row=2 ; row < 15 ; row++) {
               go_to(row,2);
               prf("                                                                 ");
          }
          break;
     case DEALAREA:
          for (row=16 ; row < 23 ; row++) {
               go_to(row,23);
               prf("                                           ");
          }
          break;
     case TEXTAREA:
          for (row=16 ; row < 24 ; row++) {
               go_to(row,1);
               prf("                     ");
          }
          break;
     case LINEAREA:
          go_to(14,2);
          prf("                                                                 ");
          break;
     }
}

void
go_to(int row,int col)            /* put the cursor there                  */
{
     prf("\33[%d;%dH",row,col);
}

int
print_card(int style,int card)    /* draw a card at the cursor             */
{                                 /*   returns its value, 1 to 13          */
     int value;
#ifdef GCWINNT
     char suit[1];                /* Original: no room for the terminator, */
                                  /*   it lands on the caller's saved EBP  */
#else
     char suit[2];
#endif

     switch (style) {
     case BLUE:
          prf("\33[1;44m");
          break;
     case RED:
          prf("\33[1;41m");
          break;
     case FACEDOWN:
          prf("\33[1;36;41m");
          prf("\\\\\\\\|////" DOWN);
          prf("\\\\\\\\|////" DOWN);
          prf("\\\\\\\\|////" DOWN);
          prf("----+----" DOWN);
          prf("////|\\\\\\\\" DOWN);
          prf("////|\\\\\\\\" DOWN);
          prf("////|\\\\\\\\");
          break;
     case NOCARD:
          prf("\33[1;40m");
          prf(EMPTY);
          prf(EMPTY);
          prf(EMPTY);
          prf(EMPTY);
          prf(EMPTY);
          prf(EMPTY);
          prf(BLANK);
          return(0);
     }
     if (card < SUITSIZ+1) {
          value=card;
          strcpy(suit,HEART);
          prf("\33[1;37m");
     }
     else if (card < 2*SUITSIZ+1) {
          value=card-SUITSIZ;
          strcpy(suit,DIAMOND);
          prf("\33[1;37m");
     }
     else if (card < 3*SUITSIZ+1) {
          value=card-2*SUITSIZ;
          strcpy(suit,CLUB);
          prf("\33[1;33m");
     }
     else {
          value=card-3*SUITSIZ;
          strcpy(suit,SPADE);
          prf("\33[1;33m");
     }
#ifdef GCWINNT
     if (style == FACEDOWN) {
          return(value);
     }
     switch (value) {
     case 1:
          prf("A        " DOWN);
          prf(EMPTY);
          prf(EMPTY);
          prf(ONE,suit);
          prf(EMPTY);
          prf(EMPTY);
          prf("        A");
          break;
     case 2:
          prf("2        " DOWN);
          prf(EMPTY);
          prf(ONE,suit);
          prf(EMPTY);
          prf(ONE,suit);
          prf(EMPTY);
          prf("        2");
          break;
     case 3:
          prf("3        " DOWN);
          prf(ONE,suit);
          prf(EMPTY);
          prf(ONE,suit);
          prf(EMPTY);
          prf(ONE,suit);
          prf("        3");
          break;
     case 4:
          prf("4        " DOWN);
          prf(EMPTY);
          prf(TWO,suit,suit);
          prf(EMPTY);
          prf(TWO,suit,suit);
          prf(EMPTY);
          prf("        4");
          break;
     case 5:
          prf("5        " DOWN);
          prf(EMPTY);
          prf(TWO,suit,suit);
          prf(ONE,suit);
          prf(TWO,suit,suit);
          prf(EMPTY);
          prf("        5");
          break;
     case 6:
          prf("6        " DOWN);
          prf(TWO,suit,suit);
          prf(EMPTY);
          prf(TWO,suit,suit);
          prf(EMPTY);
          prf(TWO,suit,suit);
          prf("        6");
          break;
     case 7:
          prf("7        " DOWN);
          prf(TWO,suit,suit);
          prf(EMPTY);
          prf(THREE,suit,suit,suit);
          prf(EMPTY);
          prf(TWO,suit,suit);
          prf("        7");
          break;
     case 8:
          prf("8        " DOWN);
          prf(TWO,suit,suit);
          prf(TWO,suit,suit);
          prf(EMPTY);
          prf(TWO,suit,suit);
          prf(TWO,suit,suit);
          prf("        8");
          break;
     case 9:
          prf("9        " DOWN);
          prf(TWO,suit,suit);
          prf(TWO,suit,suit);
          prf(ONE,suit);
          prf(TWO,suit,suit);
          prf(TWO,suit,suit);
          prf("        9");
          break;
     case 10:
          prf("10       " DOWN);
          prf(TWO,suit,suit);
          prf(TWO,suit,suit);
          prf(TWO,suit,suit);
          prf(TWO,suit,suit);
          prf(TWO,suit,suit);
          prf("       10");
          break;
     case 11:
          prf("J        " DOWN);
          prf(EMPTY);
          prf(EMPTY);
          prf(ONE,suit);
          prf(EMPTY);
          prf(EMPTY);
          prf("        J");
          break;
     case 12:
          prf("Q        " DOWN);
          prf(EMPTY);
          prf(EMPTY);
          prf(ONE,suit);
          prf(EMPTY);
          prf(EMPTY);
          prf("        Q");
          break;
     case 13:
          prf("K        " DOWN);
          prf(EMPTY);
          prf(EMPTY);
          prf(ONE,suit);
          prf(EMPTY);
          prf(EMPTY);
          prf("        K");
          break;
#else
     if (style != FACEDOWN) {
          switch (value) {
          case 1:
               prf("A        " DOWN);
               prf(EMPTY);
               prf(EMPTY);
               prf(ONE,suit);
               prf(EMPTY);
               prf(EMPTY);
               prf("        A");
               break;
          case 2:
               prf("2        " DOWN);
               prf(EMPTY);
               prf(ONE,suit);
               prf(EMPTY);
               prf(ONE,suit);
               prf(EMPTY);
               prf("        2");
               break;
          case 3:
               prf("3        " DOWN);
               prf(ONE,suit);
               prf(EMPTY);
               prf(ONE,suit);
               prf(EMPTY);
               prf(ONE,suit);
               prf("        3");
               break;
          case 4:
               prf("4        " DOWN);
               prf(EMPTY);
               prf(TWO,suit,suit);
               prf(EMPTY);
               prf(TWO,suit,suit);
               prf(EMPTY);
               prf("        4");
               break;
          case 5:
               prf("5        " DOWN);
               prf(EMPTY);
               prf(TWO,suit,suit);
               prf(ONE,suit);
               prf(TWO,suit,suit);
               prf(EMPTY);
               prf("        5");
               break;
          case 6:
               prf("6        " DOWN);
               prf(TWO,suit,suit);
               prf(EMPTY);
               prf(TWO,suit,suit);
               prf(EMPTY);
               prf(TWO,suit,suit);
               prf("        6");
               break;
          case 7:
               prf("7        " DOWN);
               prf(TWO,suit,suit);
               prf(EMPTY);
               prf(THREE,suit,suit,suit);
               prf(EMPTY);
               prf(TWO,suit,suit);
               prf("        7");
               break;
          case 8:
               prf("8        " DOWN);
               prf(TWO,suit,suit);
               prf(TWO,suit,suit);
               prf(EMPTY);
               prf(TWO,suit,suit);
               prf(TWO,suit,suit);
               prf("        8");
               break;
          case 9:
               prf("9        " DOWN);
               prf(TWO,suit,suit);
               prf(TWO,suit,suit);
               prf(ONE,suit);
               prf(TWO,suit,suit);
               prf(TWO,suit,suit);
               prf("        9");
               break;
          case 10:
               prf("10       " DOWN);
               prf(TWO,suit,suit);
               prf(TWO,suit,suit);
               prf(TWO,suit,suit);
               prf(TWO,suit,suit);
               prf(TWO,suit,suit);
               prf("       10");
               break;
          case 11:
               prf("J        " DOWN);
               prf(EMPTY);
               prf(EMPTY);
               prf(ONE,suit);
               prf(EMPTY);
               prf(EMPTY);
               prf("        J");
               break;
          case 12:
               prf("Q        " DOWN);
               prf(EMPTY);
               prf(EMPTY);
               prf(ONE,suit);
               prf(EMPTY);
               prf(EMPTY);
               prf("        Q");
               break;
          case 13:
               prf("K        " DOWN);
               prf(EMPTY);
               prf(EMPTY);
               prf(ONE,suit);
               prf(EMPTY);
               prf(EMPTY);
               prf("        K");
               break;
          }
#endif
     }
     return(value);
}

void
take_credits(long amount)         /* the user bets                         */
{
     FILE *fp;

     if (amount <= 0) {
          return;
     }
     if (use_credits) {
          if (use_log) {
               if ((fp=fopen(LOGFILE,"at")) != NULL) {
                    fprintf(fp,"%s %s: %s bet %ld credits.  Had %ld before the deduction.\n",
                            ncdate(today()),nctime(now()),usaptr->userid,
                            amount,usaptr->creds);
                    fclose(fp);
               }
          }
          rdedcrd(amount,1);
     }
     else {
          USER.credits-=amount;
     }
     USER.wagered+=amount;
     total_bet+=amount;
     ever_bet+=amount;
     save_totals();
}

void
pay_credits(long amount)          /* the user wins                         */
{
     FILE *fp;

     if (amount <= 0) {
          return;
     }
     if (use_credits) {
          if (use_log) {
               if ((fp=fopen(LOGFILE,"at")) != NULL) {
                    fprintf(fp,"%s %s: %s won %ld credits.  Had %ld before this post.\n",
                            ncdate(today()),nctime(now()),usaptr->userid,
                            amount,usaptr->creds);
                    fclose(fp);
               }
          }
          crdusr(usaptr->userid,l2as(amount),0,0);
     }
     else {
          USER.credits+=amount;
     }
     USER.won+=amount;
     total_won+=amount;
     ever_won+=amount;
     save_totals();
}

#ifdef GCWINNT
GBOOL
#else
int
#endif
can_afford(long amount)           /* does he have as many credits?         */
{
     if (use_credits) {
          return(rtstcrd(amount));
     }
     return(USER.credits >= amount);
}

void
blackjack_cleanup(void)           /* midnight: show and clear the totals   */
{
     shocst("Video BlackJack","IN: %ld  OUT: %ld",total_bet,total_won);
     total_bet=0;
     total_won=0;
     save_totals();
}

void
save_totals(void)                 /* write the totals to their file        */
{
     FILE *fp;

     if ((fp=fopen(TOTALS,"wt")) != NULL) {
          fprintf(fp,"%ld\n%ld\n%ld\n%ld\n",total_bet,total_won,ever_bet,ever_won);
          fclose(fp);
     }
}

void
take_bet(void)                    /* the user typed his bet: deal          */
{
     int card;
     long bet;

     if (margc == 0) {
          clear_area(TEXTAREA);
          prfmsg(usrptr->substt=ENTERBET,l2as(my_credits()));
          return;
     }
     bet=atol(margv[0]);
     if (bet == 0 && use_credits) {
          clear_area(TEXTAREA);
          prfmsg(usrptr->substt=ENTERBET,l2as(my_credits()));
          return;
     }
     if (bet < bet_min) {
          clear_area(TEXTAREA);
          prfmsg(MIN,bet_min);
          prfmsg(usrptr->substt=ENTERBET,l2as(my_credits()));
          return;
     }
     if (bet > bet_max) {
          clear_area(TEXTAREA);
          prfmsg(MAX,bet_max);
          prfmsg(usrptr->substt=ENTERBET,l2as(my_credits()));
          return;
     }
     if (!can_afford(bet)) {
          clear_area(TEXTAREA);
          prfmsg(NOTNUF1);
          prfmsg(usrptr->substt=ENTERBET,l2as(my_credits()));
          return;
     }
     HAND.bet=bet;
     take_credits(bet);
     clear_area(YOURAREA);
     clear_area(DEALAREA);
     clear_area(TEXTAREA);
     outprf(usrnum);
     go_to(YOURROW,YOURCOL);
     card=draw_card(TABLE.shoe);
     add_card(&HAND,card);
     print_card(BLUE,card);
     outprf(usrnum);
     go_to(DEALROW,DEALCOL+1);
     card=draw_card(TABLE.shoe);
     add_card(&DEALER,card);
     print_card(BLUE,card);
     outprf(usrnum);
     go_to(YOURROW+1,YOURCOL+2);
     card=draw_card(TABLE.shoe);
     add_card(&HAND,card);
     print_card(RED,card);
     go_to(DEALROW,37);
     card=draw_card(TABLE.shoe);
     add_card(&DEALER,card);
     print_card(FACEDOWN,card);
#ifdef GCWINNT
     if (hand_total(&DEALER) == TWENTYONE) {
#else
     if (hand_total(&DEALER) == TWENTYONE || hand_total(&HAND) == TWENTYONE) {
#endif
          play_dealer();
#ifdef GCWINNT
          return;
#endif
     }
#ifdef GCWINNT
     if (hand_total(&HAND) == TWENTYONE) {
          play_dealer();
          return;
#else
     else {
          ask_play();
#endif
     }
#ifdef GCWINNT
     ask_play();
#endif
}

void
ask_play(void)                    /* ask what to do with the current hand  */
{
     go_to(YOURROW+1,CURRENT*HANDWIDE+YOURCOL+2);
     clear_area(TEXTAREA);
     prfmsg(HIT);
     bjptr->can_split=0;
     if (HAND.count == 2 && can_afford(HAND.bet)) {
          prfmsg(DOUBLE);
          if (HAND.cards[0]%SUITSIZ == HAND.cards[1]%SUITSIZ) {
               prfmsg(SPLIT);
               bjptr->can_split=1;
          }
     }
     prfmsg(STAY);
     prfmsg(SET,CURRENT+1,l2as(HAND.bet));
     prfmsg(usrptr->substt=CHOOSE);
}

void
hit_hand(void)                    /* one more card                         */
{
     int card;

     go_to(HAND.count+YOURROW,CURRENT*HANDWIDE+HAND.count*2+YOURCOL);
     card=draw_card(TABLE.shoe);
     add_card(&HAND,card);
     print_card(abs(HAND.count%2-1),card);
     if (hand_total(&HAND) > TWENTYONE) {
          clear_area(TEXTAREA);
          next_hand();
     }
     else {
          bjptr->can_split=0;
          prfmsg(SET,CURRENT+1,l2as(HAND.bet));
          ask_play();
     }
}

void
double_bet(void)                  /* double the bet, for one more card     */
{
     int card;

     bjptr->can_split=0;
     if (can_afford(HAND.bet)) {
          take_credits(HAND.bet);
          HAND.bet*=2;
          card=draw_card(TABLE.shoe);
          add_card(&HAND,card);
          go_to(YOURROW+2,CURRENT*HANDWIDE+YOURCOL+4);
          print_card(BLUE,card);
          next_hand();
     }
}

void
play_dealer(void)                 /* the dealer plays, and the round ends  */
{
     int alive;
     int i;
     long won;
     int style;

     alive=0;
     clear_area(LINEAREA);
     prfmsg(DEALERS);
     clear_area(TEXTAREA);
     go_to(DEALROW,37);
     print_card(NOCARD,0);
     go_to(DEALROW,DEALCOL+CARDWIDE);
     print_card(RED,DEALER.cards[1]);
     for (i=0 ; i < TABLE.numhands ; i++) {
          if (hand_total(&TABLE.hands[i]) == TWENTYONE && TABLE.hands[i].count == 2
           && TABLE.numhands == 1) {
               break;
          }
          if (hand_total(&TABLE.hands[i]) <= TWENTYONE) {
               alive=1;
          }
     }
     if (alive) {
          while (hand_total(&DEALER) < DEALERMIN) {
               go_to(DEALROW,DEALER.count*CARDWIDE+DEALCOL);
               add_card(&DEALER,draw_card(TABLE.shoe));
               if (DEALER.count%2 == 0) {
                    style=RED;
               }
               else {
                    style=BLUE;
               }
               print_card(style,DEALER.cards[DEALER.count-1]);
          }
     }
     if (cards_left(TABLE.shoe) < RESHUFFLE) {
#ifdef GCWINNT
          bjptr->shuffled=0;
#else
          TABLE.shuffled=0;
#endif
     }
     clear_area(LINEAREA);
     prfmsg(DEALERH,hand_total(&DEALER));
     won=settle_bets();
     if (!use_credits) {
          prfmsg(YOUWIN);
     }
     else if (won == 0) {
          prfmsg(YOULOST);
     }
     else {
          prfmsg(YOUWON,l2as(won));
     }
     usrptr->substt=YOUWIN;
}

void
next_hand(void)                   /* the current hand is done              */
{
     int card;

     CURRENT++;
     if (CURRENT >= TABLE.numhands) {
          play_dealer();
     }
     else {
          card=draw_card(TABLE.shoe);
          add_card(&HAND,card);
          go_to(YOURROW+1,CURRENT*HANDWIDE+YOURCOL+2);
          print_card(RED,card);
          ask_play();
     }
}

void
split_hand(void)                  /* make two hands of a pair              */
{
     int card;

     go_to(YOURROW+1,CURRENT*HANDWIDE+YOURCOL+2);
     print_card(NOCARD,0);
     if (can_afford(HAND.bet)) {
          take_credits(HAND.bet);
          NEXTHAND.bet=HAND.bet;
          TABLE.numhands++;
          NEXTHAND.cards[0]=HAND.cards[1];
          NEXTHAND.count=1;
          HAND.count=1;
          go_to(YOURROW,(CURRENT+1)*HANDWIDE+YOURCOL);
          print_card(BLUE,NEXTHAND.cards[0]);
          card=draw_card(TABLE.shoe);
          add_card(&HAND,card);
          go_to(YOURROW+1,CURRENT*HANDWIDE+YOURCOL+2);
          print_card(RED,card);
          ask_play();
     }
}

long
settle_bets(void)                 /* pay the hands that won                */
{                                 /*   returns the credits paid            */
     int i;
     long won;
     int dealer;
     int total;

     won=0;
     dealer=hand_total(&DEALER);
     for (i=0 ; i < TABLE.numhands ; i++) {
          total=hand_total(&TABLE.hands[i]);
          if (total <= TWENTYONE) {
               if (total == dealer) {
                    won+=TABLE.hands[i].bet;
               }
               else if (total == TWENTYONE && TABLE.hands[i].count == 2) {
                    won+=TABLE.hands[i].bet*2+TABLE.hands[i].bet/2;
               }
               else if (dealer > TWENTYONE || total > dealer) {
                    won+=TABLE.hands[i].bet*2;
               }
          }
     }
     pay_credits(won);
     return(won);
}

long
my_credits(void)                  /* the credits the user has              */
{
     if (use_credits) {
          return(usaptr->creds);
     }
     return(USER.credits);
}

void
load_user(void)                   /* read the user's record, or create it  */
{
     dfaSetBlk(user_file);
     if (!dfaQueryEQ(usaptr->userid,BYUSER)) {
          memset(&USER,0,sizeof(struct bjuser));
          strcpy(USER.userid,usaptr->userid);
          dfaInsert(&USER);
     }
     dfaAbsRec(&USER,BYUSER);
     if (!use_credits && USER.credits < bet_max*STAKES) {
          USER.credits=bet_max*STAKES;
          dfaUpdate(&USER);
     }
}

void
save_user(void)                   /* write the user's record               */
{
     dfaSetBlk(user_file);
     if (sameas(USER.userid,usaptr->userid) && dfaAcqEQ(NULL,usaptr->userid,BYUSER)) {
          USER.percent=0;
          if (USER.wagered != 0) {
               USER.percent=USER.won*100/USER.wagered;
          }
          dfaUpdate(&USER);
     }
}

void
show_scores(void)                 /* the users with the best percentage    */
{
     int count;

     count=0;
     prfmsg(SHOHIGH);
     if (dfaQueryHI(BYPERCENT)) {
          do {
               dfaAbsRec(&record,BYPERCENT);
               prfmsg(HIGH,count+5,count+1,record.userid,l2as(record.won),
                      l2as(record.wagered),l2as(record.percent));
               count++;
               if (count == NUMSCORES) {
                    break;
               }
          } while (dfaQueryPR());
     }
}

void
blackjack_hangup(void)            /* a user hung up                        */
{
     if (usrptr->state == blackjack_state) {
          save_user();
     }
}

#include "license.h"
