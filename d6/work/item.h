#ifndef WW_ITEM_H
#define WW_ITEM_H

#include "d6types.h"
#include "dice.h"
#include <stddef.h>

#define MAX_ITEMS (1000)
#define ITEMID_CETSPOSSESSION (317)

#define ITEMID_SHITAGI (44)
#define ITEMID_KOBAKAMA (45)
#define ITEMID_KRAOKENDON (155)
#define ITEMID_STAFFOFDEATH (204)
#define ITEMID_UNDERWATERHELM (213)
#define ITEMID_UNDERWATERBREATHER (221)
#define ITEMID_GOLDLAMP (442)
#define ITEMID_NINJASHITAGI (543)
#define ITEMID_NINJAKOBAKAMA (544)
#define ITEMID_ASSASSINSHITAGI (547)
#define ITEMID_ASSASSINKOBAKAMA (548)
#define ITEMID_ORIONSHAMMER (559)
#define ITEMID_WIZARDSROBE (597)
#define ITEMID_ROBE (598)
#define ITEMID_PRIESTSROBE (599)
#define ITEMID_SAMURAIKIMONO (600)
#define ITEMID_SHITAGI2 (624)
#define ITEMID_KOBAKAMA2 (625)
#define ITEMID_WIZARDSROBE2 (627)
#define ITEMID_ROBE2 (628)
#define ITEMID_PRIESTSROBE2 (629)
#define ITEMID_SAMURAIKIMONO2 (630)
#define ITEMID_WIZARDSROBE4 (631)
#define ITEMID_ROBE4 (632)
#define ITEMID_PRIESTSROBE4 (633)
#define ITEMID_SAMURAIKIMONO4 (634)
#define ITEMID_DRAGONKIMONO (668)
#define ITEMID_NINJASHITAGI2 (669)
#define ITEMID_ASSASSINSHITAGI3 (670)
#define ITEMID_NINJAKOBAKAMA2 (671)
#define ITEMID_ASSASSINKOBAKAMA3 (672)

#define ITEMENCHANT_ZAP (0)
#define ITEMENCHANT_FLAMESTRIKE (1)
#define ITEMENCHANT_ICEBALL (2)
#define ITEMENCHANT_PROFIRE (3)
#define ITEMENCHANT_PROICE (4)
#define ITEMENCHANT_PROMAGIC (5)
#define ITEMENCHANT_HIT (6)
#define ITEMENCHANT_DAMAGE (7)
#define ITEMENCHANT_TOUGHNESS (8)
#define ITEMENCHANT_ARMOR (9)
#define ITEMENCHANT_REGENERATE (10)
#define ITEMENCHANT_SPECIAL (11)
#define ITEMENCHANT_RECHARGE (12)
#define ITEMENCHANT_NUMOF (13)
#define MAX_ITEMRESIST (90)
#define MAX_ITEMTOUGHNESS (99)

#define SATK_NONE (0)
#define SATK_SLEEP (1)
#define SATK_STUN (2)
#define SATK_KNOCKOUT (3)
#define SATK_PARALYZE (4)
#define SATK_FEAR (5)
#define SATK_BLIND (6)
#define SATK_POISON (7)
#define SATK_STONE (8)
#define SATK_DEATHSTRIKE (9)
#define SATK_DRAIN (10)
#define SATK_INSANE (11)
#define SATK_SILENCE (12)
#define SATK_BREAK (13)
#define SATK_DESTROY (14)
#define SATK_DISEASE (15)

#define RESIST_DROWN (-2)
#define RESIST_MAGIC (0)
#define RESIST_FIRE (1)
#define RESIST_MIND (2)
#define RESIST_PARALYSIS (3)
#define RESIST_DEATH (4)
#define RESIST_PETRIFICATION (5)
#define RESIST_COLD (6)
#define RESIST_WIND (7)
#define RESIST_EARTH (8)
#define RESIST_POISON (9)
#define RESIST_ELEMENTS (10)
#define RESIST_DISPEL (11)
#define RESIST_SILENCE (12)
#define RESIST_LIGHT (13)
#define RESIST_CHARM (14)
#define RESIST_MAVIN (15)
#define RESIST_NUMOF (16)

#define USABLE_THING (1)
#define USABLE_NPC (2)
#define USABLE_LOCKPICK (3)

#define MAX_ITEMEFFECT (4)
#define MAX_GOLD (10000000)
#define I99ICON_NUMOF (246)

#define ITEMINIT_ROLL (0)
#define ITEMINIT_FULL (1)
#define ITEMINIT_COPY (2)

