/*
 *  eval_badugi.h: evaluator for badugi hands
 *
 * This program gives you software freedom; you can copy, convey,
 * propagate, redistribute and/or modify this program under the terms of
 * the GNU General Public License (GPL) as published by the Free Software
 * Foundation (FSF), either version 3 of the License, or (at your option)
 * any later version of the GPL published by the FSF.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program in a file in the toplevel directory called "GPLv3".
 * If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef __EVAL_BADUGI_H__
#define __EVAL_BADUGI_H__

#include "poker_defs.h"
#include "handval_low.h"

/*
 * A badugi hand is made of up to four cards, all of different ranks and
 * different suits. More cards beat fewer; with as many cards, the lowest
 * highest card wins, then the next one, and so on.
 *
 * The ace is the lowest card. Badeucey, which splits the pot with a 2-7 low,
 * is also played with the ace as the highest one: that is ace_high.
 *
 * As with the other low hands, a LOWER value is a better hand. The hand type
 * in it is how many cards are missing (0 for a badugi), and the cards follow,
 * highest first. They are ranks from StdDeck_Rank_2 up if ace_high, else
 * they start with the ace, as in LowHandVal. Never compare values that differ
 * in ace_high.
 */
#define Badugi_NCARDS(handval)  (4 - (int) HandVal_HANDTYPE(handval))

/*
 * Evaluate the best badugi hand in cards, however many there are (at least
 * one). The cards it is made of are stored in best, unless that is NULL.
 */
static inline HandVal
StdDeck_Badugi_EVAL( StdDeck_CardMask cards, int ace_high,
                     StdDeck_CardMask *best )
{
  uint32 suits[4], picked[4], best_picked[4] = { 0, 0, 0, 0 };
  uint32 ranks, best_ranks = 0;
  int i, n, best_n = 0, suit;

  suits[0] = StdDeck_CardMask_SPADES(cards);
  suits[1] = StdDeck_CardMask_CLUBS(cards);
  suits[2] = StdDeck_CardMask_DIAMONDS(cards);
  suits[3] = StdDeck_CardMask_HEARTS(cards);
  if (!ace_high)
    for (i = 0; i < 4; i++)
      suits[i] = Lowball_ROTATE_RANKS(suits[i]);

  /*
   * Go through every way to pick one card or none from each suit. picked[i]
   * is a single rank, or 0 for none, which comes last in each suit.
   */
#define Badugi_FIRST(s)  picked[s] = suits[s] & (0 - suits[s])
#define Badugi_NEXT(s)   \
  (picked[s] = (suits[s] & ~(picked[s] | (picked[s] - 1))), \
   picked[s] &= (0 - picked[s]))

  for (suit = 0; suit < 4; suit++)
    Badugi_FIRST(suit);
  for (;;) {
    ranks = picked[0] | picked[1] | picked[2] | picked[3];
    n = (picked[0] != 0) + (picked[1] != 0) + (picked[2] != 0) + (picked[3] != 0);
    /* Of two sets with as many ranks, the lower one is the lower number */
    if (nBitsTable[ranks] == n
        && (n > best_n || (n == best_n && ranks < best_ranks))) {
      best_n = n;
      best_ranks = ranks;
      for (i = 0; i < 4; i++)
        best_picked[i] = picked[i];
    }
    for (suit = 0; suit < 4; suit++) {
      if (picked[suit]) {
        Badugi_NEXT(suit);
        break;
      }
      Badugi_FIRST(suit);
    }
    if (suit == 4)
      break;
  }

#undef Badugi_FIRST
#undef Badugi_NEXT

  if (best) {
    if (!ace_high)
      for (i = 0; i < 4; i++)
        best_picked[i] = ((best_picked[i] >> 1)
                          | ((best_picked[i] & 1) << StdDeck_Rank_ACE));
    StdDeck_CardMask_RESET(*best);
    StdDeck_CardMask_SET_SPADES(*best, best_picked[0]);
    StdDeck_CardMask_SET_CLUBS(*best, best_picked[1]);
    StdDeck_CardMask_SET_DIAMONDS(*best, best_picked[2]);
    StdDeck_CardMask_SET_HEARTS(*best, best_picked[3]);
  }
  return HandVal_HANDTYPE_VALUE(4 - best_n) + topFiveCardsTable[best_ranks];
}

#endif
