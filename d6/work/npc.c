#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <fcntl.h>
#include <ctype.h>
#include "segwrite.h"
#include "graphobj.h"
#include "soundfx.h"
#include "spells.h"
#include "aset.h"
#include "dialog.h"
#include "asets.h"
#include "collide.h"
#include "combat.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "deep6.h"
#include "events.h"
#include "frate.h"
#include "globals.h"
#include "jentry.h"
#include "langutil.h"
#include "msgreq.h"
#include "nav_sys.h"
#include "pakfile.h"
#include "pccreate.h"
#include "pcskill.h"
#include "scenload.h"
#include "screen.h"
#include "soundefx.h"
#include "terrain.h"
#include "textmsg.h"
#include "townsmit.h"
#include "trange.h"
#include "treasure.h"
#include "winmain.h"
#include "menu.h"
#include "pctalk.h"
#include "monmdl.h"
#include "netmsg.h"
#include "npc.h"
#include "pcinvent.h"

u32 gNpcMBits[NPC_NUMOF];
i16 addKey[32];
char gLexiInKey[92];

int gMsgID[MAX_MSGID], gMsgIDNPC[MAX_MSGID];
int npcMsgPCNUM[MAX_NPCMSG + 1];
int npcMsgNPCMDR[MAX_NPCMSG + 1];
char *npcMsg[MAX_NPCMSG + 1];
int npcMsgNPCIDX[MAX_NPCMSG + 1];
int npcMsgNPCQA[MAX_NPCMSG + 1];

NpcPakHeader NpcPakHead;
int npcMsgMSGNUM[MAX_NPCMSG + 1];

int gLexiconKeyX = 0;
int gNpcStopTime = 0;
i16 gNpcStatus[NPC_NUMOF] = {STATUS_OK, STATUS_OK, STATUS_INANIMATE};
int gTalkCursorFlag = 0;
int gCursorTimer = 200;
int gCursorFlag = 0;
int gMsgMDRID = 1;
int npcMsgIDX = 0;
int npcMsgTimer = 0;
int gNpcMsgDialogFlag = 0;
int gLexiconListIDX = 0;
int keyListN = 0;

int gLexiconList[MAX_LEXICON];
int lexiArray[MAX_LEXICON];
char errMsg[256];
int gNPCLinkFlag[MAX_PC];
i16 Branch[MAX_BRANCH];
int cstrx;
char *keyBuff;
int debugcode;
int genResponseFlag;
int npcMsgMSGID[MAX_NPCMSG + 1];
void *code;

int codex;
NPC *gNpc;
int gScrollFlag;
int PCNUM;
int gCodeReply;
char *rspBuff;
void *strBuff;
int npcMsgRSPNUM[MAX_NPCMSG + 1];
int replyx;
int rspcstrx;

i16 keyList[64];

extern void SetNPCLinkArray(int, int);

char *gTalkString;
int ACTITEM;
int gTalkKey;
int gTalkCode;
int NPCNUM;
int ACTGOLD;
int NPCI;

extern int Random(int);

int FindKey(const char *wanted);
int GetNPCModeAnim(int owner);
void SetPCLinks(NPC *npc, int owner);
void PurgeNpcLocQ(int actor, int owner);

void NpcMakeLexiconList(int owner)
{
	int i, j, actor, member, linked, count, key;

	memset(lexiArray, 0, sizeof(lexiArray));
	for (i = 0; i < pc[owner].lexiconN; i++)
		lexiArray[abs(pc[owner].lexicon[i])] = 1;
	for (j = 0; j < numActiveNpc; j++) {
		actor = ActiveNpc[j];
		if (gMonster[actor].active && gMonster[actor].npc) {
			linked = 0;
			for (i = 0; i < gPartyN && !linked; i++) {
				member = gPartyI[i];
				if (pc[member].orderOps.banner == pc[owner].orderOps.banner && gMonster[actor].npc->link[member])
					linked = 1;
			}
			if (linked) {
				rspBuff = gMonster[actor].npc->rspBuff;
				count = TABLE_COUNT(rspBuff);
				for (i = 0; i < count; i++) {
					key = FindKey(TABLE_STRING(rspBuff, i));
					if (key != -1 && lexiArray[key])
						lexiArray[key] = 2;
				}
			}
		}
	}
	gLexiconListIDX = 0;
	for (i = 0; i < pc[owner].lexiconN; i++) {
		if (lexiArray[abs(pc[owner].lexicon[i])] == 2)
			gLexiconList[gLexiconListIDX++] = pc[owner].lexicon[i];
	}
	if (!gLexiconListIDX) {
		for (i = 0; i < pc[owner].lexiconN; i++)
			gLexiconList[gLexiconListIDX++] = pc[owner].lexicon[i];
	}
}

void PCMindMsg(int owner, int actor, const char *response)
{
	char message[256];

	message[0] = 0;
	SetDialogStringColor(message, DIALOGCOLOR_TEAL);
	strcat(message, MyName(actor));
	strcat(message, ": ");
	SetDialogStringColor(message, DIALOGCOLOR_WHITE);
	UpperCaseName(message);
	sprintf(zStr, combatstr[155], response);
	strcat(message, zStr);
	if (pc[owner].owner == gLocalPlayer || !gMultiPlayer)
		DisplayLocalMsg(message, -1, owner, 0, 0, -1, 0, 0);
	else
		NetMsg_CHATMSG(actor, owner, message);
}

void NpcMindRead(int player, int owner)
{
	char message[256];
	int count, which;

	if (gMonster[owner].active && gMonster[owner].npc) {
		rspBuff = gMonster[owner].npc->rspBuff;
		count = TABLE_COUNT(rspBuff);
		if (count > 0) {
			which = Random(count);
			strcpy(message, TABLE_STRING(rspBuff, which));
			PCMindMsg(player, owner, message);
		} else {
			strcpy(message, combatstr[193]);
			CombatMessage(0, message, 1000, COLOR_WHITE);
		}
	}
}

int NpcOKToTalk(int owner, int member)
{
	NPC *npc;
	vec4_t delta;
	int i, player, present;

	npc = gMonster[owner].npc;
	if (!npc)
		return 0;
	present = 0;
	for (i = 0; i < gPartyN; i++) {
		player = gPartyI[i];
		if (gMonster[player].active && gMonster[player].status == STATUS_OK &&
		    (player == member || npc->link[player])) {
			if (gMonster[player].mode != MODE_MOVE && gMonster[player].mode != MODE_READY)
				return 0;
			present = 1;
		}
	}
	if (!present)
		return 0;
	for (i = MAX_PC; i < gCreaturesN; i++) {
		if (!gMonster[i].active || gMonster[i].status)
			continue;
		if (gMonster[i].flags & MONF_FAUNA)
			continue;
		if ((gMonster[i].flags & MONF_PEACEFUL) || (gMonster[i].flags & MONF_IGNORE) || (gMonster[i].flags & MONF_VANISHED))
			continue;
		if (gMonster[i].flags & MONF_VANISHING)
			continue;
		if (gMonster[i].npc && gMonster[i].npc->enemy == -1)
			continue;
		if (gMonster[i].mode == MODE_HOLD || gMonster[i].mode == MODE_DIDDLEA || gMonster[i].mode == MODE_DIDDLEB ||
		    gMonster[i].mode == MODE_GUARD || (gMonster[i].mode == MODE_READY && !gMonster[i].timer))
			continue;
		player = gMonster[i].target;
		if (player >= 0 && player < MAX_PC && gMonster[player].active &&
		    (player == member || npc->link[player])) {
			DeltaVec(delta, gMonster[i].position, gMonster[player].position);
			if (delta[3] < 5120.0 && !(CameraHit(gTerrain, gMonster[i].object->collBase,
			    gMonster[player].object->collBase, 0, 0, 0) & (COLLIDE_HIT | COLLIDE_WALL)))
				return 0;
		}
	}
	return 1;
}

void UpdateNPCCursor(void)
{
	if (gTalkCursorFlag == -1) {
		gTalkCursorFlag = 1;
		gCursorFlag = 1;
		gCursorTimer = 200;
	}
	if (gCursorTimer > g_frameMS)
		gCursorTimer -= g_frameMS;
	else {
		gCursorFlag ^= 1;
		gCursorTimer = 200;
	}
}

void DisplayTalkInput(const char *input, char separator)
{
	char name[256];
	int x = 147, y = 455, i = 0;
	Point at;
	Size area;

	ClearInfoBarLine(0);
	if (input[0] == '|') {
		while (i < 128 && input[i] != separator && input[i])
			i++;
		strncpy(name, input + 1, i);
		name[i] = 0;
		UpperCaseName(name);
		SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_LIGHTBLUE);
		Text_FGSTR(FONT_DIALOG, name, x, y + 3, COLOR_WHITE);
		SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_WHITE);
		x += Font_StrWidth(FONT_DIALOG, name);
		if (input[i])
			i++;
	}
	if (input[i])
		Text_FGSTR(FONT_DIALOG, input + i, x, y + 3, separator == '>' ? COLOR_RED : COLOR_WHITE);
	UpdateNPCCursor();
	if (gCursorFlag) {
		Text_GetXY(&x, &y);
		Text_XY(x + 2, y);
		Font_FgBgSg(FONT_DIALOG, COLOR_WHITE, COLOR_BLACK, COLOR_BLACK);
		Font_DrawChar(gFont[FONT_DIALOG], 127);
	}
	at.x = 144;
	at.y = 455;
	area.width = 352;
	area.height = 17;
	Screen_UpdateArea(at, area);
}

void LocalAddKeysToPC(int owner, int count)
{
	int i, j, key, fresh, changed = 0;

	for (i = 0; i < count; i++) {
		key = addKey[i];
		fresh = 1;
		for (j = 0; j < pc[owner].lexiconN && fresh; j++) {
			if (key == abs(pc[owner].lexicon[j]))
				fresh = 0;
		}
		if (fresh) {
			pc[owner].lexicon[pc[owner].lexiconN++] = -abs(key);
			changed = 1;
		}
	}
	if (gPCReadyMode[owner] == ACTION_TALK && owner == gPCaop) {
		gLexiClear = 1;
		if (changed)
			PCLexicon[owner].top = (gLexiconListIDX / MAX_TALKROW) * MAX_TALKROW;
	}
}

void LocalAddKeys(int actor, int owner, int count)
{
	int i, member;

	SetNPCLinkArray(actor, owner);
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (pc[member].owner == gLocalPlayer && gNPCLinkFlag[member])
			LocalAddKeysToPC(member, count);
	}
}

void ReleaseReplyLock(int owner, int member, int response)
{
	PCReply[member].active = 0;
	if (pc[member].owner == gLocalPlayer) {
		gLexiClear = 1;
		if (gNpcMsgDialogFlag && gDialogQueueTimer == DIALOGTIME_REPLY &&
		    npcMsgNPCQA[0] && npcMsgNPCIDX[0] == owner &&
		    npcMsgPCNUM[0] == member && npcMsgRSPNUM[0] == response)
			gDialogQueueTimer = -1;
	}
}

u32 NpcMsgTime(const char *message)
{
	return strlen(message) * 50 + 1000;
}

void MoveNPCMSG(int dest, int src)
{
	npcMsg[dest] = npcMsg[src];
	npcMsgNPCIDX[dest] = npcMsgNPCIDX[src];
	npcMsgNPCMDR[dest] = npcMsgNPCMDR[src];
	npcMsgPCNUM[dest] = npcMsgPCNUM[src];
	npcMsgNPCQA[dest] = npcMsgNPCQA[src];
	npcMsgMSGNUM[dest] = npcMsgMSGNUM[src];
	npcMsgRSPNUM[dest] = npcMsgRSPNUM[src];
	npcMsgMSGID[dest] = npcMsgMSGID[src];
}

void PopNPCMSG(int slot)
{
	int i;

	if (npcMsg[slot])
		free(npcMsg[slot]);
	npcMsgIDX--;
	for (i = slot; i < npcMsgIDX; i++)
		MoveNPCMSG(i, i + 1);
	npcMsg[npcMsgIDX] = 0;
}

void PurgeNpcMsgQueue(int actor, int owner)
{
	int i, member, j;

	if (owner == -1) {
		for (j = 0; j < gPartyN; j++) {
			member = gPartyI[j];
			if (PCReply[member].active && PCReply[member].actor == actor)
				ReleaseReplyLock(PCReply[member].actor, member, PCReply[member].response);
		}
	} else if (PCReply[owner].active && PCReply[owner].actor == actor)
		ReleaseReplyLock(PCReply[owner].actor, owner, PCReply[owner].response);

	i = 0;
	while (i < npcMsgIDX) {
		if (npcMsgNPCIDX[i] == actor && (owner == -1 || npcMsgPCNUM[i] == owner)) {
			if (npcMsgNPCMDR[i] && npcMsgMSGID[i])
				ValidMSGID(npcMsgMSGID[i]);
			if (!i && gNpcMsgDialogFlag) {
				npcMsgNPCMDR[0] = 0;
				gDialogQueueTimer = -1;
				i++;
			} else
				PopNPCMSG(i);
		} else
			i++;
	}
}

void SetNPCLinkArray(int actor, int owner)
{
	NPC *npc;
	int i, j, member, other;

	memset(gNPCLinkFlag, 0, sizeof(gNPCLinkFlag));
	if (owner != -1)
		gNPCLinkFlag[owner] = 1;
	if (actor >= 0) {
		npc = gMonster[actor].npc;
		if (npc) {
			for (i = 0; i < gPartyN; i++) {
				member = gPartyI[i];
				if (gBannerLeader[pc[member].orderOps.banner] == owner)
					gNPCLinkFlag[member] = 1;
				if (npc->link[gBannerLeader[pc[member].orderOps.banner]])
					gNPCLinkFlag[member] = 1;
				if (pc[member].orderOps.banner == pc[owner].orderOps.banner)
					gNPCLinkFlag[member] = 1;
				if (npc->link[member]) {
					gNPCLinkFlag[member] = 1;
					for (j = 0; j < gPartyN; j++) {
						other = gPartyI[j];
						if (pc[other].orderOps.banner == pc[member].orderOps.banner)
							gNPCLinkFlag[other] = 1;
					}
				}
			}
		}
	}
}

void MakeNPCJournalEntry(void)
{
	int i, member;
	const char *message;
	NPC *npc = gMonster[npcMsgNPCIDX[0]].npc;

	if (npc) {
		SetNPCLinkArray(npcMsgNPCIDX[0], npcMsgPCNUM[0]);
		for (i = 0; i < gPartyN; i++) {
			member = gPartyI[i];
			if (pc[member].owner == gLocalPlayer && gNPCLinkFlag[member]) {
				message = npcMsgMSGNUM[0] == -1 ? npcMsg[0] : 0;
				PCJournalEntry(member, npcMsgPCNUM[0], gMonster[npcMsgNPCIDX[0]].npcId,
				    npcMsgMSGNUM[0], message);
			}
		}
		if (npcMsgMSGNUM[0] != -1)
			ClearJournalNpcKey(npcMsgPCNUM[0], gMonster[npcMsgNPCIDX[0]].npcId);
	}
}

