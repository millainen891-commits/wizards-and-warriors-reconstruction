#include <string.h>
#include "graphobj.h"
#include "aset.h"
#include "model.h"
#include "d6glob.h"
#include "asets.h"

extern int Random(int);

int ASetLoaded(GraphObj *object, int sequence)
{
	return (object->model->stateBits[sequence / 8] &
	    (1u << (sequence % 8))) != 0;
}

int ASetRandom(int actor, int base, int count)
{
	int offset, i, seq;

	if (gMonster[actor].flags & MONF_RIDING)
		return 0;
	if (count < 1)
		count = 1;
	offset = Random(count);
	for (i = 0; i < count; i++) {
		seq = base + offset;
		if (ASetLoaded(gMonster[actor].object, seq))
			return offset;
		offset = (offset + 1) % count;
	}
	return 0;
}

int ASetRandSeq(int actor, int base, int count, int *out)
{
	int ids[16], n, written, i, seq;

	if (gMonster[actor].flags & MONF_RIDING)
		return 0;
	if (count < 1)
		count = 1;
	memset(ids, 0, sizeof ids);
	n = 0;
	for (i = 0; i < count; i++) {
		seq = base + i;
		if (ASetLoaded(gMonster[actor].object, seq))
			ids[n++] = seq;
	}
	if (n <= 0)
		return 0;
	written = 0;
	while (written < n) {
		i = Random(n);
		if (ids[i] != -1) {
			out[written++] = ids[i];
			ids[i] = -1;
		}
	}
	return n;
}

