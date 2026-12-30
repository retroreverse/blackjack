#ifdef GCWINNT
/***************************************************************************
 *                                                                         *
 *   BJAGENT.C                                                             *
 *                                                                         *
 *   Video BlackJack 3.00 for Worldgroup 3 (NT), by Tessier                *
 *   Technologies: the agent for the Windows client, and the rules that    *
 *   it shares with the game for terminals.                                *
 *                                                                         *
 ***************************************************************************/
#else
/***************************************************************************
 *                                                                         *
 *   BJAGENT.C                                                             *
 *                                                                         *
 *   Video BlackJack 3.00 for Worldgroup 3 (DOS), by Tessier               *
 *   Technologies: the agent for the Windows client, and the rules that    *
 *   it shares with the game for terminals.                                *
 *                                                                         *
 ***************************************************************************/
#endif

#include "gcomm.h"
#include "majorbbs.h"
#include "cvtapi.h"
#include "gcsp.h"
#include "gcspsrv.h"
#include "ttibj.h"
#include "blakjack.h"

#define APPID     "TTIBJ"
#define NOFUNDS   "NOCREDS"       /* answer: not enough credits            */
#define YES       (-1)            /* "True" of the client program          */
#define NO        0
#define NAMELEN   (UIDSIZ-1)      /* the client has no terminators         */
#define TEXTLEN   200             /* longest text about a hand             */
#define PRIORITY  3               /* of what we send unasked               */
#define ACE       1               /* card_value() of an ace                */

struct client {                   /* a user of the client                  */
#ifdef GCWINNT
     GBOOL playing;               /*   1 = in the middle of a round        */
#else
     int playing;                 /*   1 = in the middle of a round        */
#endif
     struct table table;
#ifdef GCWINNT
     GBOOL shuffled;              /*   1 = the shoe is ready               */
     GBOOL loaded;                /*   1 = his record has been read        */
     GBOOL waiting;               /*   1 = has to answer about insurance   */
#else
     int loaded;                  /*   1 = his record has been read        */
     int waiting;                 /*   1 = has to answer about insurance   */
#endif
};

struct cliinfo {                  /* the rules, for the client             */
     long bet_min;                /*   smallest bet                        */
     long bet_max;                /*   largest bet                         */
#ifdef GCWINNT
     SHORT use_credits;           /*   YES = credits of the system         */
     SHORT is_sysop;              /*   YES = may see totals and log        */
#else
     int use_credits;             /*   YES = credits of the system         */
     int is_sysop;                /*   YES = may see totals and log        */
#endif
};

struct cliscore {                 /* a high score, for the client          */
     char userid[NAMELEN];
     long wagered;
     long won;
#ifdef GCWINNT
     SHORT percent;
#else
     int percent;
#endif
};

struct clitotals {                /* the totals, for the client            */
     long total_bet;
     long total_won;
     long ever_bet;
     long ever_won;
};

void EXPORT __csbj(void);
void agent_read(int direction,struct saunam *dpknam);
void agent_write(struct saunam *dpknam,USHORT length,void *value);
void agent_done(void);
void agent_abort(void);
void client_insure(char *request);
void client_deal(long bet);
void client_hit(void);
void check_bust(void);
void client_next(void);
void client_finish(void);
int card_value(int card);
void client_double(void);
void client_split(void);
long client_settle(void);
void client_drop(void);
void client_stay(void);
void send_hand(char *request);
void send_scores(void);
void send_log(void);
void load_client(void);

struct flddef cliinfoFDA[] = {    /* struct cliinfo                        */
     {CVTFLD_LONG,2,fldoff(cliinfo,bet_min),NULL},
     {CVTFLD_SHORT,2,fldoff(cliinfo,use_credits),NULL},
     {CVTFLD_END,0,0,NULL}
};

struct flddef cliscoreFDA[] = {   /* struct cliscore                       */
     {CVTFLD_CHAR,NAMELEN,fldoff(cliscore,userid),NULL},
     {CVTFLD_LONG,2,fldoff(cliscore,wagered),NULL},
     {CVTFLD_SHORT,1,fldoff(cliscore,percent),NULL},
     {CVTFLD_END,0,0,NULL}
};

