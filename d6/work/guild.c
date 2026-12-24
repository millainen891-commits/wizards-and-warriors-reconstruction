#include <string.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include "dialog.h"
#include "spells.h"
#include "anim.h"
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
#include "pakfile.h"
#include "pccreate.h"
#include "pcskill.h"
#include "segwrite.h"
#include "soundefx.h"
#include "textmsg.h"
#include "townsmit.h"
#include "winmain.h"
#include "aset.h"
#include "guild.h"

int GMNUM;
char *GMkeyBuff;
GM *gGuildMaster, *gGM;

extern Bmp16 *gArrowButt[ARROWBUTT_NUMOF][NUM_BUTTSTATES];
extern int Random(int);
extern int gProcButtons;
extern int gPCNextButtI, gPCNextButtN;

int gGuildJournalFlag = 0;
int gGMJournalALLFlag = 0;
int GMkeyx = 0;
int gShopMsgDialogFlag = 0;
char gGMaster[GM_NUMOF][26] = {
	"",
	"Sir Elgar",
	"Onabe",
	"Smitty",
	"Roendalf",
	"Galliwag",
	"Master Wu",
	"Bratsol",
	"Lord Barrenhawk",
	"Munsey",
	"Damosh",
	"Xander",
	"Alonso",
	"Sinsei Asami",
	"Miruth",
	"Duke Brinsly",
	"Malakai",
	"Strumbold",
	"Sabastio",
	"Holthorne",
	"Buckly",
	"Gareth",
	"*NONAME*",
	"*NONAME*",
	"*NONAME*",
	"*NONAME*",
	"*NONAME*",
	"*NONAME*",
	"*NONAME*",
	"*NONAME*",
	"*NONAME*",
	"*NONAME*"
};

extern int codex;
extern char *rspBuff;
int GMFindKey(const char *);
void PurgeGMLocQ(int, int);
GmPakHeader GmPakHead;
extern char errMsg[];

int ACTBUTTON;
extern int PCNUM, cstrx, ACTGOLD, ACTITEM;
extern void *strBuff;
extern int npcMsgRSPNUM[];

void GMReleaseReplyLock(int pc)
{
	gLexiClear = 1;
	PCReply[pc].active = 0;
	if (gShopMsgDialogFlag && gDialogQueueTimer == DIALOGTIME_REPLY && npcMsgNPCQA[0])
		gDialogQueueTimer = -1;
	npcMsgTimer = -1;
}

void GMPurgeMsgQueue(void)
{
	int i;

	for (i = 0; i < gLocalN; i++)
		GMReleaseReplyLock(gLocalI[i]);
	i = 0;
	if (gShopMsgDialogFlag) {
		if (npcMsgNPCMDR[0] && npcMsgMSGID[0])
			ValidMSGID(npcMsgMSGID[0]);
		npcMsgNPCMDR[0] = 0;
		gDialogQueueTimer = -1;
		i = 1;
	}
	while (i < npcMsgIDX) {
		if (npcMsgNPCMDR[i] && npcMsgMSGID[i])
			ValidMSGID(npcMsgMSGID[i]);
		PopNPCMSG(i);
	}
}

void MakeGMJournalEntry(void)
{
	int all, i;

	if (!gGuildJournalFlag)
		return;
	all = gGMJournalALLFlag;
	if (npcMsgNPCIDX[0] == GM_GARETH)
		all = 1;
	if (all) {
		for (i = 0; i < gLocalN; i++) {
			PCJournalEntry(gLocalI[i], npcMsgPCNUM[0], npcMsgNPCIDX[0] + NPC_NUMOF,
				npcMsgMSGNUM[0], npcMsgMSGNUM[0] == -1 ? npcMsg[0] : NULL);
		}
	} else
		PCJournalEntry(npcMsgPCNUM[0], npcMsgPCNUM[0], npcMsgNPCIDX[0] + NPC_NUMOF,
			npcMsgMSGNUM[0], npcMsgMSGNUM[0] == -1 ? npcMsg[0] : NULL);
	if (npcMsgMSGNUM[0] != -1)
		ClearJournalNpcKey(npcMsgPCNUM[0], npcMsgNPCIDX[0] + NPC_NUMOF);
}

int ShopMsgTalker(int index)
{
	if (index != 0)
		D6Err("ShopMsgTalker Message INDEX != 0");
	if ((npcMsgNPCIDX[0] < 0 || npcMsgMSGNUM[0] == -1) &&
	    npcMsgPCNUM[0] >= 0 && npcMsgPCNUM[0] < MAX_PC)
		return npcMsgPCNUM[0];
	return npcMsgNPCIDX[0] + MAX_PC;
}

void ShopMsgTerminate(int index)
{
	GM *gm;

	if (index != 0)
		D6Err("ShopMsgTerminate Message INDEX != 0");
	gShopMsgDialogFlag = 0;
	if (npcMsgIDX <= 0) {
		npcMsgIDX = 0;
		return;
	}
	if ((int)npcMsgNPCIDX != -1 && npcMsgMSGNUM[0] != -1)
		SetNextSeq(SKSEQ_READY, SKSEQ_READY, SKSEQ_READY, SKSEQ_READY);
	gm = gGuildMaster;
	if ((int)npcMsgNPCIDX != -1 && npcMsgNPCMDR[0] && !npcMsgNPCQA[0] && ValidMSGID(npcMsgMSGID[0])) {
		if (gm->gmActQN >= MAX_ACTQUEUE)
			D6Err("*ERROR* GM ActQueue Size exceeded!");
		gm->gmActQ[gm->gmActQN].pc = npcMsgPCNUM[0];
		gm->gmActQ[gm->gmActQN].type = GMACT_MSGRETURN;
		gm->gmActQ[gm->gmActQN].codex = npcMsgNPCMDR[0];
		gm->gmActQ[gm->gmActQN].value = 0;
		gm->gmActQ[gm->gmActQN].key = 0;
		gm->gmActQN++;
	}
	PopNPCMSG(0);
	if (npcMsgIDX < 0)
		npcMsgIDX = 0;
}

unsigned GMMsgTime(char *s)
{
	return 500 + 25 * strlen(s);
}

int ShopMsgStartDialog(int index)
{
	int idle, duration;
	int third, fourth;
	int choices[16];
	int first, second;

	if (index != 0)
		D6Err("ShopMsgStartDialog Message INDEX != 0");

	gShopMsgDialogFlag = 1;
	if (npcMsgNPCIDX[0] != -1) {
		if (npcMsgMSGNUM[0] != -1)
			PlayPCTalk(npcMsgNPCIDX[0] + MAX_PC, npcMsgMSGNUM[0], 'K');
		else if (npcMsgPCNUM[0] >= 0 && npcMsgPCNUM[0] < MAX_PC)
			gTalkBit[npcMsgPCNUM[0]] = TALK_NOSOUND;
	} else if (npcMsgPCNUM[0] >= 0)
		gTalkBit[npcMsgPCNUM[0]] = TALK_NOSOUND;

	duration = GMMsgTime(npcMsg[0]);
	if (npcMsgNPCIDX[0] != -1 && npcMsgMSGNUM[0] != -1) {
		idle = SKSEQ_READY;
		AnimRandSeq(SKSEQ_TALKA, 3, choices);
		first = choices[0];
		second = duration > 2500 ? choices[1] : SKSEQ_READY;
		third = duration > 5000 ? choices[2] : idle;
		fourth = idle;
		if (AnimIsReady())
			gAnimSeq = ASET_READY;
		SetNextSeq(first, second, third, fourth);
	}

	if (npcMsgNPCIDX[0] != -1 && npcMsgPCNUM[0] != -1 && gGuildJournalFlag)
		MakeGMJournalEntry();

	if (npcMsgNPCIDX[0] != -1 && npcMsgNPCQA[0]) {
		int pc = npcMsgPCNUM[0];

		PCReply[pc].active = 1;
		PCReply[pc].top = 0;
		PCReply[pc].actor = npcMsgNPCIDX[0];
		PCReply[pc].reply = npcMsgNPCMDR[0];
		PCReply[pc].count = npcMsgNPCQA[0];
		PCReply[pc].response = npcMsgRSPNUM[0];
		ClearPCLexiReq(pc, 1);
		duration = DIALOGTIME_REPLY;
		if (npcMsgNPCMDR[0] && npcMsgMSGID[0])
			ValidMSGID(npcMsgMSGID[0]);
		npcMsgNPCMDR[0] = 0;
	}

	return duration;
}