void SetModelReadDefaults(int selector)
{
	memset(gDataSetFlag, 0, sizeof gDataSetFlag);
	gDataSetFlag[ASET_READY] = 1 + (selector != 0);
	gDataSetFlag[ASET_READYALT] = 1;
	gDataSetFlag[ASET_READYLOOK] = 1;
	gDataSetFlag[ASET_READYVARA] = 1;
	gDataSetFlag[ASET_READYVARB] = 1;
	gDataSetFlag[ASET_WALKLOOP] = 1;
	gDataSetFlag[ASET_LEFTSTEP] = 1;
	gDataSetFlag[ASET_RIGHTSTEP] = 1;
	gDataSetFlag[ASET_RUNLOOP] = 1;
	gDataSetFlag[ASET_BACKSTEP] = 1;
	gDataSetFlag[ASET_WOUNDSM] = 1;
	gDataSetFlag[ASET_DEATH] = 1;
	gDataSetFlag[ASET_DEADDOWN] = 1;
	gDataSetFlag[ASET_FLYLOOP] = 1;
	gDataSetFlag[ASET_SNEAKLOOP] = 1;
	gDataSetFlag[ASET_CLIMBLOOP] = 1;
	gDataSetFlag[ASET_CLIMBDOWNLOOP] = 1;
	gDataSetFlag[ASET_COMBATREADY] = 1 + (selector != 0);
	gDataSetFlag[ASET_COMBATREADYALT] = 1;
	gDataSetFlag[ASET_SWLFTSWING] = 1;
	gDataSetFlag[ASET_SWORDSWING] = 1 + (selector != 0);
	gDataSetFlag[ASET_SWORDCHOP] = 1;
	gDataSetFlag[ASET_SWORDJAB] = 1;
	gDataSetFlag[ASET_SWORDBLOCK] = 1;
	gDataSetFlag[ASET_POLESTAB] = 1;
	gDataSetFlag[ASET_POLECHOP] = 1;
	gDataSetFlag[ASET_POLEJAB] = 1;
	gDataSetFlag[ASET_POLETHROW] = 1;
	gDataSetFlag[ASET_BACKHAND] = 1;
	gDataSetFlag[ASET_LONGBOW] = 1;
	gDataSetFlag[ASET_CROSSBOW] = 1;
	gDataSetFlag[ASET_THROW] = 1;
	gDataSetFlag[ASET_BLOCKINIT] = 1;
	gDataSetFlag[ASET_PUNCH] = 1;
	gDataSetFlag[ASET_PUNCHDOUBLE] = 1 + (selector != 0);
	gDataSetFlag[ASET_KICK] = 1;
	gDataSetFlag[ASET_KICKFLY] = 1;
	gDataSetFlag[ASET_SPELLA] = 1;
	gDataSetFlag[ASET_SPELLC] = 1;
	gDataSetFlag[ASET_SPELLD] = 1;
	gDataSetFlag[ASET_USELEFT] = 1;
	gDataSetFlag[ASET_USEITEM] = 1 + (selector != 0);
	gDataSetFlag[ASET_GAZEINIT] = 1;
	gDataSetFlag[ASET_HEALME] = 1;
	gDataSetFlag[ASET_BITEINIT] = 1;
	gDataSetFlag[ASET_CLAW] = 1;
	gDataSetFlag[ASET_CLAWLEFT] = 1;
	gDataSetFlag[ASET_STING] = 1;
	gDataSetFlag[ASET_HEADBUTT] = 1;
	gDataSetFlag[ASET_BREATHINIT] = 1;
	gDataSetFlag[ASET_JUMPLAND] = 1;
	gDataSetFlag[ASET_JUMP] = 1;
	gDataSetFlag[ASET_FALL] = 1;
	gDataSetFlag[ASET_STEAL] = 1;
	gDataSetFlag[ASET_PICKINIT] = 1;
	gDataSetFlag[ASET_PICKLOOP] = 0;
	gDataSetFlag[ASET_PICKEND] = 0;
	gDataSetFlag[ASET_ENTRY] = 1;
	gDataSetFlag[ASET_EXIT] = 1;
	gDataSetFlag[ASET_HORSEREADY] = 1;
	gDataSetFlag[ASET_HORSESWING] = 1;
	gDataSetFlag[ASET_HORSETHROW] = 1;
	gDataSetFlag[ASET_HORSELBOW] = 1;
	gDataSetFlag[ASET_HORSEWOUND] = 1;
	gDataSetFlag[ASET_HORSEDEATH] = 1;
	gDataSetFlag[ASET_HORSEJUMP] = 1;
	gDataSetFlag[ASET_HORSESPELL] = 1;
	gDataSetFlag[ASET_HORSEUSE] = 1;
	gDataSetFlag[ASET_SWIMREADY] = 1;
	gDataSetFlag[ASET_TALKA] = 1;
	gDataSetFlag[ASET_TALKB] = 1;
	gDataSetFlag[ASET_TALKC] = 1;
	memset(gAttachSetFlag, 0, sizeof gAttachSetFlag);
	gAttachSetFlag[ATTACH_ARROW_A] = 1;
	gAttachSetFlag[ATTACH_ARROW_B] = 1;
	gAttachSetFlag[ATTACH_ARROW_D] = 1;
	gAttachSetFlag[ATTACH_ARROW_E] = 1;
	gAttachSetFlag[ATTACH_ARROW_F] = 1;
	gAttachSetFlag[ATTACH_ARROW_G] = 1;
	gAttachSetFlag[ATTACH_HELMET] = 1;
	gAttachSetFlag[ATTACH_SHIELD] = 1;
	gAttachSetFlag[ATTACH_SWORD_L] = 1;
	gAttachSetFlag[ATTACH_SWORD_R] = 1;
}

int Anim_ISReady(int sequence)
{
	return sequence == ASET_READY || sequence == ASET_READYLOOK || sequence == ASET_COMBATREADY ||
	    sequence == ASET_SWIMREADY || sequence == ASET_HORSEREADY || sequence == ASET_M2READY ||
	    sequence == ASET_FLYREADY;
}

int Anim_Ready(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	if (gMonster[i].flags & MONF_RIDING) {
		if (ASetLoaded(gMonster[i].object, ASET_HORSEREADY))
			return ASET_HORSEREADY;
	} else if (gMonster[i].motion & MOTION_UNDERWATER) {
		if (ASetLoaded(gMonster[i].object, ASET_SWIMREADY))
			return ASET_SWIMREADY;
	} else if (gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_FLYREADY))
			return ASET_FLYREADY;
	}
	if (ASetLoaded(gMonster[i].object, fallback))
		return fallback;
	return ASET_READY;
}

