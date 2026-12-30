/***************************************************************************
 *                                                                         *
 *   LICENSE.H                                                             *
 *                                                                         *
 *   BlackJack 3.00: the activation check, a part of BLAKJACK.C.           *
 *   DO NOT PUBLISH OR COMMIT this file.                                   *
 *                                                                         *
 ***************************************************************************/

#define KEYS      4
#define USED      3
#define FIRSTKEY  0
#define PRODUCT   3
#define MODULUS   100000007L
#define SPREAD    9
#define OFFSET    1
#define DIVISOR   2
#define LOWEST    101111112L

#ifdef GCWINNT
long keys[KEYS]={2176467L,6135727L,4383275L,43L};
#else
long keys[KEYS]={7279841L,2654168L,9821342L,59L};
#endif

#ifdef GCWINNT
GBOOL
#else
int
#endif
is_registered(void)               /* does the activation code fit?         */
{
     int i;
     unsigned long value;
     unsigned long factor;

     i=FIRSTKEY;
     value=atol(bturno);
     factor=value*keys[PRODUCT]%MODULUS%SPREAD+OFFSET;
     value/=DIVISOR;
     do {
          i++;
          value+=keys[i%USED];
     } while (value < LOWEST);
#ifdef GCWINNT
     return(value*factor == atol(activation));
#else
     if (value*factor == atol(activation)) {
          return(1);
     }
     return(0);
#endif
}
