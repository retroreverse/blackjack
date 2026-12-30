#ifdef GCWINNT
/***************************************************************************
 *                                                                         *
 *   BLAKJACK.H                                                            *
 *                                                                         *
 *   Video BlackJack 3.00 for Worldgroup 3 (NT): what BLAKJACK.C, the      *
 *   game for terminals, and BJAGENT.C, the agent for the Windows client,  *
 *   share.                                                                *
 *                                                                         *
 ***************************************************************************/
#else
/***************************************************************************
 *                                                                         *
 *   BLAKJACK.H                                                            *
 *                                                                         *
 *   Video BlackJack 3.00 for Worldgroup 3 (DOS): what BLAKJACK.C, the     *
 *   game for terminals, and BJAGENT.C, the agent for the Windows client,  *
 *   share.                                                                *
 *                                                                         *
 ***************************************************************************/
#endif

#define CARDS     52              /* cards of a deck                       */
#define SUITSIZ   13              /* cards of a suit                       */
#define DECKS     3               /* decks in the shoe                     */
#define HANDCARDS 10              /* room for the cards of a hand          */
#define MAXHANDS  12              /* room for the hands of a player        */
#define TWENTYONE 21              /* the best total                        */
#define DEALERMIN 17              /* the dealer draws below this total     */
#define RESHUFFLE 39              /* shuffle when fewer cards are left     */
#define STAKES    3               /* free credits: this many maximum bets  */
#define NUMSCORES 10              /* high scores shown                     */
#define BYUSER    0               /* key of the user file: user-id         */
#define BYPERCENT 3               /* key of the user file: percentage won  */

#define LOGFILE   "TTIBJ.LOG"     /* the log of all transactions           */

struct hand {                     /* a hand of the player or the dealer    */
     long bet;                    /*   credits on it                       */
     int cards[HANDCARDS];        /*   its cards, 1 to CARDS               */
     int count;                   /*   number of cards                     */
     int insured;                 /*   1 = has insurance (client only)     */
};

struct table {                    /* the table of one player               */
     int shoe[CARDS];             /*   how many of each card are dealt     */
     struct hand hands[MAXHANDS]; /*   the player's hands                  */
     struct hand dealer;          /*   the dealer's hand                   */
     int numhands;                /*   hands in play, more after a split   */
     int current;                 /*   the hand that is played now         */
#ifndef GCWINNT
     int shuffled;                /*   1 = the shoe is ready               */
#endif
};

struct bjuser {                   /* record of TTIBJ2.DAT                  */
     long wagered;                /*   credits bet                         */
     long won;                    /*   credits won                         */
     long percent;                /*   won, in percent of the bets (key 3) */
     long credits;                /*   credits, if not those of the system */
     char userid[UIDSIZ];         /*   user-id (key 0)                     */
};

                                  /* BLAKJACK.C                            */
extern struct bjuser *users;      /*   the record of each user             */
extern struct bjuser record;      /*   a record for the high scores        */
extern DFAFILE *user_file;        /*   TTIBJ2.DAT                          */
extern long bet_min;              /*   option BETMIN                       */
extern long bet_max;              /*   option BETMAX                       */
extern long total_bet;            /*   credits bet since the last cleanup  */
extern long total_won;            /*   credits won since the last cleanup  */
extern long ever_bet;             /*   credits bet since the first start   */
extern long ever_won;             /*   credits won since the first start   */
#ifdef GCWINNT
extern GBOOL use_credits;         /*   option USECRD                       */
#else
extern int use_credits;           /*   option USECRD                       */
#endif

void take_credits(long amount);
void pay_credits(long amount);
#ifdef GCWINNT
GBOOL can_afford(long amount);
#else
int can_afford(long amount);
#endif
long my_credits(void);
void load_user(void);
void save_user(void);
#ifdef GCWINNT
GBOOL is_registered(void);
#else
int is_registered(void);
#endif

                                  /* BJAGENT.C                             */
void client_init(void);
void add_card(struct hand *hand,int card);
int draw_card(int *shoe);
void shuffle(int *shoe);
int cards_left(int *shoe);
int hand_total(struct hand *hand);
