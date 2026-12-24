#include <string.h>
#include <stddef.h>
#include "effect.h"
#include "graphobj.h"
#include "model.h"
#include "objext.h"
#include "aset.h"
#include "asets.h"
#include "combat.h"
#include "d6glob.h"
#include "deep6.h"
#include "frate.h"
#include "globals.h"
#include "missile.h"
#include "olist.h"
#include "scenload.h"
#include "terrain.h"
#include "treasure.h"
#include "vector.h"
#include "palette.h"
#include "atqlist.h"

#define MAX_ATQ (128)

typedef struct {
	int owner;
	int sequence;
	int started;
	int target;
	int action;
	int value;
} ATQEventRec;

typedef struct {
	int owner;
	int sequence;
	int started;
	int target;
	int sound;
} ATQSfxRec;

typedef struct {
	int owner;
	int sequence;
	int started;
	int target;
	int effect;
	int spell;
	int attachment;
	i16 flags;
} ATQEfxRec;

typedef struct {
	int owner;
	int target;
	int sequence;
	int frame;
	int started;
	int action;
	int item;
	int attachment;
	int sound;
} ATQKevRec;

typedef struct {
	int owner;
	int sequence;
	int started;
	int target;
	int thrown;
	int item;
	int tracking;
	int regrowItem;
	int weapon;
	int ammo;
	int ammoSlot;
	int penetration;
	int hitBonus;
	int enchantLevel;
	Dice damage;
	float speed;
} ATQMslRec;

typedef struct {
	GraphObj *object;
	i16 start;
	i16 sequence;
	int elapsed;
} ATQAnmRec;

int ATQkevidx = 0;
int ATQsfxidx = 0;
int ATQefxidx = 0;
int ATQmslidx = 0;
int ATQevidx = 0;
int ATQanmidx = 0;
ATQEfxRec ATQEfx[MAX_ATQ];
ATQSfxRec ATQSfx[MAX_ATQ];
ATQMslRec ATQMsl[MAX_ATQ];
ATQKevRec ATQKev[MAX_ATQ];
ATQAnmRec ATQAnm[MAX_ATQ];
ATQEventRec ATQEvent[MAX_ATQ];

void ClearATQMonster(int owner, int all)
{
	int i, j;

	for (i = 0; i < ATQkevidx;) {
		if (ATQKev[i].owner == owner) {
			ATQkevidx--;
			for (j = i; j < ATQkevidx; j++)
				ATQKev[j] = ATQKev[j + 1];
		} else {
			i++;
		}
	}
	for (i = 0; i < ATQevidx;) {
		if (ATQEvent[i].owner == owner) {
			if (all || ATQEvent[i].action == ACTION_FIGHT || ATQEvent[i].action == ACTION_STEAL ||
			    ATQEvent[i].action == ACTION_SMASH) {
				ATQevidx--;
				for (j = i; j < ATQevidx; j++)
					ATQEvent[j] = ATQEvent[j + 1];
			} else {
				i++;
			}
		} else {
			i++;
		}
	}
	for (i = 0; i < ATQefxidx;) {
		if (ATQEfx[i].owner == owner) {
			ATQefxidx--;
			for (j = i; j < ATQefxidx; j++)
				ATQEfx[j] = ATQEfx[j + 1];
		} else {
			i++;
		}
	}
	for (i = 0; i < ATQmslidx;) {
		if (ATQMsl[i].owner == owner) {
			ATQmslidx--;
			for (j = i; j < ATQmslidx; j++)
				ATQMsl[j] = ATQMsl[j + 1];
		} else {
			i++;
		}
	}
	for (i = 0; i < ATQsfxidx;) {
		if (ATQSfx[i].owner == owner) {
			if (all || (Anim_Death(owner, ASET_DEATH) != ATQSfx[i].sequence &&
			    Anim_DeadDown(owner, ASET_DEADDOWN) != ATQSfx[i].sequence)) {
				ATQsfxidx--;
				for (j = i; j < ATQsfxidx; j++)
					ATQSfx[j] = ATQSfx[j + 1];
			} else {
				i++;
			}
		} else {
			i++;
		}
	}
}

