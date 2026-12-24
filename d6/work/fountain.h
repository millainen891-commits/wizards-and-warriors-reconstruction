#ifndef WW_FOUNTAIN_H
#define WW_FOUNTAIN_H

#include "d6types.h"
#include "events.h"

#define FOUNTAIN_REFRESH (0)
#define FOUNTAIN_HEAL (1)
#define FOUNTAIN_CURE (2)
#define FOUNTAIN_HEALCURE (3)
#define FOUNTAIN_POISON (4)
#define FOUNTAIN_DISEASE (5)
#define FOUNTAIN_PARALYZE (6)
#define FOUNTAIN_STONE (7)
#define FOUNTAIN_DEATH (8)
#define FOUNTAIN_MANA (9)
#define FOUNTAIN_DRAINMANA (10)
#define FOUNTAIN_NUMOF (11)

extern Fountain gFountain[];

int FountainDrink(int player, u32 tag);
void FountainUpdate(void);

#endif