void NpcMsgAddKeys(const char *message, int actor, int owner)
{
	int key, i;
	int count = 0;
	int length;
	char word[256];

	for (i = 0; message[i]; i++) {
		if (message[i] == '~') {
			i++;
			length = 0;
			while (message[i] && message[i] != '~') {
				if (message[i] == '_')
					word[length++] = ' ';
				else
					word[length++] = message[i];
				i++;
			}
			word[length] = 0;
			key = FindKey(word);
			if (key != -1)
				addKey[count++] = key;
			if (!message[i]) {
				i--;
				if (count > 0 && key != -1)
					count--;
			}
		}
	}
	if (count > 0)
		LocalAddKeys(actor, owner, count);
}

int NpcMsgTalker(int index)
{
	if (index)
		D6Err("NpcMsgTalker Message INDEX != 0");
	if (npcMsgNPCIDX[0] < 0 || npcMsgMSGNUM[0] == -1) {
		if (npcMsgPCNUM[0] >= 0 && npcMsgPCNUM[0] < MAX_PC)
			return npcMsgPCNUM[0];
	}
	return npcMsgNPCIDX[0];
}

void NpcTalkAnimEnd(int owner)
{
	if (!(gMonster[owner].flags & MONF_TALKANIM))
		return;
	gMonster[owner].flags &= ~MONF_TALKANIM;
	if (!gMonster[owner].active || !gMonster[owner].npc || gMonster[owner].status >= STATUS_DEAD ||
	    gMonster[owner].npcId == NPC_GEZERREDRA2 ||
	    (gMonster[owner].npcId == NPC_SKESERDA && gMonster[owner].mode == MODE_DIDDLEA))
		return;
	if (gMonster[owner].mode == MODE_READY || gMonster[owner].mode == MODE_GUARD || gMonster[owner].mode == MODE_DIDDLEA ||
	    gMonster[owner].mode == MODE_DIDDLEB || gMonster[owner].mode == MODE_WAIT) {
		gMonster[owner].animation = Anim_Talk(owner, GetNPCModeAnim(owner));
		gMonster[owner].flags |= MONF_SKIPANIM;
		NextMonsterAnimSet(owner, gMonster[owner].animation, -1, -1, -1);
	}
}

void NpcMsgTerminate(int index)
{
	int actor;
	int i, found, member;
	NPC *npc;

	if (index)
		D6Err("NpcMsgTerminate Message INDEX != 0");
	gNpcMsgDialogFlag = 0;
	if (npcMsgIDX <= 0) {
		npcMsgIDX = 0;
		return;
	}
	actor = npcMsgNPCIDX[0];
	if (actor != -1 && gMonster[actor].active && gMonster[actor].npc) {
		if (actor != -1 && npcMsgMSGNUM[0] != -1)
			NpcTalkAnimEnd(actor);
		if (npcMsgNPCIDX[0] != -1 && npcMsgNPCMDR[0] && !npcMsgNPCQA[0]) {
			if (pc[npcMsgPCNUM[0]].owner == gLocalPlayer)
				NetMsg_NPCMDR(npcMsgNPCIDX[0], npcMsgPCNUM[0], npcMsgNPCMDR[0], npcMsgMSGID[0]);
			else {
				npc = gMonster[npcMsgNPCIDX[0]].npc;
				found = -1;
				if (npc) {
					for (i = 0; i < gPartyN && found == -1; i++) {
						member = gPartyI[i];
						if (pc[member].owner == gLocalPlayer && npc->link[member])
							found = member;
					}
				}
				if (found != -1)
					NetMsg_NPCMDR(npcMsgNPCIDX[0], found, npcMsgNPCMDR[0], npcMsgMSGID[0]);
			}
		}
	}
	PopNPCMSG(0);
	if (npcMsgIDX < 0)
		npcMsgIDX = 0;
}

void NpcTalkAnim(int owner, int immediate)
{
	int sequences[16], third, base, count, first, last, canFly, second;

	if (!gMonster[owner].active || !gMonster[owner].npc || gMonster[owner].status >= STATUS_DEAD ||
	    gMonster[owner].npcId == NPC_GEZERREDRA2 || (gMonster[owner].npcId == NPC_SKESERDA && gMonster[owner].mode == MODE_DIDDLEA))
		return;
	canFly = 0;
	if (gMonster[owner].definition && gMonster[owner].definition->model == MONMDL_CET)
		canFly = 1;
	if (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_GUARD && gMonster[owner].mode != MODE_DIDDLEA &&
	    gMonster[owner].mode != MODE_DIDDLEB && gMonster[owner].mode != MODE_WAIT)
		return;
	if (gMonster[owner].motion & MOTION_FLY) {
		if (!canFly)
			return;
	}
	base = GetNPCModeAnim(owner);
	count = ASetRandSeq(owner, ASET_TALKA, 3, sequences);
	first = count > 0 ? sequences[0] : base;
	second = count > 1 ? sequences[1] : count > 0 ? sequences[0] : -1;
	third = count > 2 ? sequences[2] : count > 1 ? sequences[Random(2)] : count > 0 ? sequences[0] : -1;
	last = count > 0 ? base : -1;
	if (immediate) {
		gMonster[owner].animation = Anim_Talk(owner, first);
		gMonster[owner].flags |= MONF_SKIPANIM;
	}
	NextMonsterAnimSet(owner, first, second, third, last);
	gMonster[owner].flags |= MONF_TALKANIM;
}

int NpcMsgStartDialog(int index)
{
	int actor, time;

	if (index)
		D6Err("NpcMsgStartDialog Message INDEX != 0");
	actor = npcMsgNPCIDX[0];
	if (actor != -1 && (!gMonster[actor].active || !gMonster[actor].npc))
		return -1;
	gNpcMsgDialogFlag = 1;
	if (npcMsgNPCIDX[0] != -1) {
		if (npcMsgMSGNUM[0] != -1)
			PlayPCTalk(npcMsgNPCIDX[0], npcMsgMSGNUM[0], 'C');
		else if (npcMsgPCNUM[0] >= 0 && npcMsgPCNUM[0] < MAX_PC)
			gTalkBit[npcMsgPCNUM[0]] = -1;
	} else if (npcMsgPCNUM[0] >= 0 && npcMsgPCNUM[0] < MAX_PC)
		gTalkBit[npcMsgPCNUM[0]] = -1;
	NpcMsgAddKeys(npcMsg[0], npcMsgNPCIDX[0], npcMsgPCNUM[0]);
	time = -1;
	if (npcMsgNPCIDX[0] != -1 || npcMsgPCNUM[0] == -1)
		time = NpcMsgTime(npcMsg[0]);
	if (actor != -1 && npcMsgMSGNUM[0] != -1)
		NpcTalkAnim(actor, 1);
	if (npcMsgNPCIDX[0] != -1 && npcMsgPCNUM[0] != -1)
		MakeNPCJournalEntry();
	if (npcMsgNPCIDX[0] != -1 && npcMsgNPCQA[0]) {
		NetMsg_RLOCK(npcMsgNPCIDX[0], npcMsgPCNUM[0], npcMsgNPCMDR[0], npcMsgNPCQA[0], npcMsgRSPNUM[0]);
		time = DIALOGTIME_REPLY;
		if (npcMsgNPCMDR[0] && npcMsgMSGID[0])
			ValidMSGID(npcMsgMSGID[0]);
		npcMsgNPCMDR[0] = 0;
	}
	return time;
}

void CheckNpcMsgQueue(void)
{
	int actor, j, i, status, found;

	if (npcMsgIDX <= 0 || gNpcMsgDialogFlag)
		return;

	found = 0;
	i = 0;
	while (i < npcMsgIDX && !found) {
		actor = npcMsgNPCIDX[i];
		status = 1;
		if (actor != -1) {
			gNpc = gMonster[actor].npc;
			if (gNpc) {
				if ((gNpc->link[gPCaop] && !npcMsgNPCQA[i]) || npcMsgPCNUM[i] == gPCaop) {
					if ((gMonster[actor].flags & MONF_SAFETALK) &&
					    !NpcOKToTalk(actor, npcMsgPCNUM[i]))
						status = 0;
				} else
					status = 0;
			} else
				status = -1;
		}

		switch (status) {
		case 0:
			i++;
			break;
		case 1:
			if (i > 0) {
				MoveNPCMSG(npcMsgIDX, i);
				for (j = i; j > 0; j--)
					MoveNPCMSG(j, j - 1);
				MoveNPCMSG(0, npcMsgIDX);
			}
			found = 1;
			break;
		case -1:
			PopNPCMSG(i);
			break;
		}
	}

	if (found) {
		QueueDialogMsgNPC(npcMsg[0], 0);
		gNpcMsgDialogFlag = 1;
	}
}

void DisplayLocalMsg(const char *text, int npc, int member, int mdr,
	int question, int message, int id, int response)
{
	if (npcMsgIDX >= MAX_NPCMSG - 1)
		return;
	npcMsg[npcMsgIDX] = D6malloc(strlen(text) + 2);
	strcpy(npcMsg[npcMsgIDX], text);
	npcMsgPCNUM[npcMsgIDX] = member;
	npcMsgNPCIDX[npcMsgIDX] = npc;
	npcMsgNPCQA[npcMsgIDX] = question;
	npcMsgNPCMDR[npcMsgIDX] = mdr;
	npcMsgMSGNUM[npcMsgIDX] = message;
	npcMsgRSPNUM[npcMsgIDX] = response;
	npcMsgMSGID[npcMsgIDX] = id;
	npcMsgIDX++;
}

void AddMSGID(int id, int npc)
{
	long i;

	for (i = 0; i < MAX_MSGID; i++) {
		if (!gMsgID[i]) {
			gMsgID[i] = id;
			gMsgIDNPC[i] = npc;
			return;
		}
	}
}

int ValidMSGID(int id)
{
	long i;

	if (!id)
		return 0;
	for (i = 0; i < MAX_MSGID; i++) {
		if (gMsgID[i] == id) {
			gMsgID[i] = 0;
			return 1;
		}
	}
	return 0;
}

void PurgeMSGID(void)
{
	long i;

	for (i = 0; i < MAX_MSGID; i++)
		gMsgID[i] = 0;
}

void DisplayResponse(const char *text, int npc, int mdr, int question, int message, int response)
{
	int id = 0, owner;

	if (mdr) {
		id = gMsgMDRID + 1;
		if (++gMsgMDRID <= 0)
			gMsgMDRID = 1;
		AddMSGID(id, npc);
	}
	owner = question > 0 ? gPCaop : PCNUM;
	NetMsg_NPCMSG(NPCI, text, npc, owner, mdr, question, message, id, response);
	if (NPCI != -1 && gMonster[NPCI].npc && gMonster[NPCI].npc->enemy == -1)
		gNpcStopTime = MINUTE;
}

int DecodeString(char *out, const char *text, int member)
{
	int i = 0, length = 0;

	while (text[i]) {
		if (text[i] == '$') {
			if (text[++i] == 'N') {
				out[length] = 0;
				strcat(out, MyName(member));
				length = strlen(out);
			} else
				out[length++] = text[i];
		} else
			out[length++] = text[i];
		i++;
	}
	out[length] = 0;
	return length;
}

int KeyType(int index)
{
	return ((LexiKey *)(keyBuff + KEY_OFFSET(index)))->type;
}

int FindKey(const char *wanted)
{
	int i, offset;

	for (i = 0, offset = KEY_OFFSET(0); i < gLexiconKeyX; i++, offset += sizeof(LexiKey)) {
		if (!stricmp(KEY_AT(offset), wanted))
			return i;
	}
	return -1;
}

int NPCFindLocalKeyword(int actor, const char *key)
{
	int i, count;

	if (!gMonster[actor].active || !gMonster[actor].npc)
		return 0;
	rspBuff = gMonster[actor].npc->rspBuff;
	count = TABLE_COUNT(rspBuff);
	for (i = 0; i < count; i++) {
		if (!stricmp(TABLE_STRING(rspBuff, i), key))
			return 1;
	}
	return 0;
}

char *stristr(const char *haystack, const char *needle)
{
	char text[256], key[256];

	strncpy(text, haystack, sizeof(text) - 1);
	text[sizeof(text) - 1] = 0;
	strncpy(key, needle, sizeof(key) - 1);
	key[sizeof(key) - 1] = 0;
	strupr(text);
	strupr(key);
	return strstr(text, key);
}

int FindInputKey(int actor, const char *input)
{
	int i, j, maxWords, key, keyIndex, scan, words;
	char *word, clean[256];

	strcpy(clean, input);
	for (i = 0; clean[i]; i++) {
		if (clean[i] >= 'A' && clean[i] <= 'Z')
			continue;
		if (clean[i] >= 'a' && clean[i] <= 'z')
			continue;
		if (clean[i] >= '0' && clean[i] <= '9')
			continue;
		if (clean[i] == '\'')
			continue;
		clean[i] = ' ';
	}
	keyListN = 0;
	for (keyIndex = KEY_OFFSET(0), i = 0; i < gLexiconKeyX; i++, keyIndex += sizeof(LexiKey)) {
		if (stristr(clean, KEY_AT(keyIndex)))
			keyList[keyListN++] = i;
	}
	if (!keyListN)
		return -1;
	if (actor == -1)
		return keyList[0];
	for (scan = 0; scan < keyListN; scan++) {
		word = KEY_TEXT(keyList[scan]);
		if (!NPCFindLocalKeyword(actor, word))
			keyList[scan] = -1;
	}
	maxWords = 0;
	keyIndex = -1;
	for (j = 0; j < keyListN; j++) {
		if (keyList[j] != -1) {
			key = keyList[j];
			word = KEY_TEXT(key);
			words = 0;
			scan = 0;
			for (i = 0; word[i]; i++) {
				if (word[i] == ' ')
					scan = 0;
				else if (!scan) {
					scan = 1;
					words++;
				}
			}
			if (words > maxWords) {
				maxWords = words;
				keyIndex = key;
			}
		}
	}
	return keyIndex;
}

void PCChatMsg(int owner, int target, int key, const char *text)
{
	char message[256];
	int length;
	const char *word;

	if (key == -1)
		word = text;
	else
		word = KEY_TEXT(key);
	message[0] = 0;
	SetDialogStringColor(message, DIALOGCOLOR_LIGHTBLUE);
	strcat(message, MyName(owner));
	strcat(message, ": ");
	SetDialogStringColor(message, DIALOGCOLOR_WHITE);
	UpperCaseName(message);
	strcat(message, word);
	length = strlen(message);
	if (length > 0) {
		length--;
		if (message[length] != '.' && message[length] != '?' && message[length] != '!')
			strcat(message, "...");
	}
	NetMsg_CHATMSG(owner, target, message);
}

void PCLocalMsg(int owner, int target, int key, const char *text)
{
	char message[256];
	int length;
	const char *word;

	if (key == -1)
		word = text;
	else
		word = KEY_TEXT(key);
	message[0] = 0;
	SetDialogStringColor(message, DIALOGCOLOR_LIGHTBLUE);
	strcat(message, MyName(owner));
	strcat(message, ": ");
	SetDialogStringColor(message, DIALOGCOLOR_WHITE);
	UpperCaseName(message);
	strcat(message, word);
	length = strlen(message);
	if (length > 0) {
		length--;
		if (message[length] != '.' && message[length] != '?' && message[length] != '!')
			strcat(message, "...");
	}
	DisplayLocalMsg(message, -1, owner, 0, 0, -1, 0, 0);
}