int ResetATQKev(int owner)
{
	int i, last = -1;

	for (i = 0; i < ATQkevidx; i++) {
		if (ATQKev[i].owner == owner) {
			ATQKev[i].started = 0;
			last = i;
		}
	}
	return last;
}

int ResetATQEvent(int owner)
{
	int i, last = -1;

	for (i = 0; i < ATQevidx; i++) {
		if (ATQEvent[i].owner == owner) {
			ATQEvent[i].started = 0;
			last = i;
		}
	}
	return last;
}

int ResetATQEfx(int owner)
{
	int i, last = -1;

	for (i = 0; i < ATQefxidx; i++) {
		if (ATQEfx[i].owner == owner) {
			ATQEfx[i].started = 0;
			last = i;
		}
	}
	return last;
}

int ResetATQMsl(int owner)
{
	int i, last = -1;

	for (i = 0; i < ATQmslidx; i++) {
		if (ATQMsl[i].owner == owner) {
			ATQMsl[i].started = 0;
			last = i;
		}
	}
	return last;
}

int ResetATQSfx(int owner)
{
	int i, last = -1;

	for (i = 0; i < ATQsfxidx; i++) {
		if (ATQSfx[i].owner == owner) {
			ATQSfx[i].started = 0;
			last = i;
		}
	}
	return last;
}

void ATQAnimSet(GraphObj *object, int sequence)
{
	int i;

	for (i = 0; i < ATQanmidx; i++) {
		if (ATQAnm[i].object == object)
			break;
	}
	ATQAnm[i].object = object;
	ATQAnm[i].sequence = sequence;
	ATQAnm[i].start = 1;
	ATQAnm[i].elapsed = 0;
	if (i == ATQanmidx && ++ATQanmidx >= MAX_ATQ)
		ATQanmidx--;
	if (gMultiPlayer && gController)
		NetMsg_OBJANIM(object->objID & OBJID_INDEX, object->frame, sequence);
}

void ATQAnimEvent(int owner, int sequence, int target, int action, int value)
{
	ATQEvent[ATQevidx].owner = owner;
	ATQEvent[ATQevidx].sequence = sequence;
	ATQEvent[ATQevidx].started = 0;
	ATQEvent[ATQevidx].target = target;
	ATQEvent[ATQevidx].action = action;
	ATQEvent[ATQevidx].value = value;
	if (++ATQevidx >= MAX_ATQ)
		ATQevidx--;
}

void ATQAnimMsl(int owner, int sequence, int target, int thrown, int item,
	float speed, int tracking, int regrowItem, int weapon, int ammo, int ammoSlot, int penetration,
	int hitBonus, int enchantLevel, Dice damage)
{
	ATQMsl[ATQmslidx].owner = owner;
	ATQMsl[ATQmslidx].sequence = sequence;
	ATQMsl[ATQmslidx].started = 0;
	ATQMsl[ATQmslidx].target = target;
	ATQMsl[ATQmslidx].thrown = thrown;
	ATQMsl[ATQmslidx].item = item;
	ATQMsl[ATQmslidx].speed = speed;
	ATQMsl[ATQmslidx].tracking = tracking;
	ATQMsl[ATQmslidx].regrowItem = regrowItem;
	ATQMsl[ATQmslidx].weapon = weapon;
	ATQMsl[ATQmslidx].ammo = ammo;
	ATQMsl[ATQmslidx].ammoSlot = ammoSlot;
	ATQMsl[ATQmslidx].penetration = penetration;
	ATQMsl[ATQmslidx].hitBonus = hitBonus;
	ATQMsl[ATQmslidx].enchantLevel = enchantLevel;
	ATQMsl[ATQmslidx].damage = damage;
	if (++ATQmslidx >= MAX_ATQ)
		ATQmslidx--;
}