#define GIVE_FOUND (0)
#define GIVE_BOUGHT (1)
#define GIVE_STOLEN (2)
#define GIVE_GIFT (3)
#define GIVE_RETURNED (4)

#define ITEMID_PUNCH (1)
#define ITEMID_KICK (2)
#define ITEMID_TAIL (3)
#define ITEMID_BITE (4)
#define ITEMID_GOLD (50)
#define ITEMID_BAUBLESTICK (76)
#define ITEMID_SPIDEREGG (118)
#define ITEMID_RUBY (162)
#define ITEMID_MAVINSWORD (196)
#define ITEMID_RAPTOREGG (246)
#define ITEMID_TRICKERYSCROLL (247)
#define ITEMID_MASTUSSWORD (252)
#define ITEMID_SERPENTEYE (850)
#define ITEMID_SAINTSRING (851)

#define PACK_COLS (8)
#define PACK_ROWS (7)
#define PACK_NUMOF (56)

#define SLOT_PACK (0)
#define SLOT_PUNCH (56)
#define SLOT_KICK (57)
#define SLOT_TAIL (58)
#define SLOT_BITE (59)
#define SLOT_EQUIP (60)
#define SLOT_HELM (60)
#define SLOT_COIF (61)
#define SLOT_BODY (62)
#define SLOT_LEGS (63)
#define SLOT_FEET (64)
#define SLOT_HANDS (65)
#define SLOT_WEAPON (66)
#define SLOT_SHIELD (67)
#define SLOT_QUIVER (68)
#define SLOT_AMULET (71)
#define SLOT_RING (72)
#define SLOT_BRACELET (74)
#define SLOT_BELT (75)
#define EQUIPSLOT_NUMOF (18)
#define INVENTORY_NUMOF (78)

#define SLOTBIT_HELM (0x00001)
#define SLOTBIT_COIF (0x00002)
#define SLOTBIT_BODY (0x00004)
#define SLOTBIT_LEGS (0x00008)
#define SLOTBIT_FEET (0x00010)
#define SLOTBIT_HANDS (0x00020)
#define SLOTBIT_WEAPON (0x00040)
#define SLOTBIT_SHIELD (0x00080)
#define SLOTBIT_QUIVER (0x00700)
#define SLOTBIT_AMULET (0x00800)
#define SLOTBIT_RING (0x03000)
#define SLOTBIT_BRACELET (0x04000)
#define SLOTBIT_BELT (0x38000)

#define ITEMTYPE_SPECIAL (0)
#define ITEMTYPE_WEAPON (1)
#define ITEMTYPE_AMMO (2)
#define ITEMTYPE_ARMOR (3)
#define ITEMTYPE_SHIELD (4)
#define ITEMTYPE_JEWELRY (5)
#define ITEMTYPE_SCROLL (6)
#define ITEMTYPE_POTION (7)
#define ITEMTYPE_POWDER (8)
#define ITEMTYPE_KEY (9)
#define ITEMTYPE_BOOK (10)
#define ITEMTYPE_FOOD (11)
#define ITEMTYPE_GOLD (12)
#define ITEMTYPE_STORAGE (13)
#define ITEMTYPE_LIGHT (14)
#define ITEMTYPE_INSTRUMENT (15)
#define ITEMTYPE_NUMOF (16)

#define WEAPONTYPE_HAND (0)
#define WEAPONTYPE_THROWING (1)
#define WEAPONTYPE_RANGE (2)

#define AMMOTYPE_BOW (1)
#define AMMOTYPE_CROSSBOW (2)

#define ARMORTYPE_BODY (0)
#define ARMORTYPE_LEG (1)
#define ARMORTYPE_HEAD (2)
#define ARMORTYPE_HAND (3)
#define ARMORTYPE_FOOT (4)
#define ARMORTYPE_HELM (5)
#define ARMORTYPE_NUMOF (6)

#define HELMTYPE_NUMOF (16)

#define JEWELTYPE_RING (0)
#define JEWELTYPE_AMULET (1)
#define JEWELTYPE_BRACELET (2)
#define JEWELTYPE_HELD (3)

#define INVOKE_ABILITY (1)
#define INVOKE_SKILL (2)
#define INVOKE_TRAIT (3)
#define INVOKE_SPELL (4)