void ResponseMsg(const char *text, int mdr, int question, int message, int response)
{
	char out[256];
	int i, length;

	if (!*text)
		return;
	out[0] = 0;
	SetDialogStringColor(out, DIALOGCOLOR_GOLD);
	strcat(out, MyName(NPCI));
	strcat(out, ": ");
	SetDialogStringColor(out, DIALOGCOLOR_WHITE);
	length = strlen(out);
	for (i = 0; text[i]; i++) {
		if (text[i] == '$') {
			if (text[++i] == 'N') {
				out[length] = 0;
				strcat(out, MyName(PCNUM));
				length = strlen(out);
			} else
				out[length++] = text[i];
		} else if (text[i] == '@') {
			out[length] = 0;
			DisplayResponse(out, NPCI, mdr, question, message, response);
			out[0] = 0;
			SetDialogStringColor(out, DIALOGCOLOR_GOLD);
			strcat(out, MyName(NPCI));
			strcat(out, ": ");
			SetDialogStringColor(out, DIALOGCOLOR_WHITE);
			length = strlen(out);
		} else
			out[length++] = text[i];
	}
	out[length] = 0;
	DisplayResponse(out, NPCI, mdr, question, message, response);
}

void PCReplyMsg(int owner, int reply)
{
	char message[256], decoded[256];
	int length;

	message[0] = 0;
	SetDialogStringColor(message, DIALOGCOLOR_LIGHTBLUE);
	strcat(message, MyName(owner));
	strcat(message, ": ");
	SetDialogStringColor(message, DIALOGCOLOR_WHITE);
	UpperCaseName(message);
	DecodeString(decoded, TABLE_STRING(strBuff, reply), owner);
	strcat(message, decoded);
	length = strlen(message);
	if (length > 0) {
		length--;
		if (message[length] != '.' && message[length] != '?' && message[length] != '!')
			strcat(message, "...");
	}
	DisplayResponse(message, NPCI, 0, 0, -1, 0);
}

void NPCTalkFromPC(int actor, int key, char *text)
{
	char message[256];
	int last;

	message[0] = 0;
	SetDialogStringColor(message, DIALOGCOLOR_LIGHTBLUE);
	strcat(message, MyName(PCNUM));
	strcat(message, ": ");
	SetDialogStringColor(message, DIALOGCOLOR_WHITE);
	if (*text >= 'a' && *text <= 'z')
		*text -= 'a' - 'A';
	strcat(message, text);
	last = strlen(message) - 1;
	if (last >= 0 && message[last] != '?' && message[last] != '.' && message[last] != '!')
		strcat(message, "...");
	DisplayResponse(message, NPCI, 0, 0, -1, 0);
	if (key != -1) {
		addKey[0] = key;
		NetMsg_ADDKEY(NPCI, PCNUM, 1);
	}
}

void SetNPCAct(NPC *npc, int id, int type, int value)
{
	if (npc->npcActQN < MAX_ACTQUEUE) {
		npc->npcActQ[npc->npcActQN].pc = id;
		npc->npcActQ[npc->npcActQN].type = type;
		npc->npcActQ[npc->npcActQN].value = value;
		npc->npcActQ[npc->npcActQN].str = 0;
		npc->npcActQN++;
	}
}

int NPCBuyItem(int actor, int owner, int slot)
{
	NPC *npc = gMonster[actor].npc;
	char message[256];
	int item, price, rating;

	gNpcStopTime = MINUTE;
	if (!npc)
		return 0;
	item = npc->inventory[slot];
	if (item <= 0)
		return 0;
	price = npc->itemValues[slot];
	if (OKHasTrait(owner, TRAIT_MERCHANT)) {
		price = price * (95 - pc[owner].ability[ABILITY_WILL]) / 100;
		if (price < 1 && npc->itemValues[slot] > 0)
			price = 1;
	}
	if (price > pc[owner].gold) {
		NetMsg_PCTALK(owner, PCTALK_NOGOLD, "");
		return 0;
	}
	sprintf(zStr, "%d", price);
	sprintf(message, combatstr[175], MyName(owner), Item[item].alternateName, zStr);
	CombatMessage(0, message, 1000, COLOR_WHITE);
	NetMsg_PCGOLD(owner, -price);
	NetMsg_GIVEITEMTOPC(owner, item, GIVE_BOUGHT, NULL);
	npc->gold += price;
	npc->inventory[slot] = 0;
	npc->itemValues[slot] = 0;
	NetMsg_NPCINV(actor, slot, 0, 0);
	rating = pc[owner].npcRating[gMonster[actor].npcId];
	rating += 1 + Random(price / 25);
	if (rating < -MAX_NPCRATING)
		rating = -MAX_NPCRATING;
	else if (rating > MAX_NPCRATING)
		rating = MAX_NPCRATING;
	pc[owner].npcRating[gMonster[actor].npcId] = rating;
	NetMsg_NPCREGS(gMonster[actor].npcId, owner);
	return 1;
}

int NPCSellItem(int actor, int owner, int slot)
{
	char name[256], message[256];
	int price, listing, quest, sellSlot, dest, wanted, stealSlot, item;
	int stock, stealItem, sellItem;
	NPC *npc;

	gNpcStopTime = MINUTE;
	npc = gMonster[actor].npc;

	if (!npc)
		return 0;
	item = pc[owner].inventory[slot].id;
	if (!item)
		return 0;
	ItemName(owner, item, slot, name);

	quest = 0;
	if (Item[item].flags & ITEM_QUEST) {
		quest = 1;
		wanted = 0;
		for (dest = 0; dest < MAX_NPCITEM && !wanted; dest++) {
			if (npc->wanted[dest] == item)
				wanted = 1;
		}
		if (!wanted) {
			sprintf(message, combatstr[60], MyName(actor), name);
			CombatMessage(0, message, 1000, COLOR_WHITE);
			return 0;
		}
	}

	if (pc[owner].inventory[slot].flags & INV_ENCHANTED) {
		sprintf(message, combatstr[60], MyName(actor), name);
		CombatMessage(0, message, 1000, COLOR_WHITE);
		return 0;
	}

	sellItem = -1;
	sellSlot = -1;
	stealItem = -1;
	stealSlot = -1;
	for (dest = 0; dest < MAX_NPCITEM && npc->inventory[dest]; dest++) {
		stock = npc->inventory[dest];
		if (stock > 0) {
			if (!(Item[stock].flags & ITEM_QUEST)) {
				if (sellItem != -1) {
					if (Item[stock].price < Item[sellItem].price) {
						sellItem = stock;
						sellSlot = dest;
					}
				} else {
					sellItem = stock;
					sellSlot = dest;
				}
			}
		} else {
			stock = abs(stock);
			if (!(Item[stock].flags & ITEM_QUEST)) {
				if (stealItem != -1) {
					if (Item[stock].price < Item[stealItem].price) {
						stealItem = stock;
						stealSlot = dest;
					}
				} else {
					stealItem = stock;
					stealSlot = dest;
				}
			}
		}
	}

	if (dest >= MAX_NPCITEM) {
		if (quest && stealSlot >= 0)
			dest = stealSlot;
		else if (quest && sellSlot >= 0)
			dest = sellSlot;
		else {
			sprintf(message, combatstr[60], MyName(actor), name);
			CombatMessage(0, message, 1000, COLOR_WHITE);
			return 0;
		}
	}

	price = GetNPCSellItemPrice(npc, owner, slot);
	npc->gold -= price;
	if (npc->gold < 0)
		npc->gold = 0;
	NetMsg_PCGOLD(owner, price);
	NetMsg_ZEROINVITEM(owner, slot);
	SetNPCAct(npc, owner, ACT_GIVEITEM, item);
	npc->inventory[dest] = item;
	if (npc->pricePercent < MIN_PRICEPERCENT)
		listing = price * MIN_PRICEPERCENT / 100;
	else
		listing = price * npc->pricePercent / 100;
	npc->itemValues[dest] = listing;
	NetMsg_NPCINV(actor, dest, npc->inventory[dest], npc->itemValues[dest]);

	sprintf(zStr, "%d", price);
	sprintf(message, combatstr[176], MyName(owner), name, zStr);
	CombatMessage(0, message, 1000, COLOR_WHITE);
	return 1;
}

int NPCGiveItem(int actor, int owner, int slot)
{
	NPC *npc;
	char name[256];
	int item, quest, value, sellItem, sellSlot, stealItem, stealSlot, price, dest, n, stock;

	npc = gMonster[actor].npc;
	if (!npc)
		return 0;
	if (gMonster[actor].status != STATUS_OK)
		return 0;
	item = pc[owner].inventory[slot].id;
	if (!item)
		return 0;
	ItemName(owner, item, slot, name);
	if (Item[item].type == ITEMTYPE_GOLD) {
		SetNPCAct(npc, owner, ACT_GIVEGOLD, pc[owner].inventory[slot].quantity);
		npc->gold += pc[owner].inventory[slot].quantity;
		NetMsg_ZEROINVITEM(owner, slot);
		NetMsg_NPCINV(actor, -1, 0, 0);
		value = pc[owner].inventory[slot].quantity;
	} else {
		quest = 0;
		if (Item[item].flags & ITEM_QUEST) {
			quest = 1;
			n = 0;
			for (dest = 0; dest < MAX_NPCITEM && !n; dest++) {
				if (npc->wanted[dest] == item)
					n = 1;
			}
			if (!n)
				return 0;
		}
		if (pc[owner].inventory[slot].flags & INV_ENCHANTED)
			return 0;
		sellItem = -1;
		sellSlot = -1;
		stealItem = -1;
		stealSlot = -1;
		for (dest = 0; dest < MAX_NPCITEM && npc->inventory[dest]; dest++) {
			stock = npc->inventory[dest];
			if (stock > 0) {
				if (!(Item[stock].flags & ITEM_QUEST)) {
					if (sellItem != -1) {
						if (Item[stock].price < Item[sellItem].price) {
							sellItem = stock;
							sellSlot = dest;
						}
					} else {
						sellItem = stock;
						sellSlot = dest;
					}
				}
			} else {
				stock = abs(stock);
				if (!(Item[stock].flags & ITEM_QUEST)) {
					if (stealItem != -1) {
						if (Item[stock].price < Item[stealItem].price) {
							stealItem = stock;
							stealSlot = dest;
						}
					} else {
						stealItem = stock;
						stealSlot = dest;
					}
				}
			}
		}
		if (dest >= MAX_NPCITEM) {
			if (quest && stealSlot >= 0)
				dest = stealSlot;
			else if (quest && sellSlot >= 0)
				dest = sellSlot;
			else
				return 0;
		}
		price = GetNPCSellItemPrice(npc, owner, slot);
		if (npc->pricePercent < MIN_PRICEPERCENT)
			value = price * MIN_PRICEPERCENT / 100;
		else
			value = price * npc->pricePercent / 100;
		SetNPCAct(npc, owner, ACT_GIVEITEM, item);
		NetMsg_ZEROINVITEM(owner, slot);
		npc->inventory[dest] = item;
		npc->itemValues[dest] = value;
		NetMsg_NPCINV(actor, dest, npc->inventory[dest], npc->itemValues[dest]);
	}
	n = pc[owner].npcRating[gMonster[actor].npcId];
	n += 2 + Random(value / 10);
	if (n < -MAX_NPCRATING)
		n = -MAX_NPCRATING;
	else if (n > MAX_NPCRATING)
		n = MAX_NPCRATING;
	pc[owner].npcRating[gMonster[actor].npcId] = n;
	NetMsg_NPCREGS(gMonster[actor].npcId, owner);
	return 1;
}

void DrawReplyWord(int npc, int base, int choice, int member)
{
	char word[256];

	if (choice != -1) {
		strBuff = gMonster[npc].npc->strBuff;
		if (!strBuff)
			D6Err("DEEP6: DrawReplyWord() Invalid NPC->strBuff");
		DecodeString(word, TABLE_STRING(strBuff, base + choice), member);
	} else
		word[0] = 0;
	sprintf(zStr, "|%s: %s", MyName(member), word);
	DisplayTalkInput(zStr, ':');
}

void HiLiteReplyButt(int actor, int button, int owner, int x, int y)
{
	char word[256];
	int row = buttVal[button], base;

	y += 10;
	y += 9 * (row - PCReply[owner].top);
	strBuff = gMonster[actor].npc->strBuff;
	if (!strBuff)
		D6Err("DEEP6: HiLiteReplyButt() Invalid NPC->strBuff");
	base = PCReply[owner].response + row;
	DecodeString(word, TABLE_STRING(strBuff, base), owner);
	word[Font_StrMax(10, word, 76)] = 0;
	Text_FGSTR(10, word, x, y, COLOR_RED);
}

int SetReplyButts(int actor, int field, int owner, int x, int y)
{
	int count = PCReply[owner].count - PCReply[owner].top;
	int row, choice, width, index, drawY;
	char word[256];

	if (count > MAX_TALKROW)
		count = MAX_TALKROW;
	strBuff = gMonster[actor].npc->strBuff;
	if (!strBuff)
		D6Err("DEEP6: SetReplyButt() Invalid NPC->strBuff");

	strcpy(zStr, spokestr[120]);
	width = Font_StrWidth(8, zStr);
	Text_FGSTR(8, zStr, 50 - width / 2, y, COLOR_RED);
	y += 10;

	for (row = 0; row < count; row++) {
		drawY = y + row * 9;
		choice = row + PCReply[owner].top;
		index = PCReply[owner].response + choice;
		DecodeString(word, TABLE_STRING(strBuff, index), owner);
		word[Font_StrMax(8, word, 76)] = 0;
		Text_FGSTR(8, word, x, drawY, COLOR_DARKBROWN);
		buttX[field] = x - 1;
		buttVal[field] = choice;
		buttY[field] = drawY;
		SetMField(buttX[field], buttY[field],
			buttX[field] + Font_StrWidth(8, word) + 2, buttY[field] + 8);
		field++;
	}
	return field;
}

void DrawLexiWord(const char *initial, int key, const char *suffix, int owner)
{
	char word[256];
	int offset, skip;

	strcpy(word, initial);
	if (key != -1) {
		offset = KEY_OFFSET(key);
		strcat(word, KEY_AT(offset));
	}
	else if (*suffix) {
		strcpy(zStr, word);
		strcat(zStr, suffix);
		skip = Font_RevStrMax(FONT_DIALOG, zStr, 272 - Font_StrWidth(FONT_DIALOG, MyName(owner)) - 18);
		strcpy(word, zStr + skip);
	}
	sprintf(zStr, "|%s: %s", MyName(owner), word);
	DisplayTalkInput(zStr, ':');
}

void HiLiteLexiButt(int button, int unused, int row, int x, int baseY)
{
	char word[256];
	const char *key;
	int length, selection, offset, y;

	selection = buttVal[button];
	baseY += 10;
	y = baseY + 9 * row;
	offset = KEY_OFFSET(selection);
	key = KEY_AT(offset);
	length = Font_StrMax(10, key, 76);
	strncpy(word, key, length);
	word[length] = 0;
	Text_FGSTR(10, word, x, y, COLOR_RED);
}