void ATQAnimEfx(int owner, int sequence, int target, int effect,
	int spell, int attachment, int flags)
{
	ATQEfx[ATQefxidx].owner = owner;
	ATQEfx[ATQefxidx].sequence = sequence;
	ATQEfx[ATQefxidx].started = 0;
	ATQEfx[ATQefxidx].target = target;
	ATQEfx[ATQefxidx].effect = effect;
	ATQEfx[ATQefxidx].spell = spell;
	ATQEfx[ATQefxidx].attachment = attachment;
	ATQEfx[ATQefxidx].flags = flags;
	if (++ATQefxidx >= MAX_ATQ)
		ATQefxidx--;
}

void ATQAnimSfx(int owner, int sequence, int target, int sound)
{
	ATQSfx[ATQsfxidx].owner = owner;
	ATQSfx[ATQsfxidx].sequence = sequence;
	ATQSfx[ATQsfxidx].started = 0;
	ATQSfx[ATQsfxidx].target = target;
	ATQSfx[ATQsfxidx].sound = sound;
	if (++ATQsfxidx >= MAX_ATQ)
		ATQsfxidx--;
}

void ATQAnimKev(int owner, int sequence, int frame, int target,
	int action, int item, int attachment, int sound)
{
	ATQKev[ATQkevidx].owner = owner;
	ATQKev[ATQkevidx].sequence = sequence;
	ATQKev[ATQkevidx].frame = frame;
	ATQKev[ATQkevidx].started = 0;
	ATQKev[ATQkevidx].target = target;
	ATQKev[ATQkevidx].action = action;
	ATQKev[ATQkevidx].item = item;
	ATQKev[ATQkevidx].attachment = attachment;
	ATQKev[ATQkevidx].sound = sound;
	if (++ATQkevidx >= MAX_ATQ)
		ATQkevidx--;
}

void CheckATQAnimObjects(void)
{
	int i, j, ticks, done, seq;
	GraphObj *object;

	for (i = 0; i < ATQanmidx;) {
		seq = ATQAnm[i].sequence;
		object = ATQAnm[i].object;
		if (ATQAnm[i].start) {
			object->frame = object->model->sequences[seq].first;
			ATQAnm[i].start = 0;
			ATQAnm[i].elapsed = 0;
		} else {
			ATQAnm[i].elapsed += g_frameMS;
		}
		ticks = ATQAnm[i].elapsed / gUPDFreq;
		ATQAnm[i].elapsed -= ticks * gUPDFreq;
		done = 0;
		for (j = 0; j < ticks && !done; j++) {
			if (object->model->sequences[seq].last < object->model->sequences[seq].first) {
				if (object->frame > object->model->sequences[seq].last)
					object->frame--;
				else
					done = 1;
			} else {
				if (object->frame < object->model->sequences[seq].last)
					object->frame++;
				else
					done = 1;
			}
		}
		if (done) {
			ATQanmidx--;
			for (j = i; j < ATQanmidx; j++)
				ATQAnm[j] = ATQAnm[j + 1];
		} else {
			i++;
		}
	}
}

extern int Random(int);

void DepletePCCharges(int owner, int slot, int unused, int item)
{
	if (owner >= MAX_PC || slot == -1)
		return;
	if (pc[owner].inventory[slot].id != item || !(pc[owner].inventory[slot].flags & INV_EQUIPPED))
		return;
	if ((Item[item].flags & ITEM_STACK) && pc[owner].inventory[slot].quantity > 1) {
		pc[owner].inventory[slot].quantity--;
		NetMsg_INVCHARGES(owner, slot);
	} else {
		gMonster[owner].regrowItem = 0;
		NetMsg_ZEROINVITEM(owner, slot);
		NetMsg_REQUIVER(owner);
	}
}