int Anim_Walk(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_WALKLOOP;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_FLYLOOP))
			return ASET_FLYLOOP;
	}
	if (gMonster[i].flags & MONF_RIDING) {
		if (ASetLoaded(gMonster[i].object, ASET_HORSEWALK))
			return ASET_HORSEWALK;
	} else if (gMonster[i].motion & MOTION_UNDERWATER) {
		if (ASetLoaded(gMonster[i].object, ASET_SWIMWALK))
			return ASET_SWIMWALK;
	} else if (gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_FLYLOOP))
			return ASET_FLYLOOP;
	}
	if (ASetLoaded(gMonster[i].object, fallback))
		return fallback;
	return ASET_READY;
}

int Anim_Run(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_RUNLOOP;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_FLYLOOP))
			return ASET_FLYLOOP;
	}
	if (gMonster[i].flags & MONF_RIDING) {
		if (ASetLoaded(gMonster[i].object, ASET_HORSERUN))
			return ASET_HORSERUN;
	} else if (gMonster[i].motion & MOTION_UNDERWATER) {
		if (ASetLoaded(gMonster[i].object, ASET_SWIMRUN))
			return ASET_SWIMRUN;
	} else if (gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_FLYLOOP))
			return ASET_FLYLOOP;
	}
	if (ASetLoaded(gMonster[i].object, fallback))
		return fallback;
	return ASET_READY;
}

int Anim_SwordSwing(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2BITE))
			return ASET_M2BITE;
		if (ASetLoaded(gMonster[i].object, ASET_M2ATTACK))
			return ASET_M2ATTACK;
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	return gMonster[i].flags & MONF_RIDING ? 0xb6 : fallback;
}

int Anim_Spell(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2SPELL))
			return ASET_M2SPELL;
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	return gMonster[i].flags & MONF_RIDING ? 0xbe : fallback;
}

int Anim_Useitem(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2THROW))
			return ASET_M2THROW;
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	return gMonster[i].flags & MONF_RIDING ? 0xbf : fallback;
}

int Anim_Throw(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2THROW))
			return ASET_M2THROW;
		if (ASetLoaded(gMonster[i].object, ASET_M2ATTACK))
			return ASET_M2ATTACK;
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	if (gMonster[i].flags & MONF_RIDING) {
		if (ASetLoaded(gMonster[i].object, ASET_HORSETHROW))
			return ASET_HORSETHROW;
		if (ASetLoaded(gMonster[i].object, ASET_HORSESWING))
			return ASET_HORSESWING;
		return ASET_HORSEREADY;
	}
	if (ASetLoaded(gMonster[i].object, fallback))
		return fallback;
	if (ASetLoaded(gMonster[i].object, ASET_SWORDCHOP))
		return ASET_SWORDCHOP;
	if (ASetLoaded(gMonster[i].object, ASET_SWORDSWING))
		return ASET_SWORDSWING;
	return ASET_READY;
}

int Anim_LBow(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2ATTACK))
			return ASET_M2ATTACK;
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	return gMonster[i].flags & MONF_RIDING ? 0xb8 : fallback;
}

int Anim_XBow(int index, int fallback)
{
	if (gMonster[index].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[index].flags & MONF_RIDING)
		return ASET_HORSEXBOW;
	return fallback;
}

int Anim_Wound(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2WOUNDSM))
			return ASET_M2WOUNDSM;
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	return gMonster[i].flags & MONF_RIDING ? 0xba : fallback;
}

