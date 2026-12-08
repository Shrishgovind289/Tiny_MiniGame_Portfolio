/*
 * Blackjack.c
 *
 * Created: 12/7/2026 9:53:44 PM
 *  Author: shris
 */ 

#include "Blackjack.h"
#include <stdlib.h>
#include <stdint.h>

#define DECK_SIZE 52
#define HAND_CAPACITY 13
#define RANK_COUNT 13
#define ACE_RANK 9
#define NO_CARD UINT8_MAX

typedef struct {
	uint8_t cards[HAND_CAPACITY];
	uint8_t count;
	uint8_t total;
	bool has_ace;
} Hand;

static Hand player;
static Hand dealer;
static uint8_t order[DECK_SIZE];
static uint8_t next_card;
static uint8_t ace_index;
static uint16_t high_aces;
static bool reviewing_stand;
static BJ_State state;
static BJ_Result result;

/* Same values as each row of the original 4 x 13 deck. */
static uint8_t card_value(uint8_t id) {
	uint8_t rank = id % RANK_COUNT;
	return rank < ACE_RANK ? rank + 2 : 10;
}

static bool is_ace(uint8_t id) {
	return id % RANK_COUNT == ACE_RANK;
}

static void shuffle(void) {
	const unsigned int range = (unsigned int)RAND_MAX + 1u;

	for (uint8_t count = DECK_SIZE; count > 1; --count) {
		unsigned int limit = range - range % count;
		unsigned int random_value;
		do {
			random_value = (unsigned int)rand();
		} while (random_value >= limit);

		uint8_t index = random_value % count;
		uint8_t saved = order[count - 1];
		order[count - 1] = order[index];
		order[index] = saved;
	}
}

static void deal_to_dealer(void) {
	uint8_t id = order[next_card++];
	dealer.cards[dealer.count++] = id;
	if (is_ace(id)) {
		dealer.has_ace = true;
		++dealer.total;
		} else {
		dealer.total += card_value(id);
	}
}

static uint8_t dealer_total(void) {
	if (dealer.has_ace && dealer.total <= 11) {
		return dealer.total + 10;
	}
	return dealer.total;
}

static void finish_round(void) {
	bool player_blackjack = player.count == 2 && player.total == 21;
	bool dealer_blackjack = dealer.count == 2 && dealer_total() == 21;

	if (player_blackjack && dealer_blackjack) {
		result = BJ_PUSH;
		} else if (player_blackjack) {
		result = BJ_PLAYER_BLACKJACK;
		} else if (dealer_blackjack) {
		result = BJ_DEALER_BLACKJACK;
		} else if (player.total > 21) {
		result = BJ_PLAYER_BUST;
		} else {
		/* A live dealer hand is below 17, so it cannot fill 13 slots. */
		while (dealer_total() < 17) {
			deal_to_dealer();
		}

		uint8_t total = dealer_total();
		if (total > 21) {
			result = BJ_DEALER_BUST;
			} else if (player.total > total) {
			result = BJ_WIN;
			} else if (player.total < total) {
			result = BJ_LOSS;
			} else {
			result = BJ_PUSH;
		}
	}

	state = BJ_FINISHED;
}

static void advance_review(void) {
	while (ace_index < player.count && !is_ace(player.cards[ace_index])) {
		++ace_index;
	}
	if (ace_index < player.count) {
		state = BJ_REVIEW_ACE;
		} else if (reviewing_stand || player.total >= 21) {
		finish_round();
		} else {
		state = BJ_PLAYER;
	}
}

static void after_player_card(void) {
	if (player.total > 21 && player.has_ace) {
		reviewing_stand = false;
		ace_index = 0;
		advance_review();
	} else if (player.total >= 21 ||
	(dealer.count == 2 && dealer_total() == 21)) {
		finish_round();
		} else {
		state = BJ_PLAYER;
	}
}

static void deal_to_player(void) {
	uint8_t index = player.count;
	uint8_t id = order[next_card++];
	player.cards[player.count++] = id;

	if (is_ace(id)) {
		++player.total;
		if (player.has_ace) {
			ace_index = index;
			state = BJ_CHOOSE_ACE;
			return;
		}
		player.has_ace = true;
		/* First Ace is 11 only when the previous total was exactly 10. */
		if (player.total == 11) {
			high_aces |= (uint16_t)1u << index;
			player.total += 10;
		}
		} else {
		player.total += card_value(id);
	}
}

void BJ_Init(unsigned int seed) {
	srand(seed);
}

void BJ_Start(void) {
	player = (Hand){0};
	dealer = (Hand){0};
	next_card = 0;
	high_aces = 0;
	result = BJ_PENDING;
	state = BJ_PLAYER;

	for (uint8_t i = 0; i < DECK_SIZE; ++i) {
		order[i] = i;
	}
	shuffle();

	deal_to_player();
	deal_to_dealer();
	deal_to_player();
	deal_to_dealer();
	if (state != BJ_CHOOSE_ACE) {
		after_player_card();
	}
}

BJ_State BJ_GetState(void) {
	return state;
}

BJ_Result BJ_GetResult(void) {
	return result;
}

bool BJ_Hit(void) {
	if (state != BJ_PLAYER || player.count >= HAND_CAPACITY ||
	next_card >= DECK_SIZE) {
		return false;
	}
	deal_to_player();
	if (state != BJ_CHOOSE_ACE) {
		after_player_card();
	}
	return true;
}

bool BJ_Stand(void) {
	if (state != BJ_PLAYER) {
		return false;
	}
	reviewing_stand = true;
	ace_index = 0;
	advance_review();
	return true;
}

bool BJ_SetAce(uint8_t value) {
	if ((state != BJ_CHOOSE_ACE && state != BJ_REVIEW_ACE) ||
	(value != 1 && value != 11)) {
		return false;
	}

	uint16_t mask = (uint16_t)1u << ace_index;
	bool was_high = (high_aces & mask) != 0;

	if (value == 11 && !was_high) {
		high_aces |= mask;
		player.total += 10;
		} else if (value == 1 && was_high) {
		high_aces &= (uint16_t)~mask;
		player.total -= 10;
	}

	if (state == BJ_CHOOSE_ACE) {
		after_player_card();
		} else {
		++ace_index;
		advance_review();
	}
	return true;
}

bool BJ_GetAce(uint8_t *card_id, uint8_t *current_value) {
	if (state != BJ_CHOOSE_ACE && state != BJ_REVIEW_ACE) {
		return false;
	}
	*card_id = player.cards[ace_index];
	*current_value = (high_aces & ((uint16_t)1u << ace_index)) ? 11 : 1;
	return true;
}

uint8_t BJ_Count(bool is_dealer) {
	return is_dealer ? dealer.count : player.count;
}

uint8_t BJ_Card(bool is_dealer, uint8_t index) {
	const Hand *hand = is_dealer ? &dealer : &player;
	if (index >= hand->count || (is_dealer && index != 0 && state != BJ_FINISHED)) {
		return NO_CARD;
	}
	return hand->cards[index];
}

uint8_t BJ_Total(bool is_dealer) {
	if (is_dealer) {
		return state == BJ_FINISHED ? dealer_total() : 0;
	}
	return player.total;
}