void DepleteMONCharges(int owner, int item)
{
	int bound, depleted;

	if (owner < MAX_PC || !gMonster[owner].definition)
		return;
	depleted = 0;
	bound = gMonster[owner].definition->hp.count + 4;
	if (Item[item].type == ITEMTYPE_AMMO)
		bound *= 3;
	if (Item[item].flags & ITEM_STACK) {
		if (gMonster[owner].equipment[EQUIP_ALTERNATE] > 0 && Random(bound) == 0)
			depleted = 1;
	} else if (Item[item].attackKind & WEAPON_BOMB) {
		if (gMonster[owner].equipment[EQUIP_ALTERNATE] > 0 && Random(bound) == 0)
			depleted = 1;
	}
	if (depleted) {
		MONSwapWeaponEquip(owner);
		if (Item[item].type == ITEMTYPE_AMMO)
			gMonster[owner].quiver = -1;
		else
			gMonster[owner].equipment[EQUIP_ALTERNATE] = -1;
		gMonster[owner].regrowItem = 0;
	}
}

void ATQCheck(void)
{
	int i;
	GraphObj *object;
	vec3_t offset;
	int frame, j, missile;
	GraphObj *parent;
	int slot, owner, effectReady;
	vec3_t origin;
	int index, item, target;
	GraphObj *child;
	char message[256];
	int ready, sequence;
	mat3_t orientation;
	int active, eventReady;
	vec3_t dest;

	for (j = 0; j < ATQkevidx;) {
		owner = ATQKev[j].owner;
		sequence = gMonster[owner].sequence;
		parent = gMonster[owner].object;
		ready = 0;
		if (sequence == ATQKev[j].sequence) {
			ATQKev[j].started = 1;
			if (parent->model->sequences[sequence].first + ATQKev[j].frame <= parent->frame)
				ready = 1;
		} else if (ATQKev[j].started)
			ready = 1;
		if (ready) {
			switch (ATQKev[j].action) {
			case ACTION_ATTACH:
				item = ATQKev[j].item;
				if (item) {
					LoadAttachItemObject(Item[item].model, owner, ATQKev[j].attachment, item);
					NetMsg_NEWATTACH(owner, item, ATQKev[j].attachment);
				}
				if (ATQKev[j].sound >= 0)
					NetMsg_SFX_Ex(ATQKev[j].sound, SFXKIND_MONSTER, owner, 0);
				break;
			}
			ATQkevidx--;
			for (i = j; i < ATQkevidx; i++)
				ATQKev[i] = ATQKev[i + 1];
		} else
			j++;
	}

	for (i = 0; i < ATQsfxidx;) {
		owner = ATQSfx[i].owner;
		sequence = gMonster[owner].sequence;
		parent = gMonster[owner].object;
		ready = 0;
		if (sequence == ATQSfx[i].sequence) {
			ATQSfx[i].started = 1;
			if (parent->model->sequences[sequence].event <= parent->frame)
				ready = 1;
		} else if (ATQSfx[i].started)
			ready = 1;
		if (ready) {
			NetMsg_SFX_Ex(ATQSfx[i].sound, SFXKIND_MONSTER, owner, 0);
			ATQsfxidx--;
			for (j = i; j < ATQsfxidx; j++)
				ATQSfx[j] = ATQSfx[j + 1];
		} else
			i++;
	}

	for (j = 0; j < ATQevidx;) {
		owner = ATQEvent[j].owner;
		sequence = gMonster[owner].sequence;
		parent = gMonster[owner].object;
		eventReady = 0;
		if (sequence == ATQEvent[j].sequence) {
			ATQEvent[j].started = 1;
			if (parent->model->sequences[sequence].event <= parent->frame)
				eventReady = 1;
		} else if (ATQEvent[j].started)
			eventReady = 1;
		if (eventReady) {
			switch (ATQEvent[j].action) {
			case ACTION_FIGHT:
				if (ExecFight(owner, ATQEvent[j].target, ATQEvent[j].value, message)) {
					CombatMessage(0, message, 1000, COLOR_WHITE);
					OutputRDMsg();
				}
				break;
			case ACTION_SPELL:
				if (ATQEvent[j].target <= 0)
					SpellCollide(ATQEvent[j].value, owner, ATQEvent[j].target, gMonster[owner].object->collBase);
				else
					SpellCollide(ATQEvent[j].value, owner, ATQEvent[j].target, gMonster[ATQEvent[j].target].object->collBase);
				break;
			case ACTION_STEAL:
				ExecSteal(owner, ATQEvent[j].target);
				break;
			case ACTION_SMASH:
				ExecSmash(owner, ATQEvent[j].target);
				break;
			case ACTION_DETACH:
				slot = ATQEvent[j].value;
				if (parent->attachments[slot]) {
					child = parent->attachments[slot];
					GraphObj_UnAttachObject(parent, slot);
					index = AttachToItemObject(child);
					child->flags &= ~OBJF_NOPHYSICS;
					Terrain_MoveObject(gTerrain, child, child->position);
					AddOList(child, child->position);
					GraphObj_CalcCollBase(child, child->position);
					AddWorldItemList(child->objID & OBJID_INDEX);
					NetMsg_DETACHITEM(owner, slot, index);
				}
				break;
			}
			ATQevidx--;
			for (i = j; i < ATQevidx; i++)
				ATQEvent[i] = ATQEvent[i + 1];
		} else
			j++;
	}

	for (i = 0; i < ATQmslidx;) {
		owner = ATQMsl[i].owner;
		target = ATQMsl[i].target;
		sequence = gMonster[owner].sequence;
		parent = gMonster[owner].object;
		ready = 0;
		if (sequence == ATQMsl[i].sequence) {
			ATQMsl[i].started = 1;
			if (parent->model->sequences[sequence].event <= parent->frame)
				ready = 1;
		} else if (ATQMsl[i].started)
			ready = 1;
		if (ready) {
			child = 0;
			slot = ATTACH_ARROW_A;
			if (!ATQMsl[i].thrown) {
				slot = ATTACH_SWORD_L;
				parent = gMonster[owner].object;
				child = parent->attachments[slot];
			} else if (ATQMsl[i].thrown == 1) {
				slot = ATTACH_SWORD_R;
				parent = gMonster[owner].object;
				child = parent->attachments[slot];
			}
			if (child) {
				object = gMonster[owner].object;
				frame = object->frame;
				GraphObj_UnAttachObject(object, slot);
				missile = AttachToItemObject(child);
				child->flags |= OBJF_NOPHYSICS;
				if (owner < MAX_PC && ATQMsl[i].ammoSlot != -1 && pc[owner].inventory[ATQMsl[i].ammoSlot].id == ATQMsl[i].ammo) {
					gTerrObjExt[missile] = ObjExt_Create(missile, OEXT_ITEM);
					memcpy(&gTerrObjExt[missile]->item, &pc[owner].inventory[ATQMsl[i].ammoSlot], sizeof(ItemSlot));
					if (gTerrObjExt[missile]->item.quantity > 1)
						gTerrObjExt[missile]->item.quantity = 1;
				}
				gMonster[owner].object->frame = frame;
				Terrain_MoveObject(gTerrain, child, child->position);
				AddOList(child, child->position);
				GraphObj_CalcCollBase(child, child->position);
				VectorCopy(child->position, origin);
				gMonster[owner].regrowItem = ATQMsl[i].regrowItem;
				NetMsg_DETACHITEM(owner, slot, missile);
				if (owner < MAX_PC)
					DepletePCCharges(owner, ATQMsl[i].ammoSlot, ATQMsl[i].weapon, ATQMsl[i].ammo);
				else
					DepleteMONCharges(owner, ATQMsl[i].ammo);
			} else {
				VectorCopy(gMonster[owner].position, origin);
				offset[0] = 0;
				offset[1] = gMonster[owner].height * 4 / 5;
				offset[2] = 0;
				Vec3_AddVec3(origin, offset);
			}
			if (target != -1)
				Missile_Launch(owner, target, ATQMsl[i].item, child,
					MISSILEPHASE_LAUNCH, origin, ATQMsl[i].thrown, ATQMsl[i].speed,
					ATQMsl[i].tracking, ATQMsl[i].weapon, ATQMsl[i].ammo,
					ATQMsl[i].penetration, ATQMsl[i].hitBonus, ATQMsl[i].enchantLevel, ATQMsl[i].damage);
			ATQmslidx--;
			for (j = i; j < ATQmslidx; j++)
				ATQMsl[j] = ATQMsl[j + 1];
		} else
			i++;
	}

	for (j = 0; j < ATQefxidx;) {
		owner = ATQEfx[j].owner;
		target = ATQEfx[j].target;
		sequence = gMonster[owner].sequence;
		parent = gMonster[owner].object;
		effectReady = 0;
		if (sequence == ATQEfx[j].sequence) {
			ATQEfx[j].started = 1;
			if (parent->model->sequences[sequence].event <= parent->frame)
				effectReady = 1;
		} else if (ATQEfx[j].started)
			effectReady = 1;
		if (effectReady) {
			slot = ATQEfx[j].attachment;
			if (slot != -1) {
				if (GraphObj_ValidAttach(gMonster[owner].object, slot))
					GraphObj_CalcAttachBase(gMonster[owner].object, slot, origin);
				else
					slot = -1;
			}
			if (slot == -1) {
				VectorCopy(gMonster[owner].position, origin);
				offset[0] = 0;
				offset[1] = gMonster[owner].height * 0.75;
				offset[2] = 128;
				Vec3_MulMat3(offset, gMonster[owner].matrix);
				Vec3_AddVec3(origin, offset);
			}
			active = 1;
			if (ATQEfx[j].flags & EFXF_PROPTARGET) {
				if (gTerrObj[target & OBJID_INDEX]) {
					VectorCopy(gTerrObj[target & OBJID_INDEX]->collBase, dest);
					VecBaseToDestDirMat(origin, dest, orientation);
					NetMsg_EFX(ATQEfx[j].effect, origin, orientation, dest, owner, target, ATQEfx[j].spell, ATQEfx[j].flags, slot);
					active = 0;
				}
			} else if (target != -1) {
				VectorCopy(gMonster[target].position, dest);
				dest[1] += gMonster[target].height * 0.75;
				VecBaseToDestDirMat(origin, dest, orientation);
				NetMsg_EFX(ATQEfx[j].effect, origin, orientation, dest, owner, target, ATQEfx[j].spell, ATQEfx[j].flags, slot);
				active = 0;
			}
			if (active) {
				VectorCopy(gMonster[owner].position, dest);
				offset[0] = 0;
				offset[1] = 0;
				offset[2] = 8192;
				Vec3_MulMat3(offset, gMonster[owner].matrix);
				Vec3_AddVec3(dest, offset);
				NetMsg_EFX(ATQEfx[j].effect, origin, gMonster[owner].matrix, dest, owner, target, ATQEfx[j].spell, ATQEfx[j].flags,
				    slot);
			}
			ATQefxidx--;
			for (i = j; i < ATQefxidx; i++)
				ATQEfx[i] = ATQEfx[i + 1];
		} else
			j++;
	}
}

void InitATQList(void)
{
	ATQkevidx = 0;
	ATQsfxidx = 0;
	ATQefxidx = 0;
	ATQmslidx = 0;
	ATQevidx = 0;
	ATQanmidx = 0;
}