void CheckShopMsgQueue(void)
{
	if (npcMsgIDX > 0 && !gShopMsgDialogFlag) {
		QueueDialogMsgSHOP(npcMsg[0], 0);
		gShopMsgDialogFlag = 1;
	}
}

void GMAddKey(void)
{
}

void GMDisplayResponse(const char *text, int npc, int mdr, int question, int message, int response)
{
	int id = 0;

	if (mdr) {
		id = gMsgMDRID + 1;
		if (++gMsgMDRID <= 0)
			gMsgMDRID = 1;
		AddMSGID(id, npc);
	}
	DisplayLocalMsg(text, npc, PCNUM, mdr, question, message, id, response);
}

void GMResponseMsg(const char *text, int mdr, int question, int message, int response)
{
	int keyCount, i, length, size, id;
	char out[256], keyword[256];

	if (!text[0])
		return;

	keyCount = 0;
	out[0] = 0;
	SetDialogStringColor(out, DIALOGCOLOR_GOLD);
	strcat(out, gGM->name);
	strcat(out, ": ");
	SetDialogStringColor(out, DIALOGCOLOR_WHITE);
	length = strlen(out);

	for (i = 0; text[i]; i++) {
		if (text[i] == '$') {
			if (text[++i] == 'N') {
				out[length] = 0;
				strcat(out, lpc[PCNUM].name);
				length = strlen(out);
			} else
				out[length++] = text[i];
		} else if (text[i] == '~') {
			i++;
			size = 0;
			while (text[i] && text[i] != '~') {
				if (text[i] == '_')
					out[length] = ' ';
				else
					out[length] = text[i];
				keyword[size++] = out[length++];
				i++;
			}
			keyword[size] = 0;
			id = GMFindKey(keyword);
			if (id != -1)
				addKey[keyCount++] = id;
			if (!text[i]) {
				D6Err("*ERROR* Missing ENDKEY Token '~'");
				i--;
			}
		} else if (text[i] == '@') {
			out[length] = 0;
			GMDisplayResponse(out, GMNUM, mdr, question, message, response);
			out[0] = 0;
			SetDialogStringColor(out, DIALOGCOLOR_GOLD);
			strcat(out, gGM->name);
			strcat(out, ": ");
			SetDialogStringColor(out, DIALOGCOLOR_WHITE);
			length = strlen(out);
		} else
			out[length++] = text[i];
	}
	out[length] = 0;
	GMDisplayResponse(out, GMNUM, mdr, question, message, response);
}

void GMPCReplyMsg(int pc, int reply)
{
	char message[256], decoded[256];

	message[0] = 0;
	SetDialogStringColor(message, DIALOGCOLOR_LIGHTBLUE);
	strcat(message, lpc[pc].name);
	strcat(message, ": ");
	SetDialogStringColor(message, DIALOGCOLOR_WHITE);
	UpperCaseName(message);
	DecodeString(decoded, GMString(reply), pc);
	strcat(message, decoded);
	strcat(message, "...");
	GMDisplayResponse(message, GMNUM, 0, 0, -1, 0);
}

void GMTalkFromPC(int key, const char *text)
{
	char message[256];

	message[0] = 0;
	SetDialogStringColor(message, DIALOGCOLOR_LIGHTBLUE);
	strcat(message, lpc[PCNUM].name);
	strcat(message, ": ");
	SetDialogStringColor(message, DIALOGCOLOR_WHITE);
	strcat(message, text);
	strcat(message, "...");
	GMDisplayResponse(message, GMNUM, 0, 0, -1, 0);
	if (key != -1)
		addKey[0] = key;
}

void GMMessage(const char *text)
{
	char message[256];

	gGM = gGuildMaster;
	GMNUM = gGM->id;
	message[0] = 0;
	SetDialogStringColor(message, DIALOGCOLOR_GOLD);
	strcat(message, gGM->name);
	strcat(message, ": ");
	SetDialogStringColor(message, DIALOGCOLOR_WHITE);
	strcat(message, text);
	QueueCombatMsg(message, 0, COLOR_WHITE);
}

int GMFindKey(const char *key)
{
	int i, off;

	for (i = 0, off = 4; i < GMkeyx; off += sizeof(LexiKey), i++) {
		if (!stricmp(GMkeyBuff + ((LexiKey *)(GMkeyBuff + off))->text, key))
			return i;
	}
	return -1;
}

int GMFindResponse(int id)
{
	int i;
	int off;
	int count = *(int *)rspBuff;

	for (i = 0, off = 4; i < count; i++, off += sizeof(ResponseRec))
		if (((ResponseRec *)(rspBuff + off))->key == id)
			return i;
	return -1;
}

extern int gTalkKey;
extern char *gTalkString;

void GMRespond(int key, const char *text)
{
	char message[256];
	ResponseRec *record;
	int index, offset, fallback, kind;

	message[0] = 0;
	SetDialogStringColor(message, DIALOGCOLOR_LIGHTBLUE);
	strcat(message, lpc[PCNUM].name);
	strcat(message, ": ");
	SetDialogStringColor(message, DIALOGCOLOR_WHITE);
	strcat(message, text);
	strcat(message, "...");
	GMDisplayResponse(message, GMNUM, 0, 0, -1, 0);

	if (key == -1) {
		sprintf(message, tguildstr[0], text);
		GMResponseMsg(message, 0, 0, -1, 0);
		return;
	}

	addKey[0] = key;
	index = GMFindResponse(key);
	if (index == -1) {
		sprintf(message, tguildstr[1], text);
		GMResponseMsg(message, 0, 0, -1, 0);
		return;
	}

	offset = 4 + index * sizeof(ResponseRec);
	fallback = -1;
	do {
		if (((ResponseRec *)(rspBuff + offset))->kind == RESPONSE_TEXT)
			fallback = offset;
		record = (ResponseRec *)(rspBuff + offset);
		kind = record->kind;
		if (kind == RESPONSE_TEXT) {
			GMResponseMsg(rspBuff + record->text, 0, 0, -1, 0);
			return;
		}
		offset += sizeof(ResponseRec);
	} while (((ResponseRec *)(rspBuff + offset))->key == key);

	if (fallback != -1)
		GMResponseMsg(rspBuff + ((ResponseRec *)(rspBuff + fallback))->text, 0, 0, -1, 0);
	else {
		sprintf(message, tguildstr[2], text);
		GMResponseMsg(message, 0, 0, -1, 0);
	}
}

void ExpMessage(int pc, int amount)
{
	char message[256];

	sprintf(message, tguildstr[3], lpc[pc].name, amount);
	QueueCombatMsg(message, 2000, COLOR_WHITE);
}

void GMDrawReplyWord(int base, int selection, int pc)
{
	char word[256];

	if (selection != -1) {
		strBuff = gGuildMaster->strBuff;
		if (!strBuff)
			D6Err("DEEP6: DrawReplyWord() Invalid GM->strBuff");
		DecodeString(word, GMString(base + selection), pc);
	} else
		word[0] = 0;
	sprintf(zStr, "|%s: %s", lpc[pc].name, word);
	DisplayTalkInput(zStr, 58);
}

void GMHiLiteReplyButt(int index, int pc, int x, int y)
{
	char word[256];
	int choice = buttVal[index];
	int drawY;

	y += 10;
	drawY = y + (choice - PCReply[pc].top) * 9;
	strBuff = gGuildMaster->strBuff;
	if (!strBuff)
		D6Err("DEEP6: HiLiteReplyButt() Invalid GM->strBuff");
	DecodeString(word, GMString(PCReply[pc].response + choice), pc);
	word[Font_StrMax(10, word, 80)] = 0;
	Text_FGSTR(10, word, x, drawY, COLOR_RED);
}