int SetLexiButts(int field, int owner, int x, int y)
{
	char word[256], *text;
	int offset, drawY;
	int key = -1, i, start, count;
	int choice, length, font, width;

	if (PCLexicon[owner].top)
		key = abs(gLexiconList[PCLexicon[owner].top]);
	NpcMakeLexiconList(owner);
	if (key != -1) {
		for (i = 0; i < gLexiconListIDX && abs(gLexiconList[i]) != key; i++)
			;
		if (i < gLexiconListIDX)
			PCLexicon[owner].top = i;
		else
			PCLexicon[owner].top = 0;
	}

	start = PCLexicon[owner].top;
	count = gLexiconListIDX - start;
	if (count > MAX_TALKROW)
		count = MAX_TALKROW;

	strcpy(zStr, spokestr[119]);
	width = Font_StrWidth(8, zStr);
	Text_FGSTR(8, zStr, 50 - width / 2, y, COLOR_RED);
	y += 10;

	for (i = 0; i < count; i++) {
		choice = i + start;
		drawY = y + i * 9;
		offset = KEY_OFFSET(abs(gLexiconList[choice]));
		text = KEY_AT(offset);
		font = gLexiconList[choice] < 0 ? 11 : 8;
		length = Font_StrMax(font, text, 76);
		strncpy(word, text, length);
		word[length] = 0;
		Text_FGSTR(font, word, x, drawY, gLexiconList[choice] < 0 ? COLOR_WHITE : COLOR_DARKBROWN);
		buttX[field] = x - 1;
		buttY[field] = drawY;
		buttVal[field] = abs(gLexiconList[choice]);
		SetMField(buttX[field], buttY[field],
			buttX[field] + Font_StrWidth(font, word) + 2, buttY[field] + 8);
		field++;
	}
	return field;
}

void NPCOpReply(int actor, int member, int reply, int selection, int response)
{
	if (PCReply[member].active) {
		if (selection < 0 || selection >= PCReply[member].count)
			selection = PCReply[member].count - 1;
		NetMsg_REPLY(actor, member, reply, selection, response);
	}
	ReleaseReplyLock(actor, member, response);
}

void AbortReply(int member)
{
	NPCOpReply(PCReply[member].actor, member, PCReply[member].reply,
	    PCReply[member].count - 1, PCReply[member].response);
}

int GetNPCModeAnim(int owner)
{
	int sequence = Anim_Ready(owner, 0);

	switch (gMonster[owner].mode) {
	case MODE_DIDDLEA:
		sequence = gMonster[owner].definition->diddleAnim[0];
		if (!ASetLoaded(gMonster[owner].object, sequence)) {
			sequence = gMonster[owner].definition->diddleAnim[1];
			if (!ASetLoaded(gMonster[owner].object, sequence))
				sequence = Anim_Ready(owner, ASET_READY);
		}
		break;
	case MODE_DIDDLEB:
		sequence = gMonster[owner].definition->diddleAnim[1];
		if (!ASetLoaded(gMonster[owner].object, sequence)) {
			sequence = gMonster[owner].definition->diddleAnim[0];
			if (!ASetLoaded(gMonster[owner].object, sequence))
				sequence = Anim_Ready(owner, ASET_READY);
		}
		break;
	}
	return sequence;
}

void SetNPCMode(int actor, int mode)
{
	int sequence;

	if (mode == -1)
		mode = MODE_GUARD;
	gMonster[actor].flags &= ~MONF_GUARD;
	if (mode == MODE_GUARD)
		gMonster[actor].flags |= MONF_GUARD;

	if (gMonster[actor].mode == MODE_READY || gMonster[actor].mode == MODE_GUARD ||
	    gMonster[actor].mode == MODE_MOVE || gMonster[actor].mode == MODE_DIDDLEA ||
	    gMonster[actor].mode == MODE_DIDDLEB) {
		switch (mode) {
		case MODE_GUARD:
			sequence = Anim_Ready(actor, ASET_READY);
			gMonster[actor].mode = MODE_GUARD;
			gMonster[actor].nextMode = MODE_GUARD;
			break;
		case MODE_READY:
			sequence = Anim_Ready(actor, ASET_READY);
			gMonster[actor].mode = MODE_READY;
			gMonster[actor].nextMode = MODE_READY;
			break;
		case MODE_DIDDLEA:
			gMonster[actor].mode = MODE_DIDDLEA;
			gMonster[actor].nextMode = MODE_DIDDLEA;
			sequence = GetNPCModeAnim(actor);
			break;
		case MODE_DIDDLEB:
			gMonster[actor].mode = MODE_DIDDLEB;
			gMonster[actor].nextMode = MODE_DIDDLEB;
			sequence = GetNPCModeAnim(actor);
			break;
		}
		gMonster[actor].action = 0;
		gMonster[actor].animation = sequence;
		gMonster[actor].timer = 0;
		NextMonsterAnimSet(actor, sequence, Anim_Ready(actor, ASET_READY), -1, -1);
	}
}

void NPCFindTarget(int filter, float radius)
{
	vec3_t center;
	int actor, best = -1, head;
	float nearest = radius;

	VectorCopy(gMonster[NPCI].position, center);
	actor = MonstersInRadius(center, radius);
	head = actor;

	if (filter == FINDTARGET_PC) {
		while (actor != -1) {
			if (actor == PCNUM && gMonster[PCNUM].radiusDistance < nearest) {
				gMonster[NPCI].target = PCNUM;
				gMonster[NPCI].inCombat = 1;
				gMonster[NPCI].path.timer = 0;
				return;
			}
			actor = gMonster[actor].radiusNext;
		}
	}

	for (actor = head; actor != -1; actor = gMonster[actor].radiusNext) {
		if (actor == NPCI || (filter == FINDTARGET_PC && actor >= MAX_PC) ||
		    (filter > 0 && gMonster[actor].monsterId != filter))
			continue;
		if (actor == gMonster[NPCI].target)
			return;
		if (gMonster[actor].radiusDistance < nearest) {
			best = actor;
			nearest = gMonster[actor].radiusDistance;
		}
	}

	gMonster[NPCI].target = best;
	gMonster[NPCI].inCombat = 1;
	if (gMonster[NPCI].target == -1) {
		gMonster[NPCI].inCombat = 0;
		gNpc->enemy = -1;
	} else
		gMonster[NPCI].path.timer = 0;
}

void NPCFindMavinTarget(void)
{
	int i;

	for (i = 0; i < gPartyN; i++) {
		if (PCHaveItem(&pc[gPartyI[i]], ITEMID_MAVINSWORD) >= 0) {
			gMonster[NPCI].target = gPartyI[i];
			gMonster[NPCI].inCombat = 1;
			return;
		}
	}
	gMonster[NPCI].target = -1;
	gMonster[NPCI].inCombat = 0;
	gNpc->enemy = -1;
}

int KillLocalQEvents(NPC *npc, int owner)
{
	int keep = 0, i = 0;
	int j;

	while (i < npc->npcLocQN) {
		if (npc->npcLocQ[i].pc == PCNUM) {
			if (npc->npcLocQ[i].type == LOCACT_GREET && !keep) {
				keep = 1;
				i++;
			} else {
				npc->npcLocQN--;
				for (j = i; j < npc->npcLocQN; j++)
					npc->npcLocQ[j] = npc->npcLocQ[j + 1];
			}
		} else
			i++;
	}
	return i;
}

