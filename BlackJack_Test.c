#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

//'A' = 65 = 1 or 11 if(card sum > 10) then 'A' = 1 else 11

#define CLUB 0
#define DIAMOND 1
#define HEART 2
#define SPADE 3

#define DECK_SIZE (4 * 13)
#define MAX_HAND_CARDS 13

static const uint8_t deck[4][13] = {
    [CLUB]    = {2, 3, 4, 5, 6, 7, 8, 9, 10, 65, 10, 10, 10},
    [DIAMOND] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 65, 10, 10, 10},
    [HEART]   = {2, 3, 4, 5, 6, 7, 8, 9, 10, 65, 10, 10, 10},
    [SPADE]   = {2, 3, 4, 5, 6, 7, 8, 9, 10, 65, 10, 10, 10}
};

typedef struct {
    uint8_t card[MAX_HAND_CARDS];
    uint8_t count;
    uint8_t total;
    bool has_ace;
} Hand;

static Hand player;
static Hand dealer;
static uint8_t deal_order[DECK_SIZE];
static uint8_t next_card;

static void shuffle(uint8_t array[], uint8_t count) {
    const unsigned int range = (unsigned int)RAND_MAX + 1u;

    while (count > 1) {
        unsigned int limit = range - range % count;
        unsigned int random_value;

        do {
            random_value = (unsigned int)rand();
        } while (random_value >= limit);

        uint8_t index = (uint8_t)(random_value % count);
        --count;

        uint8_t temp = array[count];
        array[count] = array[index];
        array[index] = temp;
    }
}

// Return 1 for the first option, 2 for the second, or 0 at EOF.
static int read_choice(const char *prompt, const char *first, const char *second) 
{
    char line[32];
    char answer[32];
    char extra;

    for (;;) {
        fputs(prompt, stdout);
        fflush(stdout);

        if (fgets(line, sizeof line, stdin) == NULL) {
            return 0;
        }

        if (sscanf(line, " %31s %c", answer, &extra) == 1) {
            if (strcmp(answer, first) == 0) {
                return 1;
            }
            if (strcmp(answer, second) == 0) {
                return 2;
            }
        }

        printf("Enter %s or %s.\n", first, second);
    }
}

static uint8_t card_value(uint8_t id) {
    return deck[id / 13][id % 13];
}

static void print_card(uint8_t id) {
    static const char *const ranks[13] = {
        "2", "3", "4", "5", "6", "7", "8", "9", "10", "A", "J", "Q", "K"
    };
    static const char suits[] = "CDHS";

    printf("%s%c", ranks[id % 13], suits[id / 13]);
}

static bool deal_to_player(void) {
    if (next_card >= DECK_SIZE || player.count >= MAX_HAND_CARDS) {
        return false;
    }

    uint8_t id = deal_order[next_card++];
    uint8_t value = card_value(id);

    if (value == 65) {  // Assuming 65 represents an Ace
        value = (player.total > 10) ? 1 : 11;
    }

    player.card[player.count++] = id;
    player.total += value;
    return true;
}

static bool deal_to_dealer(void) {
    if (next_card >= DECK_SIZE || dealer.count >= MAX_HAND_CARDS) {
        return false;
    }

    uint8_t id = deal_order[next_card++];
    uint8_t value = card_value(id);

    dealer.card[dealer.count++] = id;

    // Keep the dealer's running total with all Aces valued at 1.
    if (value == 65) {  // Assuming 65 represents an Ace
        ++dealer.total;
        dealer.has_ace = true;
    } else {
        dealer.total += value;
    }

    return true;
}

static uint8_t dealer_total(void) {
    if (dealer.has_ace && dealer.total <= 11) {
        return dealer.total + 10;
    }

    return dealer.total;
}

static void print_hand(const char *name, const Hand *hand, uint8_t total, bool hide_second) {
    printf("%s:", name);

    for (uint8_t i = 0; i < hand->count; ++i) {
        putchar(' ');
        if (hide_second && i == 1) {
            fputs("[hidden]", stdout);
        } else {
            print_card(hand->card[i]);
        }
    }

    if (!hide_second) {
        printf(" (%u points)", (unsigned int)total);
    }
    printf(" [%u cards]\n", (unsigned int)hand->count);
}

int main(void) {
    srand((unsigned int)time(NULL));

    for (uint8_t i = 0; i < DECK_SIZE; ++i) {
        deal_order[i] = i;
    }

    puts("Blackjack");

    do {
        player = (Hand){0};
        dealer = (Hand){0};
        next_card = 0;
        shuffle(deal_order, DECK_SIZE);

        if (!deal_to_player() || !deal_to_dealer() ||
            !deal_to_player() || !deal_to_dealer()) {
            if (feof(stdin)) {
                return EXIT_SUCCESS;
            }
            puts("Could not deal the opening hands.");
            return EXIT_FAILURE;
        }

        bool player_blackjack = player.total == 21;
        bool dealer_blackjack = dealer_total() == 21;

        if (!player_blackjack && !dealer_blackjack) {
            putchar('\n');
            print_hand("Dealer", &dealer, dealer_total(), true);
            print_hand("You", &player, player.total, false);

            while (player.total < 21) {
                int choice = read_choice("[h] Hit  [s] Stand > ", "h", "s");

                if (choice == 0) {
                    return EXIT_SUCCESS;
                }
                if (choice == 2) {
                    break;
                }
                if (!deal_to_player()) {
                    if (feof(stdin)) {
                        return EXIT_SUCCESS;
                    }
                    puts("Could not deal another player card.");
                    return EXIT_FAILURE;
                }

                print_hand("You", &player, player.total, false);
            }

            if (player.total <= 21) {
                while (dealer_total() < 17) {
                    if (!deal_to_dealer()) {
                        puts("Could not deal another dealer card.");
                        return EXIT_FAILURE;
                    }
                }
            }
        }

        uint8_t final_dealer_total = dealer_total();

        puts("\nFinal hands");
        print_hand("Dealer", &dealer, final_dealer_total, false);
        print_hand("You", &player, player.total, false);

        if (player_blackjack && dealer_blackjack) {
            puts("Both have blackjack. Push.");
        } else if (player_blackjack) {
            puts("Blackjack! You win.");
        } else if (dealer_blackjack) {
            puts("Dealer has blackjack. Dealer wins.");
        } else if (player.total > 21) {
            puts("You bust. Dealer wins.");
        } else if (final_dealer_total > 21) {
            puts("Dealer busts. You win.");
        } else if (player.total > final_dealer_total) {
            puts("You win.");
        } else if (player.total < final_dealer_total) {
            puts("Dealer wins.");
        } else {
            puts("Push. It's a tie.");
        }
    } while (read_choice("\nPlay again? [y/n] > ", "y", "n") == 1);

    return EXIT_SUCCESS;
}