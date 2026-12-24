#ifndef WW_TOWN_H
#define WW_TOWN_H

#define TOWNSCROLL_OFF (-1)
#define TOWNSCROLL_NONE (0)
#define TOWNSCROLL_LEFT (1)
#define TOWNSCROLL_RIGHT (2)

#define TOWNREGION_NONE ('NULL')
#define TOWNREGION_LEFT ('LEFT')
#define TOWNREGION_RIGHT ('RIGH')
#define TOWNREGION_MIDDLE ('MIDL')

#define TOWNFIELD_NONE (0)
#define TOWNFIELD_SHOP ('SHOP')
#define TOWNFIELD_GATE ('GATE')

#define TOWNSHOP_SMIT (3)
#define TOWNSHOP_HALL (4)
#define TOWNSHOP_YARD (5)
#define TOWNSHOP_INN (7)
#define TOWNSHOP_MAGE (10)
#define TOWNSHOP_TAVERN (12)
#define TOWNSHOP_TEMPLE (13)
#define TOWNSHOP_PAWN (14)
#define TOWNSHOP_DOJO (15)
#define MAX_TOWNSHOPS (18)

#define TOWNGATE_WHARF (1)
#define MAX_TOWNGATES (3)

#define TOWNMASK_END (0xffff)
#define NUM_TOWNFRAMES (64)

#endif