struct flddef cliscoresFDA[] = {  /* any number of them                    */
     {CVTFLD_STRUCT,0,0,cliscoreFDA},
     {CVTFLD_END,0,0,NULL}
};

struct agent blackjack_agent = {  /* client/server agent                   */
     APPID,
     agent_read,
     agent_write,
     agent_done,
     agent_abort
};

struct cliinfo info;              /* the rules to send                     */
struct cliscore scores[NUMSCORES+1];/* high scores, then the user's        */
struct clitotals totals;          /* the totals to send                    */
struct client *clients;           /* what each user of the client does     */
char *client_key;                 /* option CSKEY                          */

#define CLIENT    (clients[usrnum])
#define TABLE     (CLIENT.table)
#define DEALER    (TABLE.dealer)
#define CURRENT   (TABLE.current)
#define HAND      (TABLE.hands[CURRENT])
#define NEXTHAND  (TABLE.hands[CURRENT+1])
#define LASTHAND  (TABLE.hands[TABLE.numhands-1])
#define USER      (users[usrnum])

void EXPORT
__csbj(void)                      /* nothing to do: BLAKJACK.C calls       */
{                                 /*   client_init()                       */
}

void
client_init(void)                 /* start the agent up                    */
{
     register_agent(&blackjack_agent);
     clients=(struct client *)alczer(nterms*sizeof(struct client));
     client_key=stgopt(CSKEY);
     hook_disconnect(client_drop);
}