int GMSetReplyButts(int field, int pc, int x, int y)
{
	int count = PCReply[pc].count - PCReply[pc].top;
	int row, choice, width, drawY;
	char word[256];

	if (count > MAX_TALKROW)
		count = MAX_TALKROW;
	strBuff = gGuildMaster->strBuff;
	if (!strBuff)
		D6Err("DEEP6: SetReplyButt() Invalid GM->strBuff");

	strcpy(zStr, spokestr[120]);
	width = Font_StrWidth(8, zStr);
	Text_FGSTR(8, zStr, 50 - width / 2, y, COLOR_RED);
	y += 10;

	for (row = 0; row < count; row++) {
		drawY = y + row * 9;
		choice = row + PCReply[pc].top;
		DecodeString(word, GMString(PCReply[pc].response + choice), pc);
		word[Font_StrMax(8, word, 80)] = 0;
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

void GMOpReply(int pc, int response, int choice, int reply)
{
	if (PCReply[pc].active) {
		gBlockInput = 500;
		if (choice < 0 || choice >= PCReply[pc].count)
			choice = PCReply[pc].count - 1;
		gGM = gGuildMaster;
		if (gGM->gmActQN >= MAX_ACTQUEUE)
			D6Err("*ERROR* GM ActQueue Size exceeded!");
		gGM->gmActQ[gGM->gmActQN].pc = pc;
		gGM->gmActQ[gGM->gmActQN].type = GMACT_REPLY;
		gGM->gmActQ[gGM->gmActQN].codex = response;
		gGM->gmActQ[gGM->gmActQN].value = choice;
		gGM->gmActQ[gGM->gmActQN].key = reply;
		gGM->gmActQN++;
	}
	PCReply[pc].active = 0;
	gLexiClear = 1;
	if (gShopMsgDialogFlag && gDialogQueueTimer == DIALOGTIME_REPLY && npcMsgNPCQA[0])
		gDialogQueueTimer = -1;
	npcMsgTimer = -1;
}

void GMAbortReply(int pc)
{
	GMOpReply(pc, PCReply[pc].reply, PCReply[pc].count - 1, PCReply[pc].response);
}

void GMOpTalk(void)
{
}

void SetGMMode(void)
{
}

extern int gCodeReply;

#define CHECK_RANGE(index, limit, message) { \
	if (index < 0 || index >= limit) { \
		sprintf(errMsg, message, index); \
		D6Err(errMsg); \
	} \
}

int GMEvalExpr(unsigned expression)
{
	int id, i, bit, value, other;

	switch (expression) {
	case GMEXPR_FLAG:
		READ_WORD(value);
		CHECK_INDEX(value, GMFLAG_NUMOF, "*ERROR* Flag# %d Out Of Bounds");
		value = gGM->flag[value];
		break;
	case GMEXPR_RANDOM:
		READ_WORD(value);
		value = Random(value);
		break;
	case GMEXPR_GENDER:
		READ_WORD(value);
		if (value == -1)
			value = lpc[PCNUM].gender;
		else if (value < MAX_PC)
			value = lpc[value].gender;
		else
			value = 0;
		break;
	case GMEXPR_CLAN:
		READ_WORD(value);
		if (value == -1)
			value = lpc[PCNUM].clan;
		else if (value < MAX_PC)
			value = lpc[value].clan;
		else
			value = 0;
		break;
	case GMEXPR_ROLE:
		READ_WORD(value);
		if (value == -1)
			value = lpc[value].role;
		else if (value < MAX_PC)
			value = lpc[value].role;
		else
			value = 0;
		break;
	case GMEXPR_ALIGNMENT:
		READ_WORD(value);
		if (value == -1)
			value = lpc[PCNUM].alignment;
		else if (value < MAX_PC)
			value = lpc[value].alignment;
		else
			value = 50;
		break;
	case GMEXPR_STATUS:
		READ_WORD(value);
		if (value == -1)
			value = lpc[PCNUM].status;
		else if (value < MAX_PC)
			value = lpc[value].status;
		else
			value = 0;
		break;
	case GMEXPR_NPCSTATUS:
		READ_WORD(value);
		value = gNpcStatus[value];
		break;
	case GMEXPR_NPCFLAG:
		READ_WORD(id);
		READ_WORD(other);
		value = 0;
		break;
	case GMEXPR_PFLAG:
		READ_WORD(id);
		CHECK_INDEX(id, NPCREG_NUMOF, "*ERROR* NPCREG# %d Out Of Bounds");
		READ_WORD(value);
		CHECK_INDEX(value, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Bounds");
		value = (lpc[PCNUM].npcFlags[id] & (1 << value)) != 0;
		break;
	case GMEXPR_WFLAG:
		READ_WORD(value);
		READ_WORD(other);
		value = WState[value][other];
		break;
	case GMEXPR_HAVEITEM:
		READ_WORD(id);
		if (PCHaveItem(&lpc[PCNUM], id) >= 0)
			value = 1;
		else
			value = 0;
		break;
	case GMEXPR_NOITEM:
		READ_WORD(id);
		if (PCHaveItem(&lpc[PCNUM], id) >= 0)
			value = 0;
		else
			value = 1;
		break;
	case GMEXPR_GOLD:
		READ_WORD(value);
		if (value == -1)
			value = lpc[PCNUM].gold;
		else if (value < MAX_PC)
			value = lpc[value].gold;
		else
			value = 0;
		break;
	case GMEXPR_ACTITEM:
		value = ACTITEM;
		break;
	case GMEXPR_ACTGOLD:
		value = ACTGOLD;
		break;
	case GMEXPR_RATING:
		READ_WORD(value);
		value = lpc[PCNUM].npcRating[value];
		break;
	case GMEXPR_PCRATING:
		READ_WORD(value);
		if (value == -1)
			value = PCNUM;
		READ_WORD(id);
		CHECK_INDEX(id, NPC_NUMOF, "*ERROR* NPC# %d Out Of Bounds");
		if (value >= 0 && value < MAX_PC)
			value = lpc[value].npcRating[id];
		else
			value = 0;
		break;
	case GMEXPR_PCFLAG:
		READ_WORD(value);
		if (value == -1)
			value = PCNUM;
		READ_WORD(id);
		CHECK_INDEX(id, NPCREG_NUMOF, "*ERROR* NPCREG# %d Out Of Bounds");
		READ_WORD(bit);
		CHECK_INDEX(bit, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Bounds");
		if (value >= 0 && value < MAX_PC)
			value = (lpc[value].npcFlags[id] & (1 << bit)) != 0;
		else
			value = 0;
		break;
	case 19:
	case 20:
		value = 0;
		break;
	case GMEXPR_PARTYHAVEITEM:
		READ_WORD(id);
		value = 0;
		for (i = 0; i < gLocalN && !value; i++)
			if (PCHaveItem(&lpc[gLocalI[i]], id) >= 0)
				value = 1;
		break;
	case GMEXPR_ACTBUTTON:
		value = ACTBUTTON;
		break;
	case GMEXPR_QFLAG:
		READ_WORD(value);
		if (value == -1)
			value = PCNUM;
		READ_WORD(id);
		CHECK_INDEX(id, QFLAG_NUMOF, "*ERROR* QFlag# %d Out Of Bounds");
		if (value >= 0 && value < MAX_PC)
			value = lpc[value].questFlags[id];
		else
			value = 0;
		break;
	case GMEXPR_GUILD:
		READ_WORD(value);
		CHECK_RANGE(value, GUILD_NUMOF, "*ERROR* GUILD# %d Out Of Bounds");
		value = lpc[PCNUM].membership[value];
		break;
	case GMEXPR_ROLEINIT:
		READ_WORD(value);
		CHECK_RANGE(value, ROLE_NUMOF, "*ERROR* ROLEINIT# %d Out Of Bounds");
		value = lpc[PCNUM].roleProgress[value];
		break;
	case GMEXPR_GAMEDATA:
		value = 0;
		READ_WORD(id);
		if (id >= 0 && id < 4) {
			switch (id) {
			case GAMEDATA_TIME:
				value = lpc[PCNUM].gameData[GAMEDATA_TIME] / 60 / 60;
				break;
			case GAMEDATA_KILLS:
				value = lpc[PCNUM].gameData[GAMEDATA_KILLS];
				break;
			}
		}
		break;
	case GMEXPR_HAVEQTY:
		READ_WORD(id);
		value = PCHaveQTY(&lpc[PCNUM], id);
		break;
	case GMEXPR_PARTYQFLAG:
		READ_WORD(id);
		READ_WORD(bit);
		CHECK_INDEX(id, QFLAG_NUMOF, "*ERROR* QFlag# %d Out Of Bounds");
		value = bit == 0;
		for (i = 0; i < gLocalN; i++) {
			if (bit) {
				if (lpc[gLocalI[i]].questFlags[id] == bit)
					value = 1;
			} else if (lpc[gLocalI[i]].questFlags[id] != bit)
				value = 0;
		}
		break;
	case GMEXPR_PARTYHAVEQTY:
		READ_WORD(id);
		value = 0;
		for (i = 0; i < gLocalN; i++)
			value += PCHaveQTY(&lpc[gLocalI[i]], id);
		break;
	case GMEXPR_MBITS:
		READ_WORD(value);
		value = (gGMUniqueBits & (1 << value)) != 0;
		break;
	}
	return value;
}

extern int replyx;

#define GM_READ_VALUE(value) { \
	value = READ_BYTE(); \
	if (value == DATATYPE_CONST) { \
		READ_WORD(value); \
	} else if (value == DATATYPE_EXPR) { \
		value = GMEvalExpr(READ_BYTE()); \
	} else { \
		D6Debug("DEEP6: DATATYPE INVALID (CONST OR EXPR)", 1); \
		value = 0; \
	} \
}

void GMExecuteCode(void)
{
	int n, b, command, trait, member, value, id, j, status, condition, active, a, guild, i, k, done = 0;
	const char *word;

	do {
		command = READ_BYTE();
		switch (command) {
		case GMCMD_END:
			done = 1;
			break;
		case GMCMD_IF:
		case GMCMD_IFNOT:
			a = GMEvalExpr(READ_BYTE());
			j = READ_BYTE();
			value = READ_BYTE();
			if (value == DATATYPE_CONST) {
				READ_WORD(b);
			} else if (value == DATATYPE_EXPR) {
				b = GMEvalExpr(READ_BYTE());
			} else {
				D6Debug("DEEP6: DATATYPE INVALID (CONST OR EXPR)", 1);
				b = 0;
			}
			switch (j) {
			case IF_EQUAL:
				condition = a == b;
				break;
			case IF_NOT:
				condition = a != b;
				break;
			case IF_LESS:
				condition = a < b;
				break;
			case IF_GREATER:
				condition = a > b;
				break;
			}
			if (command == GMCMD_IFNOT)
				condition = !condition;
			if (condition)
				codex += 3;
			break;
		case GMCMD_GOTO:
			codex = *(i16 *)((u8 *)code + codex);
			break;
		case GMCMD_MSG:
			READ_WORD(id);
			GMResponseMsg(GMString(id), codex, 0, id, 0);
			done = 1;
			break;
		case GMCMD_QA:
			replyx = READ_BYTE();
			if (replyx > MAX_REPLY)
				D6Err("DEEP6: *ERROR* MAX_REPLY Exceeded!");
			READ_WORD(id);
			k = *(i16 *)((u8 *)code + codex);
			for (i = 0; i < replyx; ++i)
				codex += sizeof(i16);
			GMResponseMsg(GMString(id), codex, replyx, id, k);
			done = 1;
			break;
		case GMCMD_ONREPLY:
			if (gCodeReply == -1)
				D6Err("*ERROR* ONREPLY Not Set");
			value = READ_BYTE();
			if (gCodeReply >= value)
				D6Err("*ERROR* ONREPLY Reply Exceeds Branches");
			if (value > MAX_BRANCH)
				D6Err("*ERROR* ONREPLY Max. Branches Exceeded");
			for (i = 0; i < value; ++i)
				READ_WORD(Branch[i]);
			codex = Branch[gCodeReply];
			break;
		case GMCMD_SETFLAG:
			READ_WORD(n);
			CHECK_INDEX(n, GMFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			GM_READ_VALUE(value);
			gGM->flag[n] = value;
			break;
		case GMCMD_GIVEITEM:
			READ_WORD(value);
			GiveItemToPC(&lpc[PCNUM], -1, value, ITEMINIT_FULL, NULL, &status);
			break;
		case GMCMD_TAKEITEM:
			READ_WORD(value);
			TakeItemFromPC(&lpc[PCNUM], -1, value);
			break;
		case GMCMD_GIVEGOLD:
			READ_WORD(value);
			GivePCGold(&lpc[PCNUM], -1, value);
			break;
		case GMCMD_TAKEGOLD:
			READ_WORD(value);
			if (lpc[PCNUM].gold < value)
				value = lpc[PCNUM].gold;
			TakePCGold(&lpc[PCNUM], -1, value);
			break;
		case 16:
			codex += sizeof(i16);
			codex += sizeof(i16);
			break;
		case GMCMD_ONACT: {
			int label;
			value = READ_BYTE();
			READ_WORD(label);
			if (value > GMACT_NUMOF) {
				sprintf(errMsg, "*ERROR* ONACT ACTION Out of Range (%d)", value);
				D6Err(errMsg);
			}
			gGM->onact[value] = label;
			break;
		}
		case GMCMD_SETNPCFLAG:
			READ_WORD(id);
			CHECK_RANGE(id, NPC_NUMOF, "*ERROR* NPC# %d Out Of Bounds");
			READ_WORD(id);
			CHECK_INDEX(id, GMFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			codex += sizeof(i16);
			break;
		case GMCMD_SETPFLAG: {
			int npc, bit;
			READ_WORD(npc);
			CHECK_RANGE(npc, NPCREG_NUMOF, "*ERROR* NPCREG# %d Out Of Range");
			READ_WORD(bit);
			CHECK_INDEX(bit, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			if (value)
				lpc[PCNUM].npcFlags[npc] |= 1 << bit;
			else
				lpc[PCNUM].npcFlags[npc] &= ~(1 << bit);
			break;
		}
		case GMCMD_SETPCFLAG: {
			int npc, bit;
			READ_WORD(n);
			if (n == -1)
				n = PCNUM;
			READ_WORD(npc);
			CHECK_RANGE(npc, NPCREG_NUMOF, "*ERROR* NPCREG# %d Out Of Range");
			READ_WORD(bit);
			CHECK_INDEX(bit, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			if (value)
				lpc[n].npcFlags[npc] |= 1 << bit;
			else
				lpc[n].npcFlags[npc] &= ~(1 << bit);
			break;
		}
		case GMCMD_SETWFLAG: {
			int spoke, index;
			READ_WORD(spoke);
			READ_WORD(index);
			CHECK_INDEX(spoke, SPOKE_NUMOF, "*ERROR* Spoke# %d Out Of Range");
			CHECK_INDEX(index, WFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			WState[spoke][index] = value;
			break;
		}
		case GMCMD_SETPCDATA: {
			int attribute;
			READ_WORD(member);
			if (member == -1)
				member = PCNUM;
			READ_WORD(attribute);
			GM_READ_VALUE(value);
			switch (attribute) {
			case PCDATA_HP:
				if (lpc[member].status < STATUS_DEAD) {
					lpc[member].currentHP += value;
					if (lpc[member].currentHP <= 0) {
						lpc[member].currentHP = 0;
						lpc[member].status = STATUS_DEAD;
					}
				} else if (lpc[member].currentHP > lpc[member].maxHP)
					lpc[member].currentHP = lpc[member].maxHP;
				gNewInfoReady = 1;
				break;
			case PCDATA_MAXHP:
				lpc[member].maxHP += value;
				if (lpc[member].maxHP < 1)
					lpc[member].maxHP = 1;
				if (lpc[member].currentHP > lpc[member].maxHP)
					lpc[member].currentHP = lpc[member].maxHP;
				gNewInfoReady = 1;
				break;
			case PCDATA_ADDABILITY:
				if (lpc[member].ability[value] < MAX_ABILITY)
					++lpc[member].ability[value];
				break;
			case PCDATA_SUBABILITY:
				if (lpc[member].ability[value] > 1)
					--lpc[member].ability[value];
				break;
			case PCDATA_ADDTRAIT:
				if (!HasPCTrait(&lpc[member], value))
					GivePCTrait(&lpc[member], value);
				break;
			case PCDATA_SUBTRAIT:
				if (HasPCTrait(&lpc[member], value))
					TakePCTrait(&lpc[member], value);
				break;
			case PCDATA_ADDSPELL:
				if (!HasSpell(&lpc[member], value))
					LearnSpell(&lpc[member], value);
				break;
			case PCDATA_SUBSPELL:
				if (HasSpell(&lpc[member], value))
					ForgetSpell(&lpc[member], value);
				break;
			case PCDATA_ADDSKILL:
				if (XSkillLevel(&lpc[member], value) < MAX_SKILLLEVEL)
					lpc[member].skills[value] += 10;
				break;
			case PCDATA_POISON:
				break;
			}
			break;
		}
		case GMCMD_ADDRATING: {
			int npc;
			READ_WORD(npc);
			CHECK_RANGE(npc, NPC_NUMOF, "*ERROR* NPC# %d Out Of Range");
			GM_READ_VALUE(value);
			value += lpc[PCNUM].npcRating[npc];
			if (value < -MAX_NPCRATING)
				value = -MAX_NPCRATING;
			else if (value > MAX_NPCRATING)
				value = MAX_NPCRATING;
			lpc[PCNUM].npcRating[npc] = value;
			break;
		}
		case GMCMD_ADDPCRATING: {
			int member, npc;
			READ_WORD(member);
			if (member == -1)
				member = PCNUM;
			READ_WORD(npc);
			CHECK_RANGE(npc, NPC_NUMOF, "*ERROR* NPC# %d Out Of Range");
			GM_READ_VALUE(value);
			value += lpc[member].npcRating[npc];
			if (value < -MAX_NPCRATING)
				value = -MAX_NPCRATING;
			else if (value > MAX_NPCRATING)
				value = MAX_NPCRATING;
			lpc[member].npcRating[npc] = value;
			break;
		}
		case GMCMD_TALKKEY: {
			int id;
			READ_WORD(id);
			word = GMString(id);
			condition = 1;
			n = 0;
			i = 0;
			while (condition && !n) {
				if (!word[i] || !gTalkString[i])
					n = 1;
				if (word[i] == '&') {
					n = 1;
					if (gTalkKey == -1) {
						strcpy(zStr, word);
						zStr[i] = 0;
						gTalkKey = GMFindKey(zStr);
					}
				} else if (toupper(gTalkString[i]) != toupper(word[i]))
					condition = 0;
				++i;
			}
			if (condition) {
				codex += 3;
				GMTalkFromPC(gTalkKey, gTalkString);
				genResponseFlag = 0;
			}
			break;
		}
		case GMCMD_DELAY:
			READ_WORD(value);
			gGM->gmLocQ[gGM->gmLocQN].pc = PCNUM;
			gGM->gmLocQ[gGM->gmLocQN].type = LOCACT_DELAY;
			gGM->gmLocQ[gGM->gmLocQN].codex = codex;
			gGM->gmLocQ[gGM->gmLocQN].delay = value;
			gGM->gmLocQ[gGM->gmLocQN].unk_000A = 0;
			++gGM->gmLocQN;
			if (gGM->gmLocQN >= MAX_LOCQUEUE)
				--gGM->gmLocQN;
			else
				done = 1;
			break;
		case GMCMD_PARTYSETPFLAG: {
			int npc, bit;
			READ_WORD(npc);
			CHECK_RANGE(npc, NPCREG_NUMOF, "*ERROR* NPCREG# %d Out Of Range");
			READ_WORD(bit);
			CHECK_INDEX(bit, PFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			READ_WORD(value);
			for (i = 0; i < gLocalN; ++i) {
				member = gLocalI[i];
				if (value)
					lpc[member].npcFlags[npc] |= 1 << bit;
				else
					lpc[member].npcFlags[npc] &= ~(1 << bit);
			}
			break;
		}
		case GMCMD_KILLLOCQ:
			gGuildJournalFlag = 0;
			gGMJournalALLFlag = 0;
			gGM->gmLocQN = 0;
			break;
		case 29:
			codex += sizeof(i16);
			break;
		case GMCMD_ONEXPRGOTO: {
			int index, i;
			value = READ_BYTE();
			if (value > MAX_BRANCH)
				D6Err("*ERROR* ONEXPR Max. Branches Exceeded");
			index = GMEvalExpr(READ_BYTE());
			if (index >= 0 && index < value) {
				codex += 3;
				for (i = 0; i < value; ++i)
					READ_WORD(Branch[i]);
				codex = Branch[index];
			}
			break;
		}
		case GMCMD_ADDFLAG:
		case GMCMD_SUBFLAG:
			READ_WORD(n);
			CHECK_INDEX(n, GMFLAG_NUMOF, "*ERROR* Flag# %d Out Of Range");
			GM_READ_VALUE(value);
			if (command == GMCMD_ADDFLAG)
				gGM->flag[n] += value;
			else if (command == GMCMD_SUBFLAG)
				gGM->flag[n] -= value;
			break;
		case GMCMD_KILLMSGQ:
			gGuildJournalFlag = 0;
			gGMJournalALLFlag = 0;
			GMPurgeMsgQueue();
			break;
		case GMCMD_SETQFLAG:
			READ_WORD(member);
			READ_WORD(n);
			CHECK_INDEX(n, QFLAG_NUMOF, "*ERROR* QFlag# %d Out Of Range");
			GM_READ_VALUE(value);
			if (member == -1)
				member = PCNUM;
			if (member == -2) {
				for (j = 0; j < gLocalN; ++j)
					lpc[gLocalI[j]].questFlags[n] = value;
			} else if (member < MAX_PC)
				lpc[member].questFlags[n] = value;
			break;
		case GMCMD_ADDQFLAG:
		case GMCMD_SUBQFLAG:
			READ_WORD(k);
			READ_WORD(n);
			CHECK_INDEX(n, QFLAG_NUMOF, "*ERROR* QFlag# %d Out Of Range");
			GM_READ_VALUE(value);
			if (k == -1)
				k = PCNUM;
			if (k == -2) {
				for (i = 0; i < gLocalN; ++i) {
					if (command == GMCMD_ADDQFLAG)
						lpc[gLocalI[i]].questFlags[n] += value;
					else if (command == GMCMD_SUBQFLAG)
						lpc[gLocalI[i]].questFlags[n] -= value;
				}
			} else if (k < MAX_PC) {
				if (command == GMCMD_ADDQFLAG)
					lpc[k].questFlags[n] += value;
				else if (command == GMCMD_SUBQFLAG)
					lpc[k].questFlags[n] -= value;
			}
			break;
		case GMCMD_GOODBYE:
			gGameState = GS_TOWN;
			break;
		case GMCMD_SETGUILD:
			READ_WORD(guild);
			CHECK_INDEX(guild, GUILD_NUMOF, "*ERROR* Guild# %d Out Of Range");
			GM_READ_VALUE(value);
			lpc[PCNUM].membership[guild] = value;
			break;
		case GMCMD_SETROLEINIT:
			READ_WORD(id);
			CHECK_INDEX(id, ROLE_NUMOF, "*ERROR* RoleInit# %d OutOfRange");
			GM_READ_VALUE(value);
			lpc[PCNUM].roleProgress[id] = value;
			break;
		case GMCMD_SETROLE:
			GM_READ_VALUE(value);
			CHECK_INDEX(value, ROLE_NUMOF, "*ERROR* New Role %d OutOfRange");
			lpc[PCNUM].roleLevel[lpc[PCNUM].role] = lpc[PCNUM].level;
			lpc[PCNUM].role = value;
			trait = GetPCRoleTrait(&lpc[PCNUM]);
			if (trait != -1)
				GivePCTrait(&lpc[PCNUM], trait);
			if (value == ROLE_PALADIN || value == ROLE_MONK) {
				LearnSpell(&lpc[PCNUM], SPELL_HEAL);
				if (lpc[PCNUM].maxMana[SCHOOL_SPIRIT] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_SPIRIT] = MIN_SCHOOLMANA;
			}
			if (value == ROLE_SAMURAI) {
				LearnSpell(&lpc[PCNUM], SPELL_BURN);
				if (lpc[PCNUM].maxMana[SCHOOL_SUN] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_SUN] = MIN_SCHOOLMANA;
			}
			if (value == ROLE_BARD) {
				LearnSpell(&lpc[PCNUM], SPELL_FRIGHTEN);
				if (lpc[PCNUM].maxMana[SCHOOL_MOON] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_MOON] = MIN_SCHOOLMANA;
				LearnSpell(&lpc[PCNUM], SPELL_ENFEEBLE);
				if (lpc[PCNUM].maxMana[SCHOOL_FIEND] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_FIEND] = MIN_SCHOOLMANA;
			}
			if (value == ROLE_NINJA) {
				LearnSpell(&lpc[PCNUM], SPELL_NIMBLE);
				if (lpc[PCNUM].maxMana[SCHOOL_MOON] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_MOON] = MIN_SCHOOLMANA;
			}
			if (value == ROLE_RANGER) {
				LearnSpell(&lpc[PCNUM], SPELL_STINKBOMB);
				if (lpc[PCNUM].maxMana[SCHOOL_VINE] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_VINE] = MIN_SCHOOLMANA;
			}
			if (value == ROLE_VALKYRIE) {
				LearnSpell(&lpc[PCNUM], SPELL_HEAL);
				if (lpc[PCNUM].maxMana[SCHOOL_SPIRIT] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_SPIRIT] = MIN_SCHOOLMANA;
				LearnSpell(&lpc[PCNUM], SPELL_SHOCK);
				if (lpc[PCNUM].maxMana[SCHOOL_STONE] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_STONE] = MIN_SCHOOLMANA;
			}
			if (value == ROLE_ASSASSIN) {
				LearnSpell(&lpc[PCNUM], SPELL_NIMBLE);
				if (lpc[PCNUM].maxMana[SCHOOL_MOON] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_MOON] = MIN_SCHOOLMANA;
				LearnSpell(&lpc[PCNUM], SPELL_BLOODLUST);
				if (lpc[PCNUM].maxMana[SCHOOL_FIEND] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_FIEND] = MIN_SCHOOLMANA;
			}
			if (value == ROLE_WARLOCK) {
				LearnSpell(&lpc[PCNUM], SPELL_FRIGHTEN);
				if (lpc[PCNUM].maxMana[SCHOOL_MOON] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_MOON] = MIN_SCHOOLMANA;
				LearnSpell(&lpc[PCNUM], SPELL_BLOODLUST);
				if (lpc[PCNUM].maxMana[SCHOOL_FIEND] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_FIEND] = MIN_SCHOOLMANA;
			}
			if (value == ROLE_ZENMASTER) {
				LearnSpell(&lpc[PCNUM], SPELL_HEAL);
				if (lpc[PCNUM].maxMana[SCHOOL_SPIRIT] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_SPIRIT] = MIN_SCHOOLMANA;
				LearnSpell(&lpc[PCNUM], SPELL_TORCHLIGHT);
				if (lpc[PCNUM].maxMana[SCHOOL_SUN] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_SUN] = MIN_SCHOOLMANA;
				LearnSpell(&lpc[PCNUM], SPELL_NIMBLE);
				if (lpc[PCNUM].maxMana[SCHOOL_MOON] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_MOON] = MIN_SCHOOLMANA;
				LearnSpell(&lpc[PCNUM], SPELL_ARMORPLATE);
				if (lpc[PCNUM].maxMana[SCHOOL_STONE] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_STONE] = MIN_SCHOOLMANA;
				LearnSpell(&lpc[PCNUM], SPELL_SLOW);
				if (lpc[PCNUM].maxMana[SCHOOL_VINE] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_VINE] = MIN_SCHOOLMANA;
				LearnSpell(&lpc[PCNUM], SPELL_ENFEEBLE);
				if (lpc[PCNUM].maxMana[SCHOOL_FIEND] < MIN_SCHOOLMANA)
					lpc[PCNUM].maxMana[SCHOOL_FIEND] = MIN_SCHOOLMANA;
			}
			lpc[PCNUM].experience = 0;
			lpc[PCNUM].level = 1;
			CurrentPCLevel(&lpc[PCNUM], 1);
			RemoveAllRestrictedItems(&lpc[PCNUM], PCNUM);
			gNewInfoReady = 1;
			break;
		case GMCMD_JOURNAL: {
			int id;
			gGuildJournalFlag = 1;
			READ_WORD(id);
			word = GMString(id);
			PCJournalEntry(PCNUM, PCNUM, GMNUM + NPC_NUMOF, -1, word);
			break;
		}
		case GMCMD_ENDJOURNAL:
			gGuildJournalFlag = 0;
			gGMJournalALLFlag = 0;
			break;
		case GMCMD_REGTIME:
			READ_WORD(value);
			if (value) {
				lpc[PCNUM].gameReg.flags |= GAMEREG_TIME;
				lpc[PCNUM].gameData[GAMEDATA_TIME] = 0;
			} else
				lpc[PCNUM].gameReg.flags &= (u16)~GAMEREG_TIME;
			break;
		case GMCMD_REGKILLS:
			READ_WORD(value);
			if (value) {
				lpc[PCNUM].gameReg.flags |= GAMEREG_KILLS;
				lpc[PCNUM].gameData[GAMEDATA_KILLS] = 0;
			} else
				lpc[PCNUM].gameReg.flags &= (u16)~GAMEREG_KILLS;
			break;
		case GMCMD_TAKEQTY: {
			int quantity;
			READ_WORD(value);
			READ_WORD(quantity);
			TakeQTYFromPC(&lpc[PCNUM], value, quantity);
			break;
		}
		case GMCMD_JOURNALALL:
			READ_WORD(value);
			gGMJournalALLFlag = value;
			break;
		case GMCMD_PARTYTAKEITEM: {
			int once;
			READ_WORD(value);
			READ_WORD(once);
			active = 1;
			for (i = 0; i < gLocalN && active; ++i) {
				member = gLocalI[i];
				while (PCHaveItem(&lpc[member], value) >= 0 && active) {
					TakeItemFromPC(&lpc[member], -1, value);
					if (once > 0)
						active = 0;
				}
			}
			break;
		}
		case GMCMD_PARTYTAKEQTY: {
			int quantity, member;
			READ_WORD(value);
			READ_WORD(quantity);
			for (i = 0; i < gLocalN && quantity > 0; ++i) {
				member = gLocalI[i];
				n = PCHaveQTY(&lpc[member], value);
				if (n > quantity)
					n = quantity;
				TakeQTYFromPC(&lpc[member], value, n);
				quantity -= n;
			}
			break;
		}
		case GMCMD_ADDSHOPITEM: {
			int view;
			READ_WORD(view);
			READ_WORD(value);
			active = 0;
			for (i = 0; i < MAX_SHOPITEM && !active; ++i) {
				if (gSmitInfo[view][i].item == value) {
					++gSmitInfo[view][i].quantity;
					active = 1;
				}
			}
			for (i = 0; i < MAX_SHOPITEM && !active; ++i) {
				if (gSmitInfo[view][i].item <= 0) {
					gSmitInfo[view][i].quantity = 1;
					gSmitInfo[view][i].item = value;
					active = 1;
				}
			}
			break;
		}
		case GMCMD_EXPBONUS: {
			int i;
			READ_WORD(member);
			GM_READ_VALUE(value);
			if (member < 0) {
				lpc[PCNUM].experience += value;
				ExpMessage(PCNUM, value);
			} else {
				for (i = 0; i < gLocalN; ++i) {
					lpc[gLocalI[i]].experience += value;
					ExpMessage(gLocalI[i], value);
				}
			}
			break;
		}
		case 52: {
			int member;
			READ_WORD(member);
			GM_READ_VALUE(value);
			if (member >= 0) {
				for (i = 0; i < gLocalN; ++i) {
				}
			}
			break;
		}
		case GMCMD_SETMBITS: {
			int bit;
			unsigned mask;
			READ_WORD(bit);
			READ_WORD(value);
			if (bit >= 0 && bit <= 31) {
				mask = 1 << bit;
				if (value)
					gGMUniqueBits |= mask;
				else
					gGMUniqueBits &= ~mask;
			}
			break;
		}
		case 0:
		case 2:
		case 5:
		case 6:
		case 31:
		default:
			sprintf(errMsg, "COMMAND ERROR: (%d)", command);
			D6Err(errMsg);
			break;
		}
	} while (!done);
	gGM->unk_007C = 0;
}

void GMPopLocalQx(GM *gm, int index)
{
	int i;

	gm->gmLocQN--;
	for (i = index; i < gm->gmLocQN; i++)
		gm->gmLocQ[i] = gm->gmLocQ[i + 1];
}

void ProcessGMTalk(int index)
{
	int key = gGM->gmActQ[index].key;
	int type = GMACT_TALK;
	char text[81], *word;

	strcpy(text, gGM->gmActQ[index].str);
	free(gGM->gmActQ[index].str);
	gGM->gmActQ[index].str = NULL;
	genResponseFlag = 1;
	if (gGM->onact[type] != -1) {
		gTalkKey = key;
		if (key == -1)
			gTalkString = text;
		else
			gTalkString = GMkeyBuff + ((LexiKey *)(GMkeyBuff + key * sizeof(LexiKey) + 4))->text;
		codex = gGM->onact[type];
		GMExecuteCode();
	}
	if (genResponseFlag) {
		if (key == -1)
			GMRespond(key, text);
		else {
			word = GMkeyBuff + ((LexiKey *)(GMkeyBuff + key * sizeof(LexiKey) + 4))->text;
			GMRespond(GMFindKey(word), word);
		}
	}
}

void GMProcessButton(int pc, int button)
{
	gGM = gGuildMaster;
	if (gGM) {
		if (gGM->gmActQN >= MAX_ACTQUEUE)
			D6Err("*ERROR* GM ActQueue Size exceeded!");
		gGM->gmActQ[gGM->gmActQN].pc = pc;
		gGM->gmActQ[gGM->gmActQN].type = GMACT_BUTTON;
		gGM->gmActQ[gGM->gmActQN].codex = 0;
		gGM->gmActQ[gGM->gmActQN].value = button;
		gGM->gmActQ[gGM->gmActQN].key = 0;
		gGM->gmActQN++;
	}
}

void GMProcessItemButton(int pc, int button, int item)
{
	gGM = gGuildMaster;
	if (gGM) {
		if (gGM->gmActQN >= MAX_ACTQUEUE)
			D6Err("*ERROR* GM ActQueue Size exceeded!");
		gGM->gmActQ[gGM->gmActQN].pc = pc;
		gGM->gmActQ[gGM->gmActQN].type = GMACT_BUTTON;
		gGM->gmActQ[gGM->gmActQN].codex = 0;
		gGM->gmActQ[gGM->gmActQN].value = button;
		gGM->gmActQ[gGM->gmActQN].key = item;
		gGM->gmActQN++;
	}
}

void GMProcessReply(int pc, int input)
{
	LexiconRec *request;

	if (!PCReply[pc].active)
		return;
	request = &PCLexicon[pc];
	gLexiRefresh = 1;
	gLexiHiLite = abs(input);
	GMHiLiteReplyButt(abs(input) - 1, pc, 12, 338);
	if (input > 0) {
		gLexiHiLite = 0;
		request->key = buttVal[abs(input) - 1];
		gLexiInKey[0] = 0;
		if (request->key == -1)
			return;
		GMOpReply(pc, PCReply[pc].reply, request->key, PCReply[pc].response);
		ClearPCLexiReq(pc, 0);
		ClearInfoBarLine(0);
	}
}

int GMReplyReq(int field, int pc)
{
	gLexiButtI = field;
	DrawPCScroll();
	field = GMSetReplyButts(field, pc, 12, 338);
	GMDrawReplyWord(PCReply[pc].response, PCLexicon[pc].key, pc);
	gLexiButtN = field - gLexiButtI;
	return field;
}

void GMCodeLoop(void)
{
	int type, i, slot, item, button, remove, action;
	GM *script;

	for (action = 0; action < gGM->gmActQN;) {
		PCNUM = gGM->gmActQ[action].pc;
		type = gGM->gmActQ[action].type;
		button = gGM->gmActQ[action].value;
		item = gGM->gmActQ[action].key;
		ACTITEM = 0;
		if (type == GMACT_BUTTON) {
			ACTBUTTON = button;
			ACTITEM = item;
		}
		remove = 1;
		switch (type) {
		case GMACT_REPLY:
			GMReleaseReplyLock(PCNUM);
			GMPCReplyMsg(PCNUM, gGM->gmActQ[action].key + gGM->gmActQ[action].value);
			codex = gGM->gmActQ[action].codex;
			gCodeReply = gGM->gmActQ[action].value;
			GMExecuteCode();
			break;
		case GMACT_TALK:
			if (!PCReply[PCNUM].active)
				ProcessGMTalk(action);
			break;
		case GMACT_EXIT:
			PurgeGMLocQ(GMNUM, PCNUM);
		case 1:
		case 2:
			slot = gGM->onact[type];
			if (slot != -1) {
				codex = slot;
				GMExecuteCode();
			}
			break;
		case GMACT_MSGRETURN:
			codex = gGM->gmActQ[action].codex;
			GMExecuteCode();
			break;
		case GMACT_BUTTON:
			slot = gGM->onact[type];
			if (slot != -1) {
				codex = slot;
				GMExecuteCode();
			}
			break;
		default:
			slot = gGM->onact[type];
			if (slot != -1) {
				codex = slot;
				GMExecuteCode();
			}
			break;
		}
		if (remove) {
			gGM->gmActQN--;
			for (i = action; i < gGM->gmActQN; i++)
				gGM->gmActQ[i] = gGM->gmActQ[i + 1];
		} else
			action++;
	}
	if (gGM->gmLocQN > 0) {
		PCNUM = gGM->gmLocQ[0].pc;
		type = gGM->gmLocQ[0].type;
		switch (type) {
		case LOCACT_DELAY:
			if (gGM->gmLocQ[0].delay > g_frameMS) {
				gGM->gmLocQ[0].delay -= g_frameMS;
				break;
			}
			script = gGM;
			codex = script->gmLocQ[0].codex;
			GMPopLocalQx(script, 0);
			GMExecuteCode();
			break;
		case LOCACT_GREET:
			script = gGM;
			codex = script->gmLocQ[0].codex;
			GMPopLocalQx(script, 0);
			GMExecuteCode();
			break;
		}
	}
}

void GMCodeInit(void)
{
	codex = 0;
	GMExecuteCode();
}

void GMLoadCode(GM *gm)
{
	int index = gm->id;
	FILE *file = OpenPakFile("GMDATA.PAK");
	int size = GmPakHead.code[index].length;

	gm->code = D6malloc(size);
	if (!gm->code) {
		sprintf(errMsg, "W&W: Malloc Error CodeBuff (%d Bytes)", size);
		D6Err(errMsg);
	}
	ReadGmPakFile(gm->code, NPCPAK_CODE, index, file);
	code = gm->code;
	size = GmPakHead.strings[index].length;
	gm->strBuff = D6malloc(size);
	if (!gm->strBuff) {
		sprintf(errMsg, "W&W: Malloc Error StringBuff (%d Bytes)", size);
		D6Err(errMsg);
	}
	ReadGmPakFile(gm->strBuff, NPCPAK_STRINGS, index, file);
	strBuff = gm->strBuff;
	cstrx = *(int *)strBuff;
	size = GmPakHead.responses[index].length;
	gm->rspBuff = D6malloc(size);
	if (!gm->rspBuff) {
		sprintf(errMsg, "W&W: Malloc Error rspBuff (%d Bytes)", size);
		D6Err(errMsg);
	}
	ReadGmPakFile(gm->rspBuff, NPCPAK_RESPONSES, index, file);
	rspBuff = gm->rspBuff;
	ClosePakFile(file);
}

void GMUnloadCode(GM *script)
{
	free(script->rspBuff);
	free(script->strBuff);
	free(script->code);
}

void LoadGM(int index)
{
	GM *gm;
	long i;

	gm = D6malloc(sizeof(*gm));
	if (!gm)
		D6Err("DEEP6: *ERROR* Malloc GM Memory");
	gGuildMaster = gm;
	memcpy(gm->name, gGMaster[index], sizeof(gm->name));
	gm->id = index;
	memset(gm->flag, 0, sizeof(gm->flag));
	for (i = 0; i < GMACT_NUMOF; i++)
		gm->onact[i] = -1;
	gm->gmActQN = 0;
	gm->unk_007C = 0;
	gm->gmLocQN = 0;
	GMLoadCode(gm);
}

void GMGreet(int pc)
{
	gGM = gGuildMaster;
	if (gGM) {
		gBlockInput = 500;
		gGM->gmLocQ[gGM->gmLocQN].pc = pc;
		gGM->gmLocQ[gGM->gmLocQN].type = LOCACT_GREET;
		gGM->gmLocQ[gGM->gmLocQN].codex = 0;
		gGM->gmLocQ[gGM->gmLocQN].delay = 0;
		gGM->gmLocQ[gGM->gmLocQN].unk_000A = 0;
		if (++gGM->gmLocQN >= MAX_LOCQUEUE)
			gGM->gmLocQN--;
	}
}

void GMInitGM(int index)
{
	LoadGM(index);
	GMNUM = index;
	gGM = gGuildMaster;
	code = gGM->code;
	gShopMsgDialogFlag = 0;
	strBuff = gGM->strBuff;
	PCNUM = 0;
	rspBuff = gGM->rspBuff;
	GMCodeInit();
}

void PurgeGMLocQ(int unused, int pc)
{
	GM *gm = gGuildMaster;
	int i, j, remove;

	if (!gm)
		return;
	i = 0;
	while (i < gm->gmLocQN) {
		remove = 0;
		if (gm->gmLocQ[i].pc == pc) {
			remove = 1;
			if (gm->gmLocQ[i].type == 0) {
				for (j = 0; j < gLocalN && remove; j++) {
					if (gLocalI[j] != pc) {
						gm->gmLocQ[i].pc = gLocalI[j];
						remove = 0;
					}
				}
			}
		}
		if (remove) {
			gm->gmLocQN--;
			for (j = i; j < gm->gmLocQN; j++)
				gm->gmLocQ[j] = gm->gmLocQ[j + 1];
		} else
			i++;
	}
}

void SetGMAlone(int owner)
{
	int i;
	GM *gm = gGuildMaster;

	if (gm) {
		gGuildJournalFlag = 0;
		gGMJournalALLFlag = 0;
		gm->gmLocQN = 0;
		GMPurgeMsgQueue();
		for (i = 0; i < MAX_MSGID; i++)
			if (gMsgIDNPC[i] == owner)
				gMsgID[i] = 0;
	}
}

void GMLeaveAll(int owner)
{
	int i, pc;

	GMPurgeMsgQueue();
	for (i = 0; i < gLocalN; i++) {
		pc = gLocalI[i];
		PCReply[pc].active = 0;
	}
	SetGMAlone(owner);
}

void GMDoneGM(void)
{
	gShopMsgDialogFlag = 0;
	if (!gGuildMaster) {
		sprintf(zStr, "DEEP6: ERROR DONE GUILDMASTER IS NULL!");
		D6Err(zStr);
		return;
	}
	GMUnloadCode(gGuildMaster);
	free(gGuildMaster);
	gGuildMaster = NULL;
	gGuildJournalFlag = 0;
}

void GMUpdate(void)
{
	gGM = gGuildMaster;
	GMNUM = gGM->id;
	code = gGM->code;
	strBuff = gGM->strBuff;
	rspBuff = gGM->rspBuff;
	GMCodeLoop();
}

void LoadGmPakHead(FILE *file)
{
	memset(&GmPakHead, 0, sizeof(GmPakHead));
	fseek(file, 0, SEEK_SET);
	fread(&GmPakHead, sizeof(GmPakHead), 1, file);
}

void ReadGmPakFile(void *buffer, int section, int index, FILE *file)
{
	switch (section) {
	case NPCPAK_KEYS: ReadPakFile(file, GmPakHead.keys.offset, GmPakHead.keys.length, buffer); break;
	case NPCPAK_CODE: ReadPakFile(file, GmPakHead.code[index].offset, GmPakHead.code[index].length, buffer); break;
	case NPCPAK_STRINGS: ReadPakFile(file, GmPakHead.strings[index].offset, GmPakHead.strings[index].length, buffer); break;
	case NPCPAK_RESPONSES: ReadPakFile(file, GmPakHead.responses[index].offset, GmPakHead.responses[index].length, buffer); break;
	}
}

void GMLoadLexiKeys(void)
{
	FILE *file = OpenPakFile("GMDATA.PAK");
	int size = GmPakHead.keys.length;

	GMkeyBuff = D6malloc(size);
	if (!GMkeyBuff) {
		sprintf(errMsg, "W&W: Malloc Error GMkeyBuff (%d Bytes)", size);
		D6Err(errMsg);
	}
	ReadGmPakFile(GMkeyBuff, NPCPAK_KEYS, 0, file);
	ClosePakFile(file);
	GMkeyx = *(int *)GMkeyBuff;
}

void InitGM(void)
{
	long i;

	gTalkCursorFlag = -1;
	gShopMsgDialogFlag = 0;
	gGuildJournalFlag = 0;
	gGMJournalALLFlag = 0;
	gMsgMDRID = 1;
	PurgeMSGID();
	npcMsgIDX = 0;
	npcMsgTimer = 0;
	for (i = 0; i < MAX_NPCMSG; i++)
		npcMsg[i] = NULL;
}

void DoneGM(void)
{
	int i;

	gTalkCursorFlag = 0;
	gShopMsgDialogFlag = 0;
	for (i = 0; i < npcMsgIDX; i++) {
		if (npcMsg[i]) {
			free(npcMsg[i]);
			npcMsg[i] = NULL;
		}
	}
	gMsgMDRID = 1;
	PurgeMSGID();
	npcMsgIDX = 0;
	npcMsgTimer = 0;
	scrollidx = 0;
	gGuildJournalFlag = 0;
	gGMJournalALLFlag = 0;
}

void GMDoneInterp(void)
{
	gShopMsgDialogFlag = 0;
	if (GMkeyBuff) {
		free(GMkeyBuff);
		GMkeyBuff = NULL;
	}
	GMkeyx = 0;
}

void GMInitSpoke(void)
{
	int i;

	InitGM();
	gShopMsgDialogFlag = 0;
	gGMJournalALLFlag = 0;
	scrollidx = 0;
	for (i = 0; i < MAX_PC; i++) {
		PCReply[i].active = 0;
		PCLexicon[i].top = 0;
		PCLexicon[i].scroll = 0;
		gLexiInKey[0] = 0;
		PCLexicon[i].key = -1;
	}
	ACTITEM = 0;
	ACTGOLD = 0;
	ACTBUTTON = 0;
}

void GMInitInterp(void)
{
	FILE *file;

	gMsgMDRID = 1;
	gShopMsgDialogFlag = 0;
	gGMJournalALLFlag = 0;
	file = OpenPakFile("GMDATA.PAK");
	LoadGmPakHead(file);
	ClosePakFile(file);
	GMkeyBuff = NULL;
	GMkeyx = 0;
	GMLoadLexiKeys();
	InitGM();
	scrollidx = 0;
	GMInitSpoke();
}
