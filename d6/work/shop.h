#ifndef WW_SHOP_H
#define WW_SHOP_H

#include "d6types.h"
#include "bitmap.h"
#include "rect.h"
#include "gamestat.h"
#include "d6pc.h"
#include "item.h"
#include "canvas.h"
#include <stddef.h>

#define ARROWBUTT_LEFT (0)
#define ARROWBUTT_RIGHT (1)
#define ARROWBUTT_NUMOF (2)

#define IBORDER_LEFT (0)
#define IBORDER_TOP (1)
#define IBORDER_RIGHT (2)
#define IBORDER_BOTTOM (3)
#define IBORDER_NUMOF (4)

#define GMBUTT_BOUGHT (700)
#define GMBUTT_SOLD (701)
#define GMBUTT_REPAIRED (702)
#define GMBUTT_IDENTIFIED (703)
#define GMBUTT_DEPOSIT (710)
#define GMBUTT_WITHDRAW (711)
#define GMBUTT_ROLE (800)
#define GMBUTT_QUESTS (820)
#define GMBUTT_SPECIALS (821)
#define GMBUTT_NOSPECIALS (822)
#define GMBUTT_ABILITY (850)
#define GMBUTT_TRAINED (865)
#define GMBUTT_NOGOLD (900)
#define GMBUTT_DONATED (901)
#define GMBUTT_NORITES (902)
#define GMBUTT_CANTUSE (903)
#define GMBUTT_NOREPAIR (904)
#define GMBUTT_NOIDENTIFY (905)
#define GMBUTT_NOROOM (909)
#define GMBUTT_NODRINK (910)
#define GMBUTT_DRINK (1000)

#define SHOPOP_DONE (1)
#define SHOPOP_BUY (3)
#define SHOPOP_SELL (4)
#define SHOPOP_REPAIR (5)
#define SHOPOP_IDENTIFY (7)
#define SHOPOP_NEWS (8)
#define SHOPOP_BANK (10)
#define SHOPOP_SHIP (12)
#define SHOPOP_EXIT (20)
#define SHOPOP_REVIEW (37)
#define SHOPOP_CREATEPC (39)
#define SHOPOP_REVERTGAME (40)
#define SHOPOP_CONTINUE (44)
#define SHOPOP_RENAMEPC (45)
#define SHOPOP_DELETEPC (46)
#define SHOPOP_RITES (53)
#define SHOPOP_BLESS (54)
#define SHOPOP_DONATE (55)
#define SHOPOP_GUILD (56)
#define SHOPOP_ROLE (57)
#define SHOPOP_TRAINING (58)
#define SHOPOP_QUESTS (59)
#define SHOPOP_SPECIALS (60)
#define SHOPOP_ENCHANT (61)
#define SHOPOP_ENCHANTITEM (62)
#define SHOPOP_DRINK (63)
#define SHOPOP_CHAT (64)
#define SHOPOP_VALEIA (65)
#define SHOPOP_ISHADNHA (66)
#define SHOPOP_BRIMLOCHROON (67)
#define SHOPOP_POOLGOLD (68)
#define SHOPOP_LEVELUP (69)
#define SHOPOP_REMOVEPC (72)
#define SHOPOP_UNCURSE (73)

#define SHOPOP_DEPOSIT (3)
#define SHOPOP_WITHDRAW (4)

#define SHOPMODE_BUY (0)
#define SHOPMODE_SELL (1)
#define SHOPMODE_REPAIR (2)
#define SHOPMODE_IDENTIFY (3)
#define SHOPMODE_ENCHANT (4)
#define SHOPMODE_BLESS (5)
#define SHOPMODE_UNCURSE (6)

#define BANKMODE_DEPOSIT (0)
#define BANKMODE_WITHDRAW (1)

#define ITEMOP_CANCEL (0)
#define ITEMOP_DROP (1)
#define ITEMOP_READ (2)
#define ITEMOP_DIVVY (3)
#define ITEMOP_GROUP (4)
#define ITEMOP_INVOKE (5)
#define ITEMOP_IDENTIFY (6)
#define ITEMOP_REPAIR (7)
#define ITEMOP_NUMOF (8)

#define DIVVY_LEFT (0)
#define DIVVY_RIGHT (1)
#define DIVVY_SKULL (2)
#define DIVVY_YES (3)
#define DIVVY_NO (4)
#define MAX_DIVVYSLIDER (71)

#define SHOPBOX_CANCEL (0)

#define ROLEOK_NO (0)
#define ROLEOK_YES (1)
#define ROLEOK_IMPROVE (2)
#define ROLEOK_INTRAINING (3)
#define ROLEOK_COMPLETED (4)
#define ROLEOK_OTHERQUEST (5)

#define TRAIN_ABILITY (1)
#define TRAIN_SKILL (2)
#define TRAIN_TRAIT (3)

#define MAX_SHOPITEM (256)
#define MAX_SHOPROW (5)
#define SHOPBOX_TIME (250)
#define GUILDJOIN_FEE (500)
#define SHOPLIST_PC (3)
#define SHOPLIST_NUMOF (4)
#define SHOPBALL_NUMOF (8)

typedef struct TrainType {
	i16 id;
	u8 kind;
	u8 icon;
} TrainType;

typedef struct GuildItem {
	int item;
	int guild;
	int town;
	int rank;
	int bit;
} GuildItem;

struct SBTag {
	const char *text;
	int field;
	Point position;
	Bitmap saved;
};

struct ShopBoxRec {
	PC *pc;
	int item;
	int slot;
	int mode;
	int timer;
};

#endif