void
agent_read(int direction,struct saunam *dpknam)
{                                 /* read requests of the client           */
     char *request;

#ifdef GCWINNT
     if (!is_registered() || !stdchk(client_key) || direction != 0) {
          rejectreq();
          return;
     }
     request=cnvs2d(dpknam);
     if (sameas("sau:double",request)) {
          client_double();
          return;
     }
     if (sameas("sau:stay",request)) {
          client_stay();
          return;
     }
     if (sameas("sau:highsc",request)) {
          send_scores();
          return;
     }
     if (sameas(request,"sau:getsts") && hasmkey(SYSOPK)) {
          totals.total_bet=total_bet;
          totals.total_won=total_won;
          totals.ever_bet=ever_bet;
          totals.ever_won=ever_won;
          rsp2read(NULL,sizeof(totals),&totals,longsFDA);
          return;
     }
     if (sameas(request,"sauf:getlog") && hasmkey(SYSOPK)) {
          send_log();
          return;
     }
     if (sameas(request,"sau:creds")) {
          load_client();
          sprintf(rsptmp,"%ld",my_credits());
          rsp2read(NULL,-1,rsptmp,NULL);
          return;
     }
     if (sameto("sau:reahan",request)) {
          send_hand(request);
          return;
     }
     if (sameas("sau:sysop",request)) {
          sprintf(rsptmp,"%hd",hasmkey(SYSOPK) ? YES : NO);
          rsp2read(NULL,-1,rsptmp,NULL);
          return;
     }
     if (sameas("sau:split",request)) {
          client_split();
          return;
     }
     if (sameas("sa:info betmin",request)) {
          sprintf(rsptmp,"%ld",bet_min);
          rsp2read(NULL,-1,rsptmp,NULL);
          return;
     }
     if (sameas("sa:info betmax",request)) {
          sprintf(rsptmp,"%ld",bet_max);
          rsp2read(NULL,-1,rsptmp,NULL);
          return;
     }
     if (sameas("sa:info",request)) {
          memset(&info,0,sizeof(info));
          info.bet_min=bet_min;
          info.bet_max=bet_max;
          info.use_credits=use_credits ? YES : NO;
          info.is_sysop=hasmkey(SYSOPK) ? YES : NO;
          rsp2read(NULL,sizeof(info),&info,cliinfoFDA);
          return;
     }
     if (sameas("sa:info usecrd",request)) {
          sprintf(rsptmp,"%hd",use_credits ? YES : NO);
          rsp2read(NULL,-1,rsptmp,NULL);
          return;
     }
     if (sameas("sau:exitme",request)) {
          client_drop();
          rejectreq();
          return;
     }
     if (sameto("sau:buyins",request)) {
          client_insure(request);
          return;
     }
     if (sameas("sau:hitme",request)) {
          client_hit();
          return;
#else
     if (is_registered() && stdchk(client_key) && direction == 0) {
          request=cnvs2d(dpknam);
          if (sameas("sau:double",request)) {
               client_double();
               return;
          }
          if (sameas("sau:stay",request)) {
               client_stay();
               return;
          }
          if (sameas("sau:highsc",request)) {
               send_scores();
               return;
          }
          if (sameas(request,"sau:getsts") && hasmkey(SYSOPK)) {
               totals.total_bet=total_bet;
               totals.total_won=total_won;
               totals.ever_bet=ever_bet;
               totals.ever_won=ever_won;
               rsp2read(NULL,sizeof(totals),&totals,longsFDA);
               return;
          }
          if (sameas(request,"sauf:getlog") && hasmkey(SYSOPK)) {
               send_log();
               return;
          }
          if (sameas(request,"sau:creds")) {
               load_client();
               sprintf(rsptmp,"%ld",my_credits());
               rsp2read(NULL,-1,rsptmp,NULL);
               return;
          }
          if (sameto("sau:reahan",request)) {
               send_hand(request);
               return;
          }
          if (sameas("sau:sysop",request)) {
               sprintf(rsptmp,"%hd",hasmkey(SYSOPK) ? YES : NO);
               rsp2read(NULL,-1,rsptmp,NULL);
               return;
          }
          if (sameas("sau:split",request)) {
               client_split();
               return;
          }
          if (sameas("sa:info betmin",request)) {
               sprintf(rsptmp,"%ld",bet_min);
               rsp2read(NULL,-1,rsptmp,NULL);
               return;
          }
          if (sameas("sa:info betmax",request)) {
               sprintf(rsptmp,"%ld",bet_max);
               rsp2read(NULL,-1,rsptmp,NULL);
               return;
          }
          if (sameas("sa:info",request)) {
               memset(&info,0,sizeof(info));
               info.bet_min=bet_min;
               info.bet_max=bet_max;
               info.use_credits=use_credits ? YES : NO;
               info.is_sysop=hasmkey(SYSOPK) ? YES : NO;
               rsp2read(NULL,sizeof(info),&info,cliinfoFDA);
               return;
          }
          if (sameas("sa:info usecrd",request)) {
               sprintf(rsptmp,"%hd",use_credits ? YES : NO);
               rsp2read(NULL,-1,rsptmp,NULL);
               return;
          }
          if (sameas("sau:exitme",request)) {
               client_drop();
               rejectreq();
               return;
          }
          if (sameto("sau:buyins",request)) {
               client_insure(request);
               return;
          }
          if (sameas("sau:hitme",request)) {
               client_hit();
               return;
          }
#endif
     }
     rejectreq();
}

void
agent_write(struct saunam *dpknam,USHORT length,void *value)
{                                 /* write requests of the client          */
     char *request;

#ifdef GCWINNT
     if (!is_registered() || !stdchk(client_key)) {
          rejectreq();
          return;
     }
     request=cnvs2d(dpknam);
     if (length > 0 && sameas("sau:newcrd",request)) {
          client_deal(atol(value));
          return;
#else
     if (is_registered() && stdchk(client_key)) {
          request=cnvs2d(dpknam);
          if (length > 0 && sameas("sau:newcrd",request)) {
               client_deal(atol(value));
               return;
          }
#endif
     }
     rejectreq();
}

void
agent_done(void)                  /* a file is through: nothing to do      */
{
}

void
agent_abort(void)                 /* a request was aborted                 */
{
}

void
client_insure(char *request)      /* "buyins YES": insure the hand or not  */
{
     strcpy(input,request);
     parsin();
#ifdef GCWINNT
     if (margc != 2) {
          rejectreq();
          return;
     }
     if (CLIENT.playing == 0) {
          rejectreq();
          return;
     }
     if (HAND.count != 2 || HAND.insured != 0) {
          rejectreq();
          return;
     }
     if (card_value(DEALER.cards[1]) != ACE) {
#else
     if (margc != 2 || CLIENT.playing == 0 || HAND.count != 2 || HAND.insured != 0
      || card_value(DEALER.cards[1]) != ACE) {
#endif
          rejectreq();
          return;
     }
     if (sameas(margv[1],"YES")) {
          if (!can_afford(HAND.bet/2)) {
               strcpy(rsptmp,NOFUNDS);
               rsp2read(NULL,-1,rsptmp,NULL);
               return;
          }
          take_credits(HAND.bet/2);
          HAND.insured=1;
     }
     if (hand_total(&DEALER) == TWENTYONE) {
          rsp2read(NULL,-1,spr("%d\t1",-1),NULL);
          client_finish();
     }
     else {
          rsp2read(NULL,-1,spr("%d",-1),NULL);
          CLIENT.waiting=0;
     }
}

void
client_deal(long bet)             /* "newcrd": deal a new round            */
{
     int first;
     int hidden;
     int second;
     int open;

     if (CLIENT.playing) {
          rejectreq();
          return;
     }
     load_client();
#ifdef GCWINNT
     if (CLIENT.shuffled == 0) {
#else
     if (TABLE.shuffled == 0) {
#endif
          shuffle(TABLE.shoe);
#ifdef GCWINNT
          CLIENT.shuffled=1;
#else
          TABLE.shuffled=1;
#endif
     }
     if (bet_min > bet || bet_max < bet || bet%2 != 0) {
          rejectreq();
          return;
     }
     if (!can_afford(bet)) {
          strcpy(rsptmp,NOFUNDS);
          rsp2write(0,-1,rsptmp,NULL);
          return;
     }
     take_credits(bet);
     memset(&DEALER,0,sizeof(struct hand));
     memset(TABLE.hands,0,sizeof(struct hand)*MAXHANDS);
     CLIENT.playing=1;
     CURRENT=0;
     TABLE.numhands=1;
     CLIENT.waiting=0;
     HAND.bet=bet;
     first=draw_card(TABLE.shoe);
     add_card(&HAND,first);
     hidden=draw_card(TABLE.shoe);
     add_card(&DEALER,hidden);
     second=draw_card(TABLE.shoe);
     add_card(&HAND,second);
     open=draw_card(TABLE.shoe);
     add_card(&DEALER,open);
     sprintf(rsptmp,"%d\t%d\t%d\t%d",first,second,open,hand_total(&HAND));
     rsp2write(1,-1,rsptmp,NULL);
     if (hand_total(&HAND) == TWENTYONE) {
          client_finish();
     }
     if (card_value(DEALER.cards[1]) == ACE) {
          CLIENT.waiting=1;
     }
}

void
add_card(struct hand *hand,int card)/* put a card into a hand              */
{
     hand->cards[hand->count++]=card;
}

int
draw_card(int *shoe)              /* take a card, 1 to CARDS               */
{
     int card;

     do {
          card=random(CARDS);
     } while (shoe[card] >= DECKS);
     shoe[card]++;
     return(card+1);
}

void
shuffle(int *shoe)                /* put all cards back                    */
{
#ifdef GCWINNT
                                  /* Original: too long by half, it clears */
                                  /*   two of the player's hands as well   */
     memset(shoe,0,CARDS*DECKS*sizeof(SHORT));
#else
                                  /* Original: DECKS times too long, it    */
                                  /*   clears the player's hands as well   */
     memset(shoe,0,CARDS*DECKS*sizeof(int));
#endif
     if (usrptr->flags&ISGCSU) {
          cnvd2s(spr("sa=%s;:shuffle",APPID),namtmp);
          if (qroom(usrnum,PRIORITY)) {
               senddpk(usrnum,APPID,PRIORITY,namtmp,0,"",NULL);
          }
     }
}

void
client_hit(void)                  /* "hitme": one more card                */
{
     int card;

     if (CLIENT.playing == 0 || CLIENT.waiting != 0) {
          rejectreq();
          return;
     }
     card=draw_card(TABLE.shoe);
     add_card(&HAND,card);
     sprintf(rsptmp,"%d\t%d",card,hand_total(&HAND));
     rsp2read(NULL,-1,rsptmp,NULL);
     check_bust();
}

void
check_bust(void)                  /* the hand is done if it is too high    */
{
     if (hand_total(&HAND) > TWENTYONE) {
          client_next();
     }
}

void
client_next(void)                 /* the current hand is done              */
{
     int card;
     char text[TEXTLEN];

     CURRENT++;
     if (CURRENT >= TABLE.numhands) {
          client_finish();
     }
     else {
          cnvd2s(spr("sa=%s;:nexthand",APPID),namtmp);
          card=draw_card(TABLE.shoe);
          add_card(&HAND,card);
          sprintf(text,"%d\t%d\t%d",HAND.cards[0],card,hand_total(&HAND));
          if (qroom(usrnum,PRIORITY)) {
               senddpk(usrnum,APPID,PRIORITY,namtmp,-1,text,NULL);
          }
     }
}

void
client_finish(void)               /* the dealer plays, and the round ends  */
{
     int i;
#ifdef GCWINNT
     GBOOL alive;
#else
     int alive;
#endif
     char text[TEXTLEN];

     alive=0;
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
               add_card(&DEALER,draw_card(TABLE.shoe));
          }
     }
     memset(text,0,TEXTLEN);
     for (i=0 ; i < DEALER.count ; i++) {
          stlcat(text,spr("%d\t",DEALER.cards[i]),TEXTLEN);
     }
     stlcat(text,spr("%d\t%ld",hand_total(&DEALER),client_settle()),TEXTLEN);
     cnvd2s(spr("sa=%s;:finhand",APPID),namtmp);
     if (qroom(usrnum,PRIORITY)) {
          senddpk(usrnum,APPID,PRIORITY,namtmp,-1,text,NULL);
     }
     if (cards_left(TABLE.shoe) < RESHUFFLE) {
#ifdef GCWINNT
          CLIENT.shuffled=0;
#else
          TABLE.shuffled=0;
#endif
     }
     CLIENT.playing=0;
}

int
cards_left(int *shoe)             /* how many cards are not dealt          */
{
     int i;
     int left;

     left=0;
     for (i=0 ; i < CARDS ; i++) {
          left+=DECKS-shoe[i];
     }
     return(left);
}

int
hand_total(struct hand *hand)     /* what a hand counts                    */
{
     int i;
     int total;
     int aces;
     int value;

     total=0;
     aces=0;
     for (i=0 ; i < hand->count ; i++) {
          value=card_value(hand->cards[i]);
          if (value == ACE) {
               aces++;
          }
          total+=value;
     }
     while (aces) {
#ifdef GCWINNT
          if (total+10 <= TWENTYONE) {
               total+=10;
               aces--;
          }
          else {
#else
          if (total+10 > TWENTYONE) {
#endif
               break;
          }
#ifndef GCWINNT
          total+=10;
          aces--;
#endif
     }
     return(total);
}

int
card_value(int card)              /* what a card counts, 1 for an ace      */
{
     int value;

     value=(card-1)%SUITSIZ+1;
     if (value >= 10) {
          value=10;
     }
     return(value);
}

void
client_double(void)               /* "double": double the bet, for a card  */
{
     int card;

     if (CLIENT.playing == 0 || CLIENT.waiting != 0 || HAND.count != 2) {
          rejectreq();
          return;
     }
     if (!can_afford(HAND.bet)) {
          rsp2read(NULL,-1,strcpy(rsptmp,NOFUNDS),NULL);
          return;
     }
     take_credits(HAND.bet);
     HAND.bet*=2;
     card=draw_card(TABLE.shoe);
     add_card(&HAND,card);
     sprintf(rsptmp,"%d\t%d",card,hand_total(&HAND));
     if (TABLE.numhands > 1 && TABLE.numhands != CURRENT+1) {
          strcat(rsptmp,"\t");
     }
     rsp2read(NULL,-1,rsptmp,NULL);
     client_next();
}

void
client_split(void)                /* "split": make two hands of a pair     */
{
     int card;

     if (CLIENT.playing == 0 || CLIENT.waiting != 0) {
          rejectreq();
          return;
     }
     if (HAND.count != 2 || (HAND.cards[0]-1)%SUITSIZ != (HAND.cards[1]-1)%SUITSIZ) {
          rejectreq();
          return;
     }
     if (!can_afford(HAND.bet)) {
          rsp2read(NULL,-1,strcpy(rsptmp,NOFUNDS),NULL);
          return;
     }
     take_credits(HAND.bet);
     NEXTHAND.bet=HAND.bet;
     TABLE.numhands++;
     LASTHAND.cards[0]=HAND.cards[1];
     LASTHAND.count=1;
     HAND.count=1;
     card=draw_card(TABLE.shoe);
     add_card(&HAND,card);
     sprintf(rsptmp,"%d\t%d",card,hand_total(&HAND));
     rsp2read(NULL,-1,rsptmp,NULL);
}

long
client_settle(void)               /* pay the hands that won                */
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
               else if (TABLE.hands[i].insured && DEALER.count == 2
                && dealer == TWENTYONE) {
                    won+=TABLE.hands[i].bet;
                    won+=TABLE.hands[i].bet/2;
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

void
client_drop(void)                 /* the user has left                     */
{
     if (CLIENT.loaded) {
          save_user();
     }
     memset(&CLIENT,0,sizeof(struct client));
}

void
client_stay(void)                 /* "stay": no more cards for this hand   */
{
     rejectreq();
     if (CLIENT.playing != 0 && CLIENT.waiting == 0) {
          client_next();
     }
}

void
send_hand(char *request)          /* "reahan n": send the player's hand n  */
{
     int number;
     int i;

     if (CLIENT.playing == 0 && TABLE.numhands == 0) {
          rejectreq();
          return;
     }
     strcpy(input,request);
     parsin();
     if (margc != 2) {
          rejectreq();
          return;
     }
     number=atol(margv[1]);
     number--;
     if (number < 0 || number >= TABLE.numhands) {
          rejectreq();
          return;
     }
     rsptmp[0]='\0';
     for (i=0 ; i < TABLE.hands[number].count ; i++) {
          stlcat(rsptmp,spr("%d\t",TABLE.hands[number].cards[i]),MAXDPKV);
     }
     stlcat(rsptmp,spr("%d",hand_total(&TABLE.hands[number])),MAXDPKV);
     rsp2read(NULL,-1,rsptmp,NULL);
}

void
send_scores(void)                 /* "highsc": send the high scores        */
{
     int count;

     count=0;
     dfaSetBlk(user_file);
     memset(scores,0,sizeof(scores));
     if (dfaQueryHI(BYPERCENT)) {
          do {
               dfaAbsRec(&record,BYPERCENT);
               c2bcpy(scores[count].userid,record.userid,NAMELEN);
               scores[count].wagered=record.wagered;
               scores[count].won=record.won;
               scores[count].percent=record.percent;
               count++;
               if (count == NUMSCORES) {
                    break;
               }
          } while (dfaQueryPR());
     }
     load_client();
     c2bcpy(scores[NUMSCORES].userid,usaptr->userid,NAMELEN);
     scores[NUMSCORES].wagered=USER.wagered;
     scores[NUMSCORES].won=USER.won;
     scores[NUMSCORES].percent=USER.percent;
     rsp2read(NULL,sizeof(scores),scores,cliscoresFDA);
}

void
send_log(void)                    /* "getlog": send the log                */
{
     struct ffblk fb;

     if (fnd1st(&fb,LOGFILE,0)) {
          rsp2read(NULL,-1,LOGFILE,NULL);
     }
     else {
          rejectreq();
     }
}

void
load_client(void)                 /* read the user's record, once          */
{
     if (!CLIENT.loaded) {
          load_user();
          CLIENT.loaded=1;
     }
}