#define ITEM_QUEST (0x0001)
#define ITEM_KNOWN (0x0002)
#define ITEM_STACK (0x0010)
#define ITEM_2NDHAND (0x0020)
#define ITEM_2HANDED (0x0040)
#define ITEM_RETURNS (0x0080)
#define ITEM_ATTACH (0x0200)
#define ITEM_ROLLCHARGES (0x0400)
#define ITEM_NOSELL (0x0800)
#define ITEM_NOSTEAL (0x1000)
#define ITEM_NOENCHANT (0x2000)
#define ITEM_FULLSUIT (0x4000)
#define ITEM_WIDE (0x8000)

#define ATTACH_ARROW_A (0)
#define ATTACH_ARROW_B (1)
#define ATTACH_ARROW_C (2)
#define ATTACH_ARROW_D (3)
#define ATTACH_ARROW_E (4)
#define ATTACH_ARROW_F (5)
#define ATTACH_ARROW_G (6)
#define ATTACH_BACKPACK (7)
#define ATTACH_HELMET (8)
#define ATTACH_AMULET (9)
#define ATTACH_POUCH_L (10)
#define ATTACH_POUCH_R (11)
#define ATTACH_SHIELD (12)
#define ATTACH_SWORD_L (13)
#define ATTACH_SWORD_R (14)
#define ATTACH_WING_L (15)
#define ATTACH_WING_R (16)
#define ATTACH_GAZE (17)
#define ATTACH_BREATH (18)
#define ATTACH_STINGER (19)
#define ATTACH_LHELM (20)
#define ATTACH_RBREATH (21)
#define ATTACH_LBREATH (22)
#define ATTACH_BUTT (23)
#define ATTACH_SADDLE (24)
#define ATTACH_MOUNT (25)
#define ATTACH_NUMOF (28)

#define WEAPON_PUNCH (0x0040)
#define WEAPON_KICK (0x0080)
#define WEAPON_CLAW (0x0200)
#define WEAPON_BITE (0x0400)
#define WEAPON_THRUST (0x0800)
#define WEAPON_VAMPIRE (0x1000)
#define WEAPON_BOMB (0x2000)

#define INV_EQUIPPED (0x01)
#define INV_CURSED (0x02)
#define INV_IDENTIFIED (0x04)
#define INV_ENCHANTED (0x08)
#define INV_INVOKED (0x10)
#define INV_BLACKFIRE (0x20)

struct StockEntry {
	i16 item;
	int quantity;
};

struct ItemEnchantment {
	char name[22];
	i16 spell;
	Dice damage;
	i16 penetration;
	i16 unk_0026;
	u8 resist[RESIST_NUMOF];
	i16 enchantLevel;
	i16 hitBonus;
	i16 parry;
	i16 armor;
	i16 regen;
	i16 toughness;
	u8 unk_0044[1];
	u8 special;
	u8 unk_0046[6];
};

#pragma pack(push, 1)
struct ItemSlot {
	i16 id;
	i16 condition;
	u16 flags;
	int quantity;
	ItemEnchantment enchant;
};
#pragma pack(pop)

struct ItemEffect {
	u8 kind;
	u8 chance;
	i16 roll;
	int bonus;
};

struct ItemRec {
	char name[22];
	char alternateName[22];
	i16 type;
	i16 subtype;
	i16 icon;
	i16 weight;
	u8 invokeEffect;
	u8 invokeValue;
	i16 consume;
	u8 unk_0038[4];
	u8 usable;
	u8 unk_003D[15];
	Dice condition;
	int price;
	i16 spell;
	Dice charges;
	int textMsg;
	u32 restrictions;
	u8 cursed;
	u8 curseKind;
	i16 curseInterval;
	u8 unk_0078[28];
	i16 unk_0094;
	i16 unk_0096;
	i16 flags;
	i16 unk_009A;
	union {
		int range;
		int helmType;
	};
	int minRange;
	int unk_00A4;
	i16 minStrength;
	i16 ammunition;
	int attackKind;
	Dice damage;
	i16 penetration;
	i16 unk_00BE;
	ItemEffect effects[MAX_ITEMEFFECT];
	u8 unk_00E0[16];
	u8 resist[RESIST_NUMOF];
	u8 unk_0100[4];
	i16 enchantLevel;
	i16 hitBonus;
	i16 parry;
	i16 armor;
	i16 regen;
	i16 unk_010E;
	i16 toughness;
	i16 overlay;
	i16 model;
	u8 unk_0116[2];
	i16 skill;
	u16 enchantMask;
};

#define ITEMICON_TORCH (47)
#define ITEMICON_TORCH2 (48)
#define ITEMCELL_SIZE (27)

typedef struct InventoryIcon {
	char *name;
	u8 width;
	u8 height;
} InventoryIcon;

#endif
