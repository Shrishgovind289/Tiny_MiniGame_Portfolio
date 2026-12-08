#ifndef BLACKJACK_H
#define BLACKJACK_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BJ_IDLE, BJ_PLAYER, BJ_CHOOSE_ACE, BJ_REVIEW_ACE, BJ_FINISHED
} BJ_State;

typedef enum {
    BJ_PENDING, BJ_WIN, BJ_LOSS, BJ_PUSH,
    BJ_PLAYER_BLACKJACK, BJ_DEALER_BLACKJACK, BJ_PLAYER_BUST, BJ_DEALER_BUST
} BJ_Result;

/* Seed once with button timing or a fixed value for debugging. */
void BJ_Init(unsigned int seed);
void BJ_Start(void);
BJ_State BJ_GetState(void);
BJ_Result BJ_GetResult(void);
bool BJ_Hit(void);
bool BJ_Stand(void);

/* In REVIEW, passing the current value keeps the Ace and advances. */
bool BJ_SetAce(uint8_t value);
bool BJ_GetAce(uint8_t *card_id, uint8_t *current_value);

/* Dealer count includes the hole card. Hidden/invalid card IDs return 255.
 * Dealer total is 0 until the round is finished.
 * ID / 13 gives suit (C,D,H,S); ID % 13 gives rank (2..10,A,J,Q,K).
 */
uint8_t BJ_Count(bool dealer);
uint8_t BJ_Card(bool dealer, uint8_t index);
uint8_t BJ_Total(bool dealer);

#endif