int EvalExpr(unsigned expression)
{
	vec4_t delta;
	int value, bit, actor, i, mode, eligible, id, other;
	vec3_t goal;

	switch (expression) {
	case NPCEXPR_FLAG:
		READ_WORD(value);
		CHECK_INDEX(value, NPCFLAG_NUMOF, "*ERROR* Flag# %d Out Of Bounds");
		value = gNpc->flag[value];
		break;
	case NPCEXPR_RANDOM:
		READ_WORD(value);
		value = Random(value);
		break;
	case NPCEXPR_GENDER:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = gMonster[NPCI].definition->gender;
		else if (value == NPCWHO_PC)
			value = pc[PCNUM].gender;
		else if (value < MAX_PC)
			value = pc[value].gender;
		else if (gMonster[value].definition)
			value = gMonster[value].definition->gender;
		else
			value = 0;
		break;
	case NPCEXPR_CLAN:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = gMonster[NPCI].definition->clan;
		else if (value == NPCWHO_PC)
			value = pc[PCNUM].clan;
		else if (value < MAX_PC)
			value = pc[value].clan;
		else if (gMonster[value].definition)
			value = gMonster[value].definition->clan;
		else
			value = 0;
		break;
	case NPCEXPR_ROLE:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = gMonster[NPCI].definition->role;
		else if (value == NPCWHO_PC)
			value = pc[value].role;
		else if (value < MAX_PC)
			value = pc[value].role;
		else if (gMonster[value].definition)
			value = gMonster[value].definition->role;
		else
			value = 0;
		break;
	case NPCEXPR_ALIGNMENT:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = gMonster[NPCI].definition->alignment;
		else if (value == NPCWHO_PC)
			value = pc[PCNUM].alignment;
		else if (value < MAX_PC)
			value = pc[value].alignment;
		else if (gMonster[value].definition)
			value = gMonster[value].definition->alignment;
		else
			value = 50;
		break;
	case NPCEXPR_STATUS:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = gMonster[NPCI].status;
		else if (value == NPCWHO_PC)
			value = gMonster[PCNUM].status;
		else
			value = gMonster[value].status;
		break;
	case NPCEXPR_NPCSTATUS:
		READ_WORD(value);
		if (value == NPCWHO_SELF)
			value = NPCNUM;
		value = gNpcStatus[value];
		break;
	case NPCEXPR_NPCFLAG:
		READ_WORD(id);
		READ_WORD(other);
		if (id == NPCWHO_SELF)
			id = NPCNUM;
		value = 0;
		break;
	case NPCEXPR_PFLAG:
		READ_WORD(value);
		CHECK_INDEX(value, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Bounds");
		value = (pc[PCNUM].npcFlags[NPCNUM] & (1u << value)) != 0;
		break;
	case NPCEXPR_RATING:
		value = pc[PCNUM].npcRating[NPCNUM];
		break;
	case NPCEXPR_PCRATING:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_PC)
			value = PCNUM;
		if (value >= 0 && value < MAX_PC)
			value = pc[value].npcRating[NPCNUM];
		else
			value = 0;
		break;
	case NPCEXPR_PCFLAG:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_PC)
			value = PCNUM;
		READ_WORD(bit);
		CHECK_INDEX(bit, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Bounds");
		if (value >= 0 && value < MAX_PC)
			value = (pc[value].npcFlags[NPCNUM] & (1u << bit)) != 0;
		else
			value = 0;
		break;
	case NPCEXPR_WFLAG:
		READ_WORD(value);
		READ_WORD(other);
		value = WState[value][other];
		break;
	case NPCEXPR_HAVEITEM:
		READ_WORD(id);
		if (PCHaveItem(&pc[PCNUM], id) >= 0)
			value = 1;
		else
			value = 0;
		break;
	case NPCEXPR_NOITEM:
		READ_WORD(id);
		if (PCHaveItem(&pc[PCNUM], id) >= 0)
			value = 0;
		else
			value = 1;
		break;
	case NPCEXPR_GOLD:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = gNpc->gold;
		else if (value == NPCWHO_PC)
			value = pc[PCNUM].gold;
		else if (value < MAX_PC)
			value = pc[value].gold;
		else
			value = 0;
		break;
	case NPCEXPR_ACTITEM:
		value = ACTITEM;
		break;
	case NPCEXPR_ACTGOLD:
		value = ACTGOLD;
		break;
	case NPCEXPR_ATDEST:
		VectorCopy(gMonster[NPCI].goal, goal);
		if (gMonster[NPCI].motion & MOTION_FLY)
			mode = gMonster[NPCI].motion & MOTION_UNDERWATER ? MOVEMODE_DIVE : MOVEMODE_FLY;
		else
			mode = gMonster[NPCI].motion & MOTION_UNDERWATER ? MOVEMODE_SWIM : MOVEMODE_WALK;
		if (!(mode & MOVEMODE_SWIM))
			goal[1] = gMonster[NPCI].object->collBase[1];
		DeltaVec(delta, gMonster[NPCI].object->collBase, goal);
		value = delta[3] <= 1024.0;
		break;
	case NPCEXPR_PCLINK:
		READ_WORD(actor);
		value = 0;
		if (actor == NPCWHO_TARGET)
			actor = gMonster[NPCI].target;
		if (actor == NPCWHO_PC) {
			for (i = 0; i < gPartyN && !value; i++) {
				if (gNpc->link[gPartyI[i]] && gMonster[gPartyI[i]].status < STATUS_DEAD)
					value = 1;
			}
		} else if (actor >= 0 && actor < MAX_PC && gNpc->link[actor] && gMonster[actor].status < STATUS_DEAD)
			value = 1;
		break;
	case NPCEXPR_MYMODE:
		value = gMonster[NPCI].mode;
		if (value == MODE_GUARD)
			value = -1;
		break;
	case NPCEXPR_MYTARGET:
		value = gMonster[NPCI].target;
		break;
	case NPCEXPR_TARGETISPC:
		if (gMonster[NPCI].target >= 0 && gMonster[NPCI].target < MAX_PC)
			value = 1;
		else
			value = 0;
		break;
	case NPCEXPR_TARGETRANGE:
		actor = gMonster[NPCI].target;
		if (actor == -1)
			value = 1000;
		else {
			if (gMonster[actor].active && gMonster[actor].status == STATUS_OK) {
				DeltaVec(delta, gMonster[NPCI].object->collBase, gMonster[actor].object->collBase);
				value = delta[3] / 1024.0;
			} else
				value = 1000;
		}
		break;
	case NPCEXPR_LOSTHP:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = gMonster[NPCI].maxHP - gMonster[NPCI].currentHP;
		else if (value == NPCWHO_PC)
			value = gMonster[PCNUM].maxHP - gMonster[PCNUM].currentHP;
		else
			value = gMonster[value].maxHP - gMonster[value].currentHP;
		if (value < 0)
			value = 0;
		break;
	case NPCEXPR_HP:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = gMonster[NPCI].currentHP;
		else if (value == NPCWHO_PC)
			value = gMonster[PCNUM].currentHP;
		else
			value = gMonster[value].currentHP;
		break;
	case NPCEXPR_MAXHP:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = gMonster[NPCI].maxHP;
		else if (value == NPCWHO_PC)
			value = gMonster[PCNUM].maxHP;
		else
			value = gMonster[value].maxHP;
		break;
	case NPCEXPR_WEAPONRANGE:
		READ_WORD(value);
		if (value == NPCWHO_TARGET)
			value = gMonster[NPCI].target;
		if (value == NPCWHO_SELF)
			value = NPCI;
		else if (value == NPCWHO_PC)
			value = PCNUM;
		if (value != NPCI)
			value = InWeaponRange(NPCI, value);
		else
			value = 0;
		break;
	case NPCEXPR_INTERRUPT:
		value = (gMonster[NPCI].flags & MONF_INTERRUPT) != 0;
		break;
	case NPCEXPR_INVENTORY:
		READ_WORD(id);
		value = 0;
		for (i = 0; i < MAX_NPCITEM && !value; i++)
			if (abs(gMonster[NPCI].npc->inventory[i]) == id)
				value = 1;
		break;
	case NPCEXPR_PARTYHAVEITEM:
		READ_WORD(id);
		value = 0;
		for (i = 0; i < gPartyN && !value; i++) {
			eligible = 0;
			if (gPartyI[i] == PCNUM)
				eligible = 1;
			else if (gNpc->link[gPartyI[i]])
				eligible = 1;
			else if (pc[gPartyI[i]].orderOps.banner == pc[PCNUM].orderOps.banner)
				eligible = 1;
			if (eligible && PCHaveItem(&pc[gPartyI[i]], id) >= 0)
				value = 1;
		}
		break;
	case NPCEXPR_NPCPFLAG:
		READ_WORD(value);
		if (value == NPCWHO_SELF)
			value = NPCNUM;
		READ_WORD(bit);
		CHECK_INDEX(bit, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Bounds");
		if (value >= 0 && value < NPCREG_NUMOF)
			value = (pc[PCNUM].npcFlags[value] & (1u << bit)) != 0;
		else
			value = 0;
		break;
	case NPCEXPR_QFLAG:
		READ_WORD(value);
		if (value == NPCWHO_PC)
			value = PCNUM;
		READ_WORD(id);
		CHECK_INDEX(id, QFLAG_NUMOF, "*ERROR* QFlag# %d Out Of Bounds");
		if (value >= 0 && value < MAX_PC)
			value = pc[value].questFlags[id];
		else
			value = 0;
		break;
	case NPCEXPR_PARTYQFLAG:
		READ_WORD(id);
		READ_WORD(other);
		CHECK_INDEX(id, QFLAG_NUMOF, "*ERROR* QFlag# %d Out Of Bounds");
		value = other == 0;
		for (i = 0; i < gPartyN; i++) {
			if (gNpc->link[gPartyI[i]]) {
				if (other) {
					if (pc[gPartyI[i]].questFlags[id] == other)
						value = 1;
				} else if (pc[gPartyI[i]].questFlags[id] != other)
					value = 0;
			}
		}
		break;
	case NPCEXPR_HASTRAIT:
		READ_WORD(actor);
		if (actor == NPCWHO_TARGET)
			actor = gMonster[NPCI].target;
		if (actor == NPCWHO_PC)
			actor = PCNUM;
		READ_WORD(other);
		if (HasTrait(actor, other))
			value = 1;
		else
			value = 0;
		break;
	case NPCEXPR_MBITS:
		READ_WORD(other);
		value = (gNpcMBits[NPCNUM] & (1 << other)) != 0;
		break;
	}
	return value;
}

void ExecuteCode(void)
{
	int command, comparison, id, a, message, value, expr, flag, j, b, state, condition, done = 0, i;

	do {
		command = READ_BYTE();
		if (debugcode) {
			sprintf(errMsg, "Execute Command (%d)", command);
			D6Debug(errMsg, 1);
		}
		switch (command) {
		case NPCCMD_END:
			done = 1;
			break;
		case NPCCMD_IF: case NPCCMD_IFNOT:
			expr = READ_BYTE();
			a = EvalExpr(expr);
			comparison = READ_BYTE();
			READ_DATA(b, value, expr, EvalExpr);
			if (debugcode)
				sprintf(errMsg, "Expr: %d = [%d] %d (%d) = ", expr, a, comparison, b);
			switch (comparison) {
			case IF_EQUAL: condition = a == b; break;
			case IF_NOT: condition = a != b; break;
			case IF_LESS: condition = a < b; break;
			case IF_GREATER: condition = a > b; break;
			}
			if (command == NPCCMD_IFNOT)
				condition = !condition;
			if (debugcode) {
				sprintf(errMsg, "%s %s", errMsg, condition ? "TRUE" : "FALSE");
				D6Debug(errMsg, 1);
			}
			if (condition)
				codex += 3;
			break;
		case NPCCMD_GOTO:
			codex = CODE_WORD(codex);
			break;
		case NPCCMD_MSG: {
			int index;
			READ_WORD(index);
			ResponseMsg(TABLE_STRING(strBuff, index), codex, 0, index, 0);
			done = 1;
			break;
		}
		case NPCCMD_QA: {
			int mode, n;
			replyx = READ_BYTE();
			if (replyx > MAX_REPLY)
				D6Err("DEEP6: *ERROR* MAX_REPLY Exceeded!");
			READ_WORD(message);
			mode = CODE_WORD(codex);
			for (n = 0; n < replyx; ++n)
				codex += sizeof(i16);
			ResponseMsg(TABLE_STRING(strBuff, message), codex, replyx, message, mode);
			done = 1;
			break;
		}
		case NPCCMD_ONREPLY:
			if (gCodeReply == -1)
				D6Err("*ERROR* ONREPLY Not Set");
			value = READ_BYTE();
			if (gCodeReply >= value)
				D6Err("*ERROR* ONREPLY Reply Exceeds Branches");
			if (value > MAX_BRANCH)
				D6Err("*ERROR* ONREPLY Max. Branches Exceeded");
			for (i = 0; i < value; ++i) {
				READ_WORD(Branch[i]);
			}
			codex = Branch[gCodeReply];
			break;
		case NPCCMD_SETFLAG: {
			int index;
			READ_WORD(index);
			CHECK_INDEX(index, NPCFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_DATA(value, value, expr, EvalExpr);
			gNpc->flag[index] = value;
			if (debugcode) {
				sprintf(errMsg, "SETFLAG[ %d ] = %d (%d)", index, value, gNpc->flag[index]);
				D6Debug(errMsg, 1);
			}
			break;
		}
		case NPCCMD_GIVEITEM:
			READ_WORD(value);
			NetMsg_GIVEITEMTOPC(PCNUM, value, GIVE_GIFT, NULL);
			break;
		case NPCCMD_TAKEITEM:
			READ_WORD(value);
			NetMsg_TAKEITEMFROMPC(PCNUM, value);
			break;
		case NPCCMD_GIVEGOLD:
			READ_WORD(value);
			NetMsg_PCGOLD(PCNUM, value);
			gNpc->gold -= value;
			if (gNpc->gold < 0)
				gNpc->gold = 0;
			NetMsg_NPCINV(NPCI, -1, 0, 0);
			break;
		case NPCCMD_TAKEGOLD:
			READ_WORD(value);
			if (pc[PCNUM].gold < value)
				value = pc[PCNUM].gold;
			NetMsg_PCGOLD(PCNUM, -value);
			gNpc->gold += value;
			NetMsg_NPCINV(NPCI, -1, 0, 0);
			break;
		case 16:
			codex += sizeof(i16);
			codex += sizeof(i16);
			break;
		case 17:
			codex += sizeof(i16);
			sprintf(errMsg, "COMMAND NYI: (%d)", command);
			D6Err(errMsg);
			break;
		case 18:
			sprintf(errMsg, "COMMAND NYI: (%d)", command);
			D6Err(errMsg);
			break;
		case 19:
			codex += sizeof(i16);
			break;
		case NPCCMD_ATTACK:
			gNpc->enemy = PCNUM;
			gMonster[NPCI].flags &= ~MONF_IGNORE;
			gMonster[NPCI].path.timer = 0;
			SetNPCMode(NPCI, MODE_READY);
			break;
		case NPCCMD_EXIT:
			gNpc->npcState = NPCSTATE_EXIT;
			done = 1;
			SetNPCMode(NPCI, MODE_READY);
			break;
		case 22:
			break;
		case 23:
			codex += sizeof(i16);
			break;
		case NPCCMD_ONACT:
			value = READ_BYTE();
			READ_WORD(id);
			if (value > ACT_NUMOF) {
				sprintf(errMsg, "*ERROR* ONACT ACTION Out of Range (%d)", value);
				D6Err(errMsg);
			}
			gNpc->onact[value] = id;
			break;
		case NPCCMD_SETNPCFLAG: {
			int npc, index;
			READ_WORD(npc);
			if (npc == NPCWHO_SELF)
				npc = NPCNUM;
			READ_WORD(index);
			CHECK_INDEX(index, NPCFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			codex += sizeof(i16);
			break;
		}
		case NPCCMD_SETPFLAG:
			READ_WORD(flag);
			CHECK_INDEX(flag, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			if (value)
				pc[PCNUM].npcFlags[NPCNUM] |= 1 << flag;
			else
				pc[PCNUM].npcFlags[NPCNUM] &= ~(1 << flag);
			NetMsg_NPCREGS(NPCNUM, PCNUM);
			break;
		case NPCCMD_SETPCFLAG: {
			int index, actor;
			READ_WORD(actor);
			if (actor == NPCWHO_TARGET) {
				actor = gMonster[NPCI].target;
				if (actor < 0 || actor >= MAX_PC)
					actor = PCNUM;
			}
			if (actor == NPCWHO_PC)
				actor = PCNUM;
			READ_WORD(index);
			CHECK_INDEX(index, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			if (value)
				pc[actor].npcFlags[NPCNUM] |= 1 << index;
			else
				pc[actor].npcFlags[NPCNUM] &= ~(1 << index);
			NetMsg_NPCREGS(NPCNUM, actor);
			break;
		}
		case NPCCMD_SETWFLAG: {
			int index, spoke;
			READ_WORD(spoke);
			READ_WORD(index);
			CHECK_INDEX(spoke, SPOKE_NUMOF, "*ERROR* Spoke# %d Out Of Range");
			CHECK_INDEX(index, WFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			WState[spoke][index] = value;
			break;
		}
		case NPCCMD_SETPCDATA: {
			int actor, effect;
			READ_WORD(actor);
			if (actor == NPCWHO_PC)
				actor = PCNUM;
			READ_WORD(effect);
			READ_DATA(value, value, expr, EvalExpr);
			{
				char text[256];
				switch (effect) {
				case PCDATA_HP:
					if (gMonster[actor].status >= STATUS_DEAD)
						break;
					if (!value)
						value = gMonster[actor].maxHP - gMonster[actor].currentHP;
					if (value < 0) {
						NetMsg_SFX(SFX_PAIN);
						sprintf(zStr, combatstr[178], MyName(actor), value);
					} else if (value >= 0) {
						if (value > 0)
							NetMsg_SFX(SFX_HEAL);
						sprintf(zStr, combatstr[177], MyName(actor), value);
					}
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					gMonster[actor].currentHP += value;
					if (gMonster[actor].currentHP <= 0) {
						gMonster[actor].currentHP = 1;
						DamageMonster(actor, 1000, -1, text, -1, -1);
						if (gMonster[actor].status)
							CombatMessage(0, text, 1000, COLOR_WHITE);
					} else if (gMonster[actor].currentHP > gMonster[actor].maxHP)
						gMonster[actor].currentHP = gMonster[actor].maxHP;
					if (actor < MAX_PC)
						pc[actor].currentHP = gMonster[actor].currentHP;
					NetMsg_PMAN(actor);
					break;
				case PCDATA_MAXHP:
					NetMsg_SFX(SFX_RESURRECT);
					if (value < 0)
						sprintf(zStr, combatstr[180], MyName(actor), value);
					else if (value >= 0)
						sprintf(zStr, combatstr[179], MyName(actor), value);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					gMonster[actor].maxHP += value;
					if (gMonster[actor].maxHP < 1)
						gMonster[actor].maxHP = 1;
					if (gMonster[actor].currentHP > gMonster[actor].maxHP)
						gMonster[actor].currentHP = gMonster[actor].maxHP;
					if (actor < MAX_PC) {
						pc[actor].maxHP = gMonster[actor].maxHP;
						pc[actor].currentHP = gMonster[actor].currentHP;
					}
					NetMsg_PMAN(actor);
					break;
				case PCDATA_ADDABILITY:
					if (pc[actor].ability[value] >= MAX_ABILITY)
						break;
					NetMsg_SFX(SFX_RESURRECT);
					sprintf(zStr, combatstr[181], MyName(actor), abilstr[value]);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					++pc[actor].ability[value];
					gMonster[actor].ability[value] = pc[actor].ability[value];
					NetMsg_PCDATA(actor);
					break;
				case PCDATA_SUBABILITY:
					if (pc[actor].ability[value] <= 1)
						break;
					NetMsg_SFX(SFX_RESURRECT);
					sprintf(zStr, combatstr[182], MyName(actor), abilstr[value]);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					--pc[actor].ability[value];
					gMonster[actor].ability[value] = pc[actor].ability[value];
					NetMsg_PCDATA(actor);
					break;
				case PCDATA_ADDTRAIT:
					if (HasTrait(actor, value))
						break;
					NetMsg_SFX(SFX_RESURRECT);
					sprintf(zStr, combatstr[183], MyName(actor), epowerstr[value]);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					GivePCTrait(&pc[actor], value);
					NetMsg_PCDATA(actor);
					break;
				case PCDATA_SUBTRAIT:
					if (!HasTrait(actor, value))
						break;
					NetMsg_SFX(SFX_RESURRECT);
					sprintf(zStr, combatstr[184], MyName(actor), epowerstr[value]);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					TakePCTrait(&pc[actor], value);
					NetMsg_PCDATA(actor);
					break;
				case PCDATA_ADDSPELL:
					if (HasSpell(&pc[actor], value))
						break;
					NetMsg_SFX(SFX_RESURRECT);
					sprintf(zStr, combatstr[185], MyName(actor), gSpellData[ItemSpell(value)].name);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					LearnSpell(&pc[actor], value);
					NetMsg_PCDATA(actor);
					break;
				case PCDATA_SUBSPELL:
					if (!HasSpell(&pc[actor], value))
						break;
					NetMsg_SFX(SFX_RESURRECT);
					sprintf(zStr, combatstr[186], MyName(actor), gSpellData[ItemSpell(value)].name);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					ForgetSpell(&pc[actor], value);
					NetMsg_PCDATA(actor);
					break;
				case PCDATA_ADDSKILL:
					if (XSkillLevel(&pc[actor], value) >= MAX_SKILLLEVEL)
						break;
					NetMsg_SFX(SFX_RESURRECT);
					sprintf(zStr, combatstr[187], MyName(actor), skillstr[value]);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					pc[actor].skills[value] += 100;
					NetMsg_TALENT(actor, value);
					break;
				case PCDATA_POISON:
					NetMsg_SFX(SFX_FREEZE);
					PoisonMonster(actor, -1, value, 30, text);
					CombatMessage(0, text, 1000, COLOR_WHITE);
					NetMsg_PMAN(actor);
					break;
				}
			}
			break;
		}
		case NPCCMD_ADDRATING:
			READ_DATA(value, value, expr, EvalExpr);
			value += pc[PCNUM].npcRating[NPCNUM];
			if (value < -MAX_NPCRATING)
				value = -MAX_NPCRATING;
			else if (value > MAX_NPCRATING)
				value = MAX_NPCRATING;
			pc[PCNUM].npcRating[NPCNUM] = value;
			NetMsg_NPCREGS(NPCNUM, PCNUM);
			break;
		case NPCCMD_ADDPCRATING: {
			int actor;
			READ_WORD(actor);
			if (actor == NPCWHO_PC)
				actor = PCNUM;
			READ_DATA(value, value, expr, EvalExpr);
			value += pc[actor].npcRating[NPCNUM];
			if (value < -MAX_NPCRATING)
				value = -MAX_NPCRATING;
			else if (value > MAX_NPCRATING)
				value = MAX_NPCRATING;
			pc[actor].npcRating[NPCNUM] = value;
			NetMsg_NPCREGS(NPCNUM, actor);
			break;
		}
		case NPCCMD_TALKKEY: {
			int end, pos;
			char *text;
			READ_WORD(message);
			text = TABLE_STRING(rspBuff, message);
			condition = 1;
			end = 0;
			pos = 0;
			if (!gTalkString) {
				condition = 0;
				genResponseFlag = 0;
			}
			while (condition && !end) {
				if (!text[pos] || !gTalkString[pos])
					end = 1;
				if (text[pos] == '&') {
					end = 1;
					if (gTalkKey == -1) {
						strcpy(zStr, text);
						zStr[pos] = 0;
						gTalkKey = FindKey(zStr);
					}
				} else if (toupper(gTalkString[pos]) != toupper(text[pos]))
					condition = 0;
				++pos;
			}
			if (condition) {
				codex += 3;
				genResponseFlag = 0;
			}
			break;
		}
		case NPCCMD_DELAY:
			KillLocalQEvents(gNpc, PCNUM);
			READ_WORD(value);
			if (gNpc->npcLocQN < MAX_LOCQUEUE) {
				gNpc->npcLocQ[gNpc->npcLocQN].pc = PCNUM;
				gNpc->npcLocQ[gNpc->npcLocQN].type = LOCACT_DELAY;
				gNpc->npcLocQ[gNpc->npcLocQN].codex = codex;
				gNpc->npcLocQ[gNpc->npcLocQN].delay = value;
				gNpc->npcLocQ[gNpc->npcLocQN].unk_000A = 0;
				++gNpc->npcLocQN;
				done = 1;
			}
			break;
		case NPCCMD_VANISH:
			codex += sizeof(i16);
			gNpc->npcState = NPCSTATE_VANISH;
			done = 1;
			break;
		case NPCCMD_GROUPSETPFLAG: {
			int member;
			READ_WORD(flag);
			CHECK_INDEX(flag, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			for (j = 0; j < gPartyN; ++j) {
				member = gPartyI[j];
				if (!gMonster[member].active)
					continue;
				if (gMonster[member].status)
					continue;
				if (!gNpc->link[member])
					continue;
				if (value)
					pc[member].npcFlags[NPCNUM] |= 1 << flag;
				else
					pc[member].npcFlags[NPCNUM] &= ~(1 << flag);
				NetMsg_NPCREGS(NPCNUM, member);
			}
			break;
		}
		case NPCCMD_KILLLOCQ:
			gNpc->npcLocQN = 0;
			break;
		case NPCCMD_DESTNAV: {
			int found, level;
			READ_WORD(level);
			READ_WORD(value);
			found = 0;
			if (!value)
				gMonster[NPCI].flags &= ~MONF_DESTNAV;
			else if (level != -1) {
				value = GetNavPntIdx(bspListBSP[level], value);
				if (value > 0) {
					found = 1;
					VectorCopy(bspListBSP[level]->navpnts[value].xyz, gMonster[NPCI].goal);
				}
			} else {
				value = terrnavid2idx[value];
				if (value > 0) {
					found = 1;
					VectorCopy(TnavPnt[value].xyz, gMonster[NPCI].goal);
				}
			}
			if (found) {
				gMonster[NPCI].path.timer = 0;
				gMonster[NPCI].flags |= MONF_DESTNAV;
				gMonster[NPCI].path.destNav = 0;
				gMonster[NPCI].path.lastNav = 0;
				gMonster[NPCI].path.destTnav = 0;
				gMonster[NPCI].path.lastTnav = 0;
				gMonster[NPCI].path.linkNav = 0;
				gMonster[NPCI].path.waitNav = 0;
				NetMsg_DSTACK(NPCI);
			}
			break;
		}
		case NPCCMD_SETMODE:
			READ_WORD(value);
			SetNPCMode(NPCI, value);
			break;
		case NPCCMD_IGNORE:
			READ_WORD(value);
			if (value)
				gMonster[NPCI].flags |= MONF_IGNORE;
			else
				gMonster[NPCI].flags &= ~MONF_IGNORE;
			break;
		case NPCCMD_INTERRUPT:
			READ_WORD(value);
			if (value)
				gMonster[NPCI].flags |= MONF_INTERRUPT;
			else
				gMonster[NPCI].flags &= ~MONF_INTERRUPT;
			break;
		case NPCCMD_PASSIVE:
			gNpc->enemy = -1;
			gMonster[NPCI].target = -1;
			gMonster[NPCI].inCombat = 0;
			break;
		case NPCCMD_CASTSPELL:
			READ_WORD(value);
			SetNPCMode(NPCI, MODE_READY);
			if (value == SPELL_TRANSFORM || value == SPELL_POSSESSED || value == SPELL_RELEASED) {
				gMonster[NPCI].selectedSpell = ItemSpell(value);
				OpSpell(NPCI, NPCI);
			} else if (gMonster[NPCI].target != -1) {
				gMonster[NPCI].selectedSpell = ItemSpell(value);
				OpSpell(NPCI, gMonster[NPCI].target);
				gMonster[NPCI].inCombat = 1;
			}
			break;
		case NPCCMD_FIGHTFOE:
			SetNPCMode(NPCI, MODE_READY);
			if (gMonster[NPCI].target != -1) {
				OpFight(NPCI, gMonster[NPCI].target);
				gMonster[NPCI].inCombat = 1;
			}
			break;
		case NPCCMD_FINDTARGET: {
			int target;
			READ_WORD(target);
			READ_WORD(value);
			if (target == FINDTARGET_MAVIN)
				NPCFindMavinTarget();
			else
				NPCFindTarget(target, (float)value * 1024.0);
			break;
		}
		case NPCCMD_ONEXPRGOTO: {
			int branch;
			value = READ_BYTE();
			if (value > MAX_BRANCH)
				D6Err("*ERROR* ONEXPR Max. Branches Exceeded");
			branch = EvalExpr(READ_BYTE());
			if (branch >= 0 && branch < value) {
				codex += 3;
				for (j = 0; j < value; ++j) {
					READ_WORD(Branch[j]);
				}
				codex = Branch[branch];
			}
			break;
		}
		case NPCCMD_ADDFLAG: case NPCCMD_SUBFLAG:
			READ_WORD(id);
			CHECK_INDEX(id, NPCFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_DATA(value, value, expr, EvalExpr);
			if (command == NPCCMD_ADDFLAG)
				gNpc->flag[id] += value;
			else if (command == NPCCMD_SUBFLAG)
				gNpc->flag[id] -= value;
			break;
		case NPCCMD_GIVESTOCK:
			READ_WORD(value);
			for (j = 0; j < MAX_NPCITEM; ++j)
				if (abs(gMonster[NPCI].npc->inventory[j]) == value) {
					gNpc->inventory[j] = 0;
					gNpc->itemValues[j] = 0;
					NetMsg_GIVEITEMTOPC(PCNUM, value, GIVE_GIFT, NULL);
					NetMsg_NPCINV(NPCI, j, 0, 0);
				}
			break;
		case NPCCMD_SAFETALK:
			READ_WORD(value);
			if (value)
				gMonster[NPCI].flags |= MONF_SAFETALK;
			else
				gMonster[NPCI].flags &= ~MONF_SAFETALK;
			break;
		case NPCCMD_KILLMSGQ:
			NetMsg_NPCKILLMSGQ(NPCI, -1);
			break;
		case NPCCMD_SUICIDE:
			MonsterSuicide(NPCI, 1);
			break;
		case NPCCMD_SETNPCPFLAG: {
			int npc;
			READ_WORD(npc);
			if (npc == NPCWHO_SELF)
				npc = NPCNUM;
			READ_WORD(flag);
			CHECK_INDEX(flag, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			if (npc < 0 || npc >= NPCREG_NUMOF)
				break;
			if (value)
				pc[PCNUM].npcFlags[npc] |= 1 << flag;
			else
				pc[PCNUM].npcFlags[npc] &= ~(1 << flag);
			NetMsg_NPCREGS(npc, PCNUM);
			break;
		}
		case NPCCMD_GROUPSETNPCPFLAG: {
			int n, member, npc;
			READ_WORD(npc);
			if (npc == NPCWHO_SELF)
				npc = NPCNUM;
			READ_WORD(flag);
			CHECK_INDEX(flag, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			if (npc < 0 || npc >= NPCREG_NUMOF)
				break;
			for (n = 0; n < gPartyN; ++n) {
				member = gPartyI[n];
				if (!gMonster[member].active)
					continue;
				if (gMonster[member].status)
					continue;
				if (!gNpc->link[member])
					continue;
				if (value)
					pc[member].npcFlags[npc] |= 1 << flag;
				else
					pc[member].npcFlags[npc] &= ~(1 << flag);
				NetMsg_NPCREGS(npc, member);
			}
			break;
		}
		case NPCCMD_SETQFLAG: {
			int actor, quest;
			READ_WORD(actor);
			READ_WORD(quest);
			CHECK_INDEX(quest, QFLAG_NUMOF, "*ERROR* QFlag# %d Out Of Range");
			READ_DATA(value, value, expr, EvalExpr);
			if (actor < 0)
				actor = PCNUM;
			if (actor < MAX_PC) {
				pc[actor].questFlags[quest] = value;
				if (gMultiPlayer && gController)
					NetMsg_PCQFLAG(actor, quest);
			}
			break;
		}
		case NPCCMD_ADDQFLAG: case NPCCMD_SUBQFLAG: {
			int quest, actor;
			READ_WORD(actor);
			READ_WORD(quest);
			CHECK_INDEX(quest, QFLAG_NUMOF, "*ERROR* QFlag# %d Out Of Range");
			READ_DATA(value, value, expr, EvalExpr);
			if (actor < 0)
				actor = PCNUM;
			if (actor < MAX_PC) {
				if (command == NPCCMD_ADDQFLAG)
					pc[actor].questFlags[quest] += value;
				else if (command == NPCCMD_SUBQFLAG)
					pc[actor].questFlags[quest] -= value;
				if (gMultiPlayer && gController)
					NetMsg_PCQFLAG(actor, quest);
			}
			break;
		}
		case NPCCMD_TRADEFLAG:
			READ_WORD(value);
			gNpc->tradeFlag = value;
			break;
		case NPCCMD_TRADEPC:
			if (gNpc->tradeFlag)
				NetMsg_NPCTRADE(PCNUM, NPCI);
			break;
		case NPCCMD_WANTITEM: {
			int add, slot;
			READ_WORD(value);
			READ_WORD(add);
			for (slot = 0; slot < MAX_NPCITEM; ++slot)
				if (gNpc->wanted[slot] == value)
					gNpc->wanted[slot] = 0;
			if (add) {
				for (slot = 0; slot < MAX_NPCITEM && gNpc->wanted[slot]; ++slot)
					;
				if (slot < MAX_NPCITEM)
					gNpc->wanted[slot] = value;
			}
			break;
		}
		case NPCCMD_ENCRANGE:
			READ_WORD(value);
			gNpc->encRange = value;
			break;
		case NPCCMD_BYERANGE:
			READ_WORD(value);
			gNpc->byeRange = value;
			break;
		case NPCCMD_GOODBYE: {
			int n;
			value = 0;
			for (n = 0; n < gNpc->goodbyeN; ++n)
				if (gNpc->goodbye[n] == PCNUM)
					value = 1;
			if (!value) {
				for (n = 0; n < gPartyN; ++n) {
					if (pc[gPartyI[n]].orderOps.banner == pc[PCNUM].orderOps.banner && gNpc->link[gPartyI[n]])
						value = 1;
				}
				if (value)
					gNpc->goodbye[gNpc->goodbyeN++] = PCNUM;
			}
			break;
		}
		case NPCCMD_PARTYSETPFLAG: {
			int member, index;
			READ_WORD(index);
			CHECK_INDEX(index, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			for (i = 0; i < gPartyN; ++i) {
				member = gPartyI[i];
				if (!gMonster[member].active)
					continue;
				if (pc[member].orderOps.banner != pc[PCNUM].orderOps.banner)
					continue;
				if (value)
					pc[member].npcFlags[NPCNUM] |= 1 << index;
				else
					pc[member].npcFlags[NPCNUM] &= ~(1 << index);
				NetMsg_NPCREGS(NPCNUM, member);
			}
			break;
		}
		case NPCCMD_QFLAGSETPFLAG: {
			int index, n, member, quest;
			READ_WORD(index);
			CHECK_INDEX(index, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			READ_WORD(quest);
			READ_WORD(state);
			for (n = 0; n < gPartyN; ++n) {
				member = gPartyI[n];
				if (!gMonster[member].active)
					continue;
				if (!gNpc->link[member])
					continue;
				if (pc[member].questFlags[quest] != state)
					continue;
				if (value)
					pc[member].npcFlags[NPCNUM] |= 1 << index;
				else
					pc[member].npcFlags[NPCNUM] &= ~(1 << index);
				NetMsg_NPCREGS(NPCNUM, member);
			}
			break;
		}
		case NPCCMD_GROUPTAKEITEM: {
			int taking, member, n, mode;
			READ_WORD(value);
			READ_WORD(mode);
			taking = 1;
			for (n = 0; n < gPartyN && taking; ++n) {
				member = gPartyI[n];
				if (!gMonster[member].active || !gNpc->link[member])
					continue;
				while (PCHaveItem(&pc[member], value) >= 0 && taking) {
					NetMsg_TAKEITEMFROMPC(member, value);
					if (mode > 0)
						taking = 0;
				}
			}
			break;
		}
		case NPCCMD_EXPBONUS: {
			int member, mode;
			READ_WORD(mode);
			READ_DATA(value, value, expr, EvalExpr);
			if (mode < 0) {
				if (gMonster[PCNUM].active && !gMonster[PCNUM].status)
					gPCExpAcc[PCNUM] += value;
			} else
				for (i = 0; i < gPartyN; ++i) {
					member = gPartyI[i];
					if (!gMonster[member].active || gMonster[member].status)
						continue;
					if (mode <= 0 || pc[member].owner == pc[PCNUM].owner)
						gPCExpAcc[member] += value;
				}
			break;
		}
		case 68: {
			int mode;
			READ_WORD(mode);
			READ_DATA(value, value, expr, EvalExpr);
			if (mode >= 0) {
				for (i = 0; i < gPartyN; ++i)
					value = gPartyI[i];
			}
			break;
		}
		case NPCCMD_VULNERABLE:
			READ_WORD(value);
			if (value)
				gMonster[NPCI].flags |= MONF_INVULNERABLE;
			else
				gMonster[NPCI].flags &= ~MONF_INVULNERABLE;
			break;
		case NPCCMD_GROUPTAKEGOLD: {
			int amount, all, member;
			READ_WORD(value);
			all = 0;
			if (!value) {
				value = MAX_GOLD;
				all = 1;
			}
			for (i = 0; i < gPartyN && value > 0; ++i) {
				member = gPartyI[i];
				if (!gMonster[member].active || (!gNpc->link[member] && pc[member].orderOps.banner != pc[PCNUM].orderOps.banner))
					continue;
				if (all)
					amount = pc[member].gold;
				else {
					if (pc[member].gold > value)
						amount = value;
					else
						amount = pc[member].gold;
					value -= amount;
				}
				if (amount > 0) {
					NetMsg_PCGOLD(member, -amount);
					gNpc->gold += amount;
				}
			}
			NetMsg_NPCINV(NPCI, -1, 0, 0);
			break;
		}
		case NPCCMD_SETMBITS: {
			int index;
			READ_WORD(index);
			READ_WORD(value);
			if (index >= 0 && index <= 31) {
				if (value)
					gNpcMBits[NPCNUM] |= 1 << index;
				else
					gNpcMBits[NPCNUM] &= ~(1 << index);
			}
			break;
		}
		case 0:
		default:
			sprintf(errMsg, "COMMAND ERROR: (%d)", command);
			D6Err(errMsg);
			break;
		}
	} while (!done);
	gNpc->unk_0120 = 0;
}

void PopLocalQx(NPC *npc, int index)
{
	int i;

	npc->npcLocQN--;
	for (i = index; i < npc->npcLocQN; i++)
		npc->npcLocQ[i] = npc->npcLocQ[i + 1];
}

void ProcessNPCTalk(int index)
{
	char keyword[84], spoken[84];
	int talkCode, key, type;

	if (gMonster[NPCI].npcId == NPC_TOADVILLAGER) {
		SetNPCMode(NPCI, MODE_READY);
		Monster_SetTarget(NPCI, PCNUM, 1);
	}
	type = ACT_TALK;
	talkCode = gNpc->npcActQ[index].value;
	key = gNpc->npcActQ[index].key;
	strcpy(keyword, gNpc->npcActQ[index].str);
	genResponseFlag = 1;
	if (key == -1)
		key = FindKey(keyword);
	if (key != -1)
		strcpy(keyword, KEY_TEXT(key));
	if (*gNpc->npcActQ[index].str)
		strcpy(spoken, gNpc->npcActQ[index].str);
	else
		strcpy(spoken, keyword);
	if (gNpc->npcActQ[index].str) {
		free(gNpc->npcActQ[index].str);
		gNpc->npcActQ[index].str = NULL;
	}
	NPCTalkFromPC(talkCode, key, spoken);
	if (gNpc->onact[type] != -1) {
		gTalkKey = key;
		gTalkCode = talkCode;
		if (key == -1)
			gTalkString = keyword;
		else
			gTalkString = KEY_TEXT(key);
		codex = gNpc->onact[type];
		ExecuteCode();
		if (genResponseFlag) {
			strcpy(keyword, "$BLANK$");
			gTalkKey = FindKey(keyword);
			if (gTalkKey == -1)
				gTalkString = keyword;
			else
				gTalkString = KEY_TEXT(gTalkKey);
			codex = gNpc->onact[type];
			ExecuteCode();
		}
	}
}

int NPCPriorTalk(int owner, int id, int count)
{
	int i;
	NPC *npc = gMonster[owner].npc;

	if (!npc)
		return 0;
	for (i = 0; i < count; i++) {
		if (npc->npcActQ[i].type == ACT_TALK && npc->npcActQ[i].pc == id)
			return 1;
	}
	return 0;
}

void NPCCodeLoop(void)
{
	int type, j, n, i, event, remove;

	if (!gMonster[NPCI].active || !gMonster[NPCI].npc ||
	    (gMonster[NPCI].status != STATUS_OK && gMonster[NPCI].status != STATUS_INANIMATE)) {
		for (j = 0; j < gNpc->npcActQN; j++) {
			if (gNpc->npcActQ[j].str) {
				free(gNpc->npcActQ[j].str);
				gNpc->npcActQ[j].str = NULL;
			}
		}
		gNpc->npcActQN = 0;
	} else {
		for (i = 0; i < gNpc->npcActQN;) {
			gNpcStopTime = MINUTE;
			gTalkString = NULL;
			PCNUM = gNpc->npcActQ[i].pc;
			type = gNpc->npcActQ[i].type;
			n = gNpc->npcActQ[i].value;
			if (type == ACT_USE || type == ACT_GIVEITEM)
				ACTITEM = n;
			else if (type == ACT_GIVEGOLD)
				ACTGOLD = n;
			remove = 1;
			switch (type) {
			case ACT_ATTACK:
			case ACT_USE:
			case ACT_STEAL:
			case ACT_GIVEITEM:
			case ACT_GIVEGOLD:
				if (gNpc->onact[type] != -1) {
					if (!gNpc->link[PCNUM])
						SetPCLinks(gNpc, PCNUM);
					codex = gNpc->onact[type];
					ExecuteCode();
				}
				break;
			case ACT_REPLY:
				ReleaseReplyLock(PCReply[PCNUM].actor, PCNUM, PCReply[PCNUM].response);
				PCReplyMsg(PCNUM, gNpc->npcActQ[i].key + gNpc->npcActQ[i].value);
				codex = gNpc->npcActQ[i].codex;
				gCodeReply = gNpc->npcActQ[i].value;
				ExecuteCode();
				break;
			case ACT_TALK:
				if (!PCReply[PCNUM].active) {
					if (gMonster[NPCI].flags & MONF_INTERRUPT) {
						if (!NPCPriorTalk(NPCI, PCNUM, i))
							remove = 0;
					} else
						ProcessNPCTalk(i);
				}
				break;
			case ACT_EXIT:
				PurgeNpcLocQ(NPCI, PCNUM);
				if (gNpc->onact[type] == -1)
					NetMsg_NPCADIOS(NPCI, PCNUM);
				else {
					codex = gNpc->onact[type];
					ExecuteCode();
				}
				break;
			case ACT_MSGRETURN:
				codex = gNpc->npcActQ[i].codex;
				ExecuteCode();
				break;
			case ACT_ALONE:
				if (gNpc->onact[type] != -1) {
					codex = gNpc->onact[type];
					ExecuteCode();
				}
				break;
			default:
				if (gNpc->onact[type] != -1) {
					codex = gNpc->onact[type];
					ExecuteCode();
				}
				break;
			}
			if (remove) {
				if (gNpc->npcActQ[i].type == ACT_TALK && gNpc->npcActQ[i].str) {
					free(gNpc->npcActQ[i].str);
					gNpc->npcActQ[i].str = NULL;
				}
				gNpc->npcActQN--;
				for (n = i; n < gNpc->npcActQN; n++)
					gNpc->npcActQ[n] = gNpc->npcActQ[n + 1];
			} else
				i++;
		}
	}
	if (gNpc->npcLocQN > 0) {
		PCNUM = gNpc->npcLocQ[0].pc;
		gTalkString = NULL;
		event = gNpc->npcLocQ[0].type;
		switch (event) {
		case LOCACT_DELAY:
			if (gNpc->npcLocQ[0].delay > g_frameMS)
				gNpc->npcLocQ[0].delay -= g_frameMS;
			else {
				codex = gNpc->npcLocQ[0].codex;
				PopLocalQx(gNpc, 0);
				ExecuteCode();
			}
			break;
		case LOCACT_GREET:
			codex = gNpc->npcLocQ[0].codex;
			PopLocalQx(gNpc, 0);
			if (gNpc->link[PCNUM])
				ExecuteCode();
			break;
		}
	}
}

void NPCCodeInit(void)
{
	gTalkString = 0;
	codex = 0;
	ExecuteCode();
}

void NPCLoadCode(NPC *npc)
{
	int id = npc->npcId, size;
	FILE *file = OpenPakFile("NPCDATA.PAK");

	size = NpcPakHead.code[id].length;
	npc->code = D6malloc(size);
	if (!npc->code) {
		sprintf(errMsg, "W&W: Malloc Error CodeBuff (%d Bytes)", size);
		D6Err(errMsg);
	}
	ReadNpcPakFile(npc->code, NPCPAK_CODE, id, file);
	code = npc->code;
	size = NpcPakHead.strings[id].length;
	npc->strBuff = D6malloc(size);
	if (!npc->strBuff) {
		sprintf(errMsg, "W&W: Malloc Error StringBuff (%d Bytes)", size);
		D6Err(errMsg);
	}
	ReadNpcPakFile(npc->strBuff, NPCPAK_STRINGS, id, file);
	strBuff = npc->strBuff;
	cstrx = TABLE_COUNT(strBuff);
	size = NpcPakHead.responses[id].length;
	npc->rspBuff = D6malloc(size);
	if (!npc->rspBuff) {
		sprintf(errMsg, "W&W: Malloc Error rspBuff (%d Bytes)", size);
		D6Err(errMsg);
	}
	ReadNpcPakFile(npc->rspBuff, NPCPAK_RESPONSES, id, file);
	rspBuff = npc->rspBuff;
	rspcstrx = TABLE_COUNT(rspBuff);
	ClosePakFile(file);
}

int GetNPCItemPrice(NPC *npc, int item)
{
	int price = Item[item].price;

	if (Item[item].flags & ITEM_STACK)
		price *= Item[item].charges.count * Item[item].charges.sides + Item[item].charges.bonus;
	if (npc->pricePercent > 0) {
		price = price * npc->pricePercent / 100;
		if (price < 1 && Item[item].price)
			price = 1;
	}
	return price;
}

int GetNPCSellItemPrice(NPC *npc, int owner, int slot)
{
	int price, item = pc[owner].inventory[slot].id;

	if (item == 0)
		return 0;
	price = 2 * GetSaleItemPrice(&pc[owner], item, slot, SHOPMODE_SELL);
	if (npc->sellPercent > 0)
		price = price * npc->sellPercent / 100;
	if (price > npc->gold)
		price = npc->gold + (price - npc->gold) / 10;
	return price;
}

void LoadNPCInventory(NPC *npc)
{
	TreasureRec *steal;
	long i;
	int item, count, file;
	TreasureRec *sale;

	memset(npc->inventory, 0, sizeof(npc->inventory));
	memset(npc->itemValues, 0, sizeof(npc->itemValues));
	if (npc->inventoryRule <= 0 && npc->stealInventory <= 0)
		return;
	file = open("D6TREAS.DAT", O_BINARY | O_RDONLY);
	if (file == -1)
		D6Err("DEEP6: Error! Can't Open D6TREAS.DAT");
	sale = NULL;
	steal = NULL;
	if (npc->inventoryRule > 0) {
		sale = D6malloc(MAX_TREASURE * sizeof(*sale));
		lseek(file, npc->inventoryRule * MAX_TREASURE * sizeof(*sale), SEEK_SET);
		read(file, sale, MAX_TREASURE * sizeof(*sale));
	}
	if (npc->stealInventory > 0) {
		steal = D6malloc(MAX_TREASURE * sizeof(*steal));
		lseek(file, npc->stealInventory * MAX_TREASURE * sizeof(*steal), SEEK_SET);
		read(file, steal, MAX_TREASURE * sizeof(*steal));
	}
	close(file);
	count = 0;
	if (npc->inventoryRule > 0) {
		int rolls;
		for (i = 0; i < MAX_TREASURE; i++) {
			if ((sale[i].type && Random(100) < sale[i].chance) || Random(2)) {
				switch (sale[i].type) {
				case TREASURE_ITEM:
					item = sale[i].result.dice.bonus;
					rolls = sale[i].result.dice.count;
					rolls *= sale[i].result.dice.sides;
					if (rolls == 0 && item != 0) {
						if (count < MAX_NPCITEM - 2) {
							npc->inventory[count] = item;
							npc->itemValues[count] = GetNPCItemPrice(npc, item);
							count++;
						} else if (Item[item].flags & ITEM_QUEST) {
							npc->inventory[MAX_NPCITEM - 1] = item;
							npc->itemValues[MAX_NPCITEM - 1] = GetNPCItemPrice(npc, item);
						}
					} else {
						rolls = Random(rolls) + 1;
						while (rolls && count < MAX_NPCITEM - 2) {
							item++;
							rolls--;
							if (Random(100) < sale[i].chance) {
								npc->inventory[count] = item;
								npc->itemValues[count] = GetNPCItemPrice(npc, item);
								count++;
							}
						}
					}
					break;
				case TREASURE_LIST:
					item = GetTreasureListItem(sale[i].result.choices,
					    sale[i].chance1, sale[i].chance2);
					if (item) {
						if (count < MAX_NPCITEM - 2) {
							npc->inventory[count] = item;
							npc->itemValues[count] = GetNPCItemPrice(npc, item);
							count++;
						} else if (Item[item].flags & ITEM_QUEST) {
							npc->inventory[MAX_NPCITEM - 1] = item;
							npc->itemValues[MAX_NPCITEM - 1] = GetNPCItemPrice(npc, item);
						}
					}
					break;
				case TREASURE_GOLD:
				case TREASURE_EXP:
				case 5:
					break;
				}
			}
		}
		if (sale)
			free(sale);
		if (count >= MAX_NPCITEM)
			goto done;
	}
	if (npc->stealInventory > 0) {
		int rolls;
		for (i = 0; i < MAX_TREASURE; i++) {
			if ((steal[i].type && Random(100) < steal[i].chance) || Random(2)) {
				switch (steal[i].type) {
				case TREASURE_ITEM:
					item = steal[i].result.dice.bonus;
					rolls = steal[i].result.dice.count * steal[i].result.dice.sides;
					if (rolls == 0 && item != 0) {
						if (count < MAX_NPCITEM) {
							npc->inventory[count] = -item;
							npc->itemValues[count] = GetNPCItemPrice(npc, item);
							count++;
						} else if (Item[item].flags & ITEM_QUEST) {
							npc->inventory[MAX_NPCITEM - 1] = item;
							npc->inventory[MAX_NPCITEM - 1] = -item;
							npc->itemValues[MAX_NPCITEM - 1] = GetNPCItemPrice(npc, item);
						}
					} else {
						rolls = Random(rolls) + 1;
						while (rolls && count < MAX_NPCITEM) {
							item++;
							rolls--;
							if (Random(100) < steal[i].chance) {
								npc->inventory[count] = -item;
								npc->itemValues[count] = GetNPCItemPrice(npc, item);
								count++;
							}
						}
					}
					break;
				case TREASURE_LIST:
					item = GetTreasureListItem(steal[i].result.choices,
					    steal[i].chance1, steal[i].chance2);
					if (item) {
						if (count < MAX_NPCITEM) {
							npc->inventory[count] = -item;
							npc->itemValues[count] = GetNPCItemPrice(npc, item);
							count++;
						} else if (Item[item].flags & ITEM_QUEST) {
							npc->inventory[MAX_NPCITEM - 1] = item;
							npc->inventory[MAX_NPCITEM - 1] = -item;
							npc->itemValues[MAX_NPCITEM - 1] = GetNPCItemPrice(npc, item);
						}
					}
					break;
				case TREASURE_GOLD:
				case TREASURE_EXP:
				case 5:
					break;
				}
			}
		}
	}
done:
	if (steal)
		free(steal);
}

void NPCUnloadCode(NPC *npc)
{
	free(npc->rspBuff);
	free(npc->strBuff);
	free(npc->code);
}

void LoadNPC(int owner)
{
	long i;
	NPC *npc;
	int id = gMonster[owner].npcId, file = open("D6NPC.DAT", O_BINARY | O_RDONLY);
	NPCRec record;

	if (file == -1)
		D6Err("DEEP6: Error! Can't Open D6NPC.DAT");
	lseek(file, id * sizeof(record), SEEK_SET);
	read(file, &record, sizeof(record));
	close(file);
	npc = D6malloc(sizeof(NPC));
	if (!npc)
		D6Err("DEEP6: *ERROR* Malloc NPC Memory");
	memset(npc, 0, sizeof(NPC));
	gMonster[owner].npc = npc;
	strcpy(npc->name, record.name);
	npc->gold = record.gold;
	npc->inventoryRule = record.inventoryRule;
	npc->stealInventory = record.stealInventory;
	npc->pricePercent = record.pricePercent;
	npc->sellPercent = record.sellPercent;
	npc->actor = owner;
	npc->npcId = gMonster[owner].npcId;
	memset(npc->flag, 0, sizeof(npc->flag));
	npc->npcState = 0;
	npc->enemy = -1;
	npc->tradeFlag = 0;
	npc->linked = 0;
	npc->aloneTime = 0;
	memset(npc->timer, 0, sizeof(npc->timer));
	memset(npc->leaving, 0, sizeof(npc->leaving));
	npc->encRange = 4 * TILE_SIZE;
	npc->byeRange = 10 * TILE_SIZE;
	npc->seconds = 30;
	npc->goodbyeN = 0;
	memset(npc->goodbye, 0, sizeof(npc->goodbye));
	memset(npc->wanted, 0, sizeof(npc->wanted));
	for (i = 0; i < MAX_MONITEM; i++)
		gMonster[owner].inventory[i] = 0;
	if (npc->inventoryRule > 0 || npc->stealInventory > 0)
		LoadNPCInventory(npc);
	for (i = 0; i < ACT_NUMOF; i++)
		npc->onact[i] = -1;
	npc->npcActQN = 0;
	npc->unk_0120 = 0;
	npc->npcLocQN = 0;
	NPCLoadCode(npc);
}

void SetPCLinks(NPC *npc, int owner)
{
	int i, member;

	npc->link[owner] = 1;
	npc->leaving[owner] = 0;
	npc->timer[owner] = 0;
	npc->aloneTime = 0;
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (pc[member].orderOps.banner == pc[owner].orderOps.banner) {
			npc->link[member] = 1;
			npc->leaving[member] = 0;
			npc->timer[member] = 0;
		}
	}
}

void NPCGreet(int actor, int owner)
{
	int i, member;

	gNpc = gMonster[actor].npc;
	if (gNpc->npcLocQN >= MAX_LOCQUEUE)
		return;
	SetPCLinks(gNpc, owner);
	gNpc->npcLocQ[gNpc->npcLocQN].pc = owner;
	gNpc->npcLocQ[gNpc->npcLocQN].type = LOCACT_GREET;
	gNpc->npcLocQ[gNpc->npcLocQN].codex = 0;
	gNpc->npcLocQ[gNpc->npcLocQN].delay = 0;
	gNpc->npcLocQ[gNpc->npcLocQN].unk_000A = 0;
	gNpc->npcLocQN++;
	if (gMonster[actor].npcId == NPC_SCABBAN) {
		for (i = 0; i < gPartyN; i++) {
			member = gPartyI[i];
			if (pc[member].questFlags[29] == 1) {
				pc[member].questFlags[29] = 2;
				if (gMultiPlayer && gController)
					NetMsg_PCQFLAG(member, 29);
			}
		}
	}
}

void NpcInitNPC(int owner, int slot)
{
	ActiveNpc[slot] = owner;
	LoadNPC(owner);
	NPCNUM = gMonster[owner].npcId;
	NPCI = owner;
	PCNUM = 0;
	gNpc = gMonster[owner].npc;
	code = gNpc->code;
	strBuff = gNpc->strBuff;
	rspBuff = gNpc->rspBuff;
	NPCCodeInit();
}

void PurgeNpcLocQ(int actor, int owner)
{
	NPC *npc = gMonster[actor].npc;
	int i, j, remove;

	if (npc) {
		for (i = 0; i < npc->npcLocQN;) {
			remove = 0;
			if (npc->npcLocQ[i].pc == owner) {
				remove = 1;
				if (npc->npcLocQ[i].type == LOCACT_DELAY) {
					for (j = 0; j < gPartyN && remove; j++) {
						if (gPartyI[j] != owner && npc->link[gPartyI[j]]) {
							npc->npcLocQ[i].pc = gPartyI[j];
							remove = 0;
						}
					}
				}
			}
			if (remove) {
				npc->npcLocQN--;
				for (j = i; j < npc->npcLocQN; j++)
					npc->npcLocQ[j] = npc->npcLocQ[j + 1];
			} else
				i++;
		}
	}
}

void SetNpcAlone(int owner)
{
	NPC *npc = gMonster[owner].npc;
	long i;
	int j;

	if (!npc)
		return;
	npc->npcState = 0;
	npc->npcLocQN = 0;
	NetMsg_NPCKILLMSGQ(owner, -1);
	for (i = 0; i < MAX_MSGID; i++) {
		if (gMsgIDNPC[i] == owner)
			gMsgID[i] = 0;
	}
	SetNPCMode(owner, MODE_READY);
	npc->aloneTime = 1000 * npc->seconds;
	npc->linked = 0;
	gMonster[owner].target = -1;
	gMonster[owner].inCombat = 0;
	gMonster[owner].flags &= ~MONF_INTERRUPT;
	if (gMonster[owner].status < STATUS_DEAD) {
		if (npc->npcActQN >= MAX_ACTQUEUE) {
			for (i = --npc->npcActQN; i >= 0; i--) {
				if (npc->npcActQ[i].type == ACT_EXIT || npc->npcActQ[i].type == ACT_MSGRETURN ||
				    npc->npcActQ[i].type == ACT_REPLY)
					continue;
				if (npc->npcActQ[i].str) {
					free(npc->npcActQ[i].str);
					npc->npcActQ[i].str = 0;
				}
				for (j = i; j < npc->npcActQN; j++)
					npc->npcActQ[j] = npc->npcActQ[j + 1];
				npc->npcActQ[npc->npcActQN].pc = 0;
				npc->npcActQ[npc->npcActQN].type = ACT_ALONE;
				npc->npcActQ[npc->npcActQN].codex = 0;
				npc->npcActQ[npc->npcActQN].value = 0;
				npc->npcActQ[npc->npcActQN].key = 0;
				npc->npcActQ[npc->npcActQN].str = 0;
				npc->npcActQN++;
				return;
			}
		}
		npc->npcActQ[npc->npcActQN].pc = 0;
		npc->npcActQ[npc->npcActQN].type = ACT_ALONE;
		npc->npcActQ[npc->npcActQN].codex = 0;
		npc->npcActQ[npc->npcActQN].value = 0;
		npc->npcActQ[npc->npcActQN].key = 0;
		npc->npcActQ[npc->npcActQN].str = 0;
		npc->npcActQN++;
	}
}

void NpcLeaveAll(int owner)
{
	int i, member, cleared;

	NetMsg_NPCKILLMSGQ(owner, -1);
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		cleared = 0;
		if (PCReply[member].active && PCReply[member].actor == owner) {
			PCReply[member].active = 0;
			cleared = 1;
		}
		if (cleared || gMonster[owner].npc->link[member])
			NetMsg_NPCADIOS(owner, member);
	}
	SetNpcAlone(owner);
}

void NpcLeaveGroup(int owner, int player)
{
	int i, member, notify, linked = 0;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (pc[member].orderOps.banner == pc[player].orderOps.banner) {
			NetMsg_NPCKILLMSGQ(owner, member);
			notify = 0;
			if (PCReply[member].active && PCReply[member].actor == owner) {
				PCReply[member].active = 0;
				notify = 1;
			}
			if (notify || gMonster[owner].npc->link[member])
				NetMsg_NPCADIOS(owner, member);
		}
		if (gMonster[owner].npc->link[member])
			linked = 1;
	}
	if (!linked)
		SetNpcAlone(owner);
}

void NpcDoneNPC(int owner)
{
	int i;
	NPC *npc = gMonster[owner].npc;

	if (!npc) {
		sprintf(zStr, "DEEP6: ERROR DONE NPC# %d IS NULL!", owner);
		D6Err(zStr);
	} else {
		PurgeNpcMsgQueue(owner, -1);
		for (i = 0; i < npc->npcActQN; i++) {
			if (npc->npcActQ[i].str) {
				free(npc->npcActQ[i].str);
				npc->npcActQ[i].str = 0;
			}
		}
		NPCUnloadCode(gMonster[owner].npc);
		free(gMonster[owner].npc);
		gMonster[owner].npc = 0;
	}
}

void NpcUpdate(void)
{
	int j, previous, index, linked, actor, i, member, owner, sequence;

	for (i = 0; i < numActiveNpc; i++) {
		actor = ActiveNpc[i];
		if (gMonster[actor].npcId == NPC_SKESERDA && gMonster[actor].mode == MODE_DIDDLEA) {
			sequence = gMonster[actor].definition->diddleAnim[0];
			NextMonsterAnimSet(actor, sequence, sequence, sequence, sequence);
		}
		if (gMonster[actor].npc->aloneTime > g_frameMS)
			gMonster[actor].npc->aloneTime -= g_frameMS;
		else
			gMonster[actor].npc->aloneTime = 0;
		for (j = 0; j < gPartyN; j++) {
			member = gPartyI[j];
			if (gMonster[actor].npc->timer[member] > g_frameMS)
				gMonster[actor].npc->timer[member] -= g_frameMS;
			else
				gMonster[actor].npc->timer[member] = 0;
		}
	}
	if (gMultiPlayer && !gController)
		return;
	if (gNpcStopTime > g_frameMS)
		gNpcStopTime -= g_frameMS;
	else
		gNpcStopTime = 0;
	for (index = 0; index < numActiveNpc; index++) {
		actor = ActiveNpc[index];
		NPCNUM = gMonster[actor].npcId;
		NPCI = actor;
		gTalkString = NULL;
		gNpc = gMonster[actor].npc;
		code = gNpc->code;
		strBuff = gNpc->strBuff;
		rspBuff = gNpc->rspBuff;
		NPCCodeLoop();
		previous = gNpc->npcState;
		for (j = 0; j < gNpc->goodbyeN; j++)
			NpcLeaveGroup(actor, gNpc->goodbye[j]);
		gNpc->goodbyeN = 0;
		if (!gNpc->npcState) {
			linked = 0;
			for (j = 0; j < gPartyN; j++) {
				owner = gPartyI[j];
				if (gNpc->link[owner]) {
					if (pc[owner].status)
						NetMsg_NPCADIOS(actor, owner);
					else
						linked = 1;
				}
			}
			if (gNpc->linked && !linked)
				SetNpcAlone(actor);
			gNpc->linked = linked;
			if (previous == NPCSTATE_VANISH && !(gMonster[actor].flags & MONF_VANISHED)) {
				MonsterVanish(actor);
				gMonster[actor].flags |= MONF_VANISHING;
			}
		} else {
			switch (gNpc->npcState) {
			case NPCSTATE_EXIT:
				NpcLeaveAll(actor);
				break;
			case NPCSTATE_VANISH:
				NpcLeaveAll(actor);
				if (!(gMonster[actor].flags & MONF_VANISHED)) {
					MonsterVanish(actor);
					gMonster[actor].flags |= MONF_VANISHING;
				}
				break;
			default:
				NpcLeaveAll(actor);
				break;
			}
			gNpc->linked = 0;
		}
	}
}

size_t LoadNpcPakHead(FILE *stream)
{
	memset(&NpcPakHead, 0, sizeof(NpcPakHead));
	fseek(stream, 0, SEEK_SET);
	return fread(&NpcPakHead, sizeof(NpcPakHead), 1, stream);
}

void ReadNpcPakFile(void *dest, int selector, int index, FILE *file)
{
	switch (selector) {
	case NPCPAK_KEYS:
		ReadPakFile(file, NpcPakHead.keys.offset,
			NpcPakHead.keys.length, dest);
		break;
	case NPCPAK_CODE:
		ReadPakFile(file, NpcPakHead.code[index].offset,
			NpcPakHead.code[index].length, dest);
		break;
	case NPCPAK_STRINGS:
		ReadPakFile(file, NpcPakHead.strings[index].offset,
			NpcPakHead.strings[index].length, dest);
		break;
	case NPCPAK_RESPONSES:
		ReadPakFile(file, NpcPakHead.responses[index].offset,
			NpcPakHead.responses[index].length, dest);
		break;
	}
}

void LoadLexiKeys(void)
{
	FILE *file = OpenPakFile("NPCDATA.PAK");
	int size = NpcPakHead.keys.length;

	keyBuff = D6malloc(size);
	if (!keyBuff) {
		sprintf(errMsg, "W&W: Malloc Error keyBuff (%d Bytes)", size);
		D6Err(errMsg);
	}
	ReadNpcPakFile(keyBuff, NPCPAK_KEYS, 0, file);
	ClosePakFile(file);
	gLexiconKeyX = TABLE_COUNT(keyBuff);
}

void InitNpc(void)
{
	long i;

	gMsgMDRID = 1;
	npcMsgIDX = 0;
	npcMsgTimer = 0;
	gNpcStopTime = 0;
	gNpcMsgDialogFlag = 0;
	for (i = 0; i < MAX_NPCMSG; i++)
		npcMsg[i] = NULL;
}

void DoneNpc(void)
{
	int i;

	for (i = 0; i < npcMsgIDX; i++) {
		if (npcMsg[i]) {
			free(npcMsg[i]);
			npcMsg[i] = 0;
		}
	}
	gMsgMDRID = 1;
	npcMsgIDX = 0;
	npcMsgTimer = 0;
	gNpcStopTime = 0;
	gNpcMsgDialogFlag = 0;
	scrollidx = 0;
}

void NpcDoneInterp(void)
{
	if (keyBuff) {
		free(keyBuff);
		keyBuff = 0;
	}
	gLexiconKeyX = 0;
}

void NpcInitSpoke(void)
{
	long i;

	gMsgMDRID = 1;
	npcMsgIDX = 0;
	npcMsgTimer = 0;
	for (i = 0; i < MAX_NPCMSG; i++)
		npcMsg[i] = NULL;
	gNpcStopTime = 0;
	gNpcMsgDialogFlag = 0;
	gTalkString = 0;
	scrollidx = 0;
	for (i = 0; i < MAX_PC; i++) {
		gLexiInKey[0] = 0;
		PCLexicon[i].top = 0;
		PCLexicon[i].scroll = 0;
		PCLexicon[i].key = -1;
		PCReply[i].active = 0;
	}
	ACTITEM = 0;
	ACTGOLD = 0;
}

void NpcInitInterp(void)
{
	FILE *file;

	memset(gNpcMBits, 0, sizeof(gNpcMBits));
	debugcode = 0;
	gMsgMDRID = 1;
	gNpcStopTime = 0;
	gNpcMsgDialogFlag = 0;
	file = OpenPakFile("NPCDATA.PAK");
	LoadNpcPakHead(file);
	ClosePakFile(file);
	keyBuff = 0;
	LoadLexiKeys();
	InitNpc();
	scrollidx = 0;
	NpcInitSpoke();
}
