/*
 *  eval_shortdeck.h: evaluator for short deck (6+) hold'em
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

#ifndef __EVAL_SHORTDECK_H__
#define __EVAL_SHORTDECK_H__

#include "poker_defs.h"
#include "inlines/eval.h"

/*
 * Short deck is played with the 36 cards from six to ace. A flush beats a
 * full house, and A-6-7-8-9 is the lowest straight (top card 9). Games
 * differ on straights and three of a kind, so there are two rankings:
 *
 *   trips_high = 0   three of a kind < straight   (game_shortdeck)
 *   trips_high = 1   straight < three of a kind   (game_shortdeck_trips)
 *
 * The hand type in the returned HandVal is a position in that ranking, so
 * values from the same ranking compare as usual. It is not a StdRules hand
 * type: use StdDeck_ShortDeck_STDTYPE to get that, for its name and its
 * significant cards. Never compare values from two different rankings.
 */
#define ShortDeck_HandType_TRIPS(trips_high)     ((trips_high) ? 4 : 3)
#define ShortDeck_HandType_STRAIGHT(trips_high)  ((trips_high) ? 3 : 4)
#define ShortDeck_HandType_FULLHOUSE             5
#define ShortDeck_HandType_FLUSH                 6

/* The ranks of A-6-7-8-9 */
#define ShortDeck_LOW_STRAIGHT      \
  ((1 << StdDeck_Rank_ACE)          \
   | (1 << StdDeck_Rank_6)          \
   | (1 << StdDeck_Rank_7)          \
   | (1 << StdDeck_Rank_8)          \
   | (1 << StdDeck_Rank_9))

/* The ranks that are not in the deck: deuce to five */
#define ShortDeck_MISSING_RANKS     \
  ((1 << StdDeck_Rank_2)            \
   | (1 << StdDeck_Rank_3)          \
   | (1 << StdDeck_Rank_4)          \
   | (1 << StdDeck_Rank_5))

/* The StdRules hand type of a short deck hand type */
static inline int
StdDeck_ShortDeck_STDTYPE( int htype, int trips_high )
{
  if (htype == ShortDeck_HandType_TRIPS(trips_high))
    return StdRules_HandType_TRIPS;
  if (htype == ShortDeck_HandType_STRAIGHT(trips_high))
    return StdRules_HandType_STRAIGHT;
  if (htype == ShortDeck_HandType_FULLHOUSE)
    return StdRules_HandType_FULLHOUSE;
  if (htype == ShortDeck_HandType_FLUSH)
    return StdRules_HandType_FLUSH;
  return htype;
}

/* The sixteen cards that are not in the deck, to be treated as dead */
static inline StdDeck_CardMask
StdDeck_ShortDeck_MISSING( void )
{
  StdDeck_CardMask missing;

  StdDeck_CardMask_RESET(missing);
  StdDeck_CardMask_SET_SPADES(missing, ShortDeck_MISSING_RANKS);
  StdDeck_CardMask_SET_CLUBS(missing, ShortDeck_MISSING_RANKS);
  StdDeck_CardMask_SET_DIAMONDS(missing, ShortDeck_MISSING_RANKS);
  StdDeck_CardMask_SET_HEARTS(missing, ShortDeck_MISSING_RANKS);
  return missing;
}

/* The top card of the best straight in ranks, 0 if there is none */
static inline uint32
StdDeck_ShortDeck_STRAIGHT_TOP( uint32 ranks )
{
  if (straightTable[ranks])
    return straightTable[ranks];
  if ((ranks & ShortDeck_LOW_STRAIGHT) == ShortDeck_LOW_STRAIGHT)
    return StdDeck_Rank_9;
  return 0;
}

/*
 * Evaluate the best five cards out of n_cards (5 to 7) cards, all of them
 * six or higher.
 */
static inline HandVal
StdDeck_ShortDeck_EVAL_N( StdDeck_CardMask cards, int n_cards, int trips_high )
{
  uint32 suits[4], ranks, four_mask, three_mask, two_mask, rest, top, kickers;
  HandVal flush, straight;
  int i;

  suits[0] = StdDeck_CardMask_SPADES(cards);
  suits[1] = StdDeck_CardMask_CLUBS(cards);
  suits[2] = StdDeck_CardMask_DIAMONDS(cards);
  suits[3] = StdDeck_CardMask_HEARTS(cards);
  ranks = suits[0] | suits[1] | suits[2] | suits[3];

  /* At most one suit has five cards when there are fewer than ten */
  flush = 0;
  for (i = 0; i < 4; i++) {
    if (nBitsTable[suits[i]] >= 5) {
      top = StdDeck_ShortDeck_STRAIGHT_TOP(suits[i]);
      if (top)
        return HandVal_HANDTYPE_VALUE(StdRules_HandType_STFLUSH)
          + HandVal_TOP_CARD_VALUE(top);
      flush = HandVal_HANDTYPE_VALUE(ShortDeck_HandType_FLUSH)
        + topFiveCardsTable[suits[i]];
    }
  }

  four_mask = suits[0] & suits[1] & suits[2] & suits[3];
  if (four_mask) {
    top = topCardTable[four_mask];
    return HandVal_HANDTYPE_VALUE(StdRules_HandType_QUADS)
      + HandVal_TOP_CARD_VALUE(top)
      + HandVal_SECOND_CARD_VALUE(topCardTable[ranks ^ (1 << top)]);
  }

  if (flush)
    return flush;

  /* No quads from here on: three_mask is exactly the trips, two_mask the
     pairs. */
  three_mask = ((suits[0] & suits[1]) | (suits[2] & suits[3]))
    & ((suits[0] & suits[2]) | (suits[1] & suits[3]));
  two_mask = ranks ^ (suits[0] ^ suits[1] ^ suits[2] ^ suits[3]);

  if (three_mask) {
    top = topCardTable[three_mask];
    rest = (two_mask | three_mask) ^ (1 << top);
    if (rest)
      return HandVal_HANDTYPE_VALUE(ShortDeck_HandType_FULLHOUSE)
        + HandVal_TOP_CARD_VALUE(top)
        + HandVal_SECOND_CARD_VALUE(topCardTable[rest]);
  }

  top = StdDeck_ShortDeck_STRAIGHT_TOP(ranks);
  straight = top ? HandVal_HANDTYPE_VALUE(ShortDeck_HandType_STRAIGHT(trips_high))
    + HandVal_TOP_CARD_VALUE(top) : 0;
  if (straight && !(three_mask && trips_high))
    return straight;

  if (three_mask) {
    top = topCardTable[three_mask];
    /* the two highest other cards, moved down to second and third place */
    kickers = (topFiveCardsTable[ranks ^ three_mask] >> HandVal_CARD_WIDTH)
      & (HandVal_SECOND_CARD_MASK | HandVal_THIRD_CARD_MASK);
    return HandVal_HANDTYPE_VALUE(ShortDeck_HandType_TRIPS(trips_high))
      + HandVal_TOP_CARD_VALUE(top) + kickers;
  }

  /* Two pair, a pair or nothing: the same as in any other game */
  return StdDeck_StdRules_EVAL_N(cards, n_cards);
}

#endif