int Anim_Death(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_DEATH;
	if (gMonster[i].flags & MONF_FLIER && (gMonster[i].motion & MOTION_FLY ||
	    gMonster[i].motion & MOTION_CRASH || gMonster[i].motion & MOTION_CRASHED)) {
		if (ASetLoaded(gMonster[i].object, ASET_M2DEATH))
			return ASET_M2DEATH;
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	return gMonster[i].flags & MONF_RIDING ? 0xbb : fallback;
}

int Anim_DeadDown(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_DEADDOWN;
	if (gMonster[i].flags & MONF_FLIER && (gMonster[i].motion & MOTION_FLY ||
	    gMonster[i].motion & MOTION_CRASH || gMonster[i].motion & MOTION_CRASHED)) {
		if (ASetLoaded(gMonster[i].object, ASET_M2DEADDOWN))
			return ASET_M2DEADDOWN;
	}
	return fallback;
}

int Anim_Jump(int index, int fallback)
{
	if (gMonster[index].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[index].flags & MONF_RIDING)
		return ASET_HORSEJUMP;
	return fallback;
}

int Anim_Misc(int index, int fallback)
{
	if (gMonster[index].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[index].flags & MONF_RIDING)
		return ASET_HORSEMISC;
	return fallback;
}

int Anim_Block(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2BLOCK))
			return ASET_M2BLOCK;
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	return gMonster[i].flags & MONF_RIDING ? 0xbc : fallback;
}

int Anim_Steal(int index, int fallback)
{
	if (gMonster[index].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[index].flags & MONF_RIDING)
		return ASET_HORSESWING;
	return fallback;
}

int Anim_TakeOff(int i, int unused_sequence)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER) {
		if (ASetLoaded(gMonster[i].object, ASET_MODE1TO2))
			return ASET_MODE1TO2;
	} else if (ASetLoaded(gMonster[i].object, ASET_FLYINIT)) {
		return ASET_FLYINIT;
	}
	return Anim_Walk(i, ASET_WALKLOOP);
}

int Anim_Landing(int i, int unused_sequence)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER) {
		if (ASetLoaded(gMonster[i].object, ASET_MODE2TO1))
			return ASET_MODE2TO1;
	} else if (ASetLoaded(gMonster[i].object, ASET_FLYEND)) {
		return ASET_FLYEND;
	}
	if (ASetLoaded(gMonster[i].object, ASET_JUMPLAND))
		return ASET_JUMPLAND;
	return Anim_Ready(i, ASET_COMBATREADY);
}

int Anim_Breath(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2BREATH))
			return ASET_M2BREATH;
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	return fallback;
}

int Anim_Talk(int i, int fallback)
{
	if (gMonster[i].flags & MONF_FAUNA)
		return ASET_READY;
	if (gMonster[i].flags & MONF_FLIER && gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_M2READY))
			return ASET_M2READY;
	}
	if (gMonster[i].flags & MONF_RIDING) {
		if (ASetLoaded(gMonster[i].object, ASET_HORSEREADY))
			return ASET_HORSEREADY;
	} else if (gMonster[i].motion & MOTION_UNDERWATER) {
		if (ASetLoaded(gMonster[i].object, fallback))
			return fallback;
		if (ASetLoaded(gMonster[i].object, ASET_TALKA))
			return ASET_TALKA;
		if (ASetLoaded(gMonster[i].object, ASET_TALKB))
			return ASET_TALKB;
		if (ASetLoaded(gMonster[i].object, ASET_TALKC))
			return ASET_TALKC;
		if (ASetLoaded(gMonster[i].object, ASET_SWIMREADY))
			return ASET_SWIMREADY;
	} else if (gMonster[i].motion & MOTION_FLY) {
		if (ASetLoaded(gMonster[i].object, ASET_FLYREADY))
			return ASET_FLYREADY;
	}
	if (ASetLoaded(gMonster[i].object, fallback))
		return fallback;
	if (ASetLoaded(gMonster[i].object, ASET_TALKA))
		return ASET_TALKA;
	if (ASetLoaded(gMonster[i].object, ASET_TALKB))
		return ASET_TALKB;
	if (ASetLoaded(gMonster[i].object, ASET_TALKC))
		return ASET_TALKC;
	return ASET_READY;
}
