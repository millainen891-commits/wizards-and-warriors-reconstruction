#include <windows.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <dplobby.h>
#include "graphobj.h"
#include "spells.h"
#include "palette.h"
#include "soundfx.h"
#include "audio.h"
#include "atqlist.h"
#include "audioc.h"
#include "bspobj.h"
#include "cardctrl.h"
#include "combat.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "entity.h"
#include "fountain.h"
#include "globals.h"
#include "langutil.h"
#include "menu.h"
#include "mpconn.h"
#include "msgreq.h"
#include "olist.h"
#include "particle.h"
#include "pccreate.h"
#include "pcorders.h"
#include "pctalk.h"
#include "pushy.h"
#include "scenload.h"
#include "soundefx.h"
#include "terrain.h"
#include "textmsg.h"
#include "townsmit.h"
#include "traps.h"
#include "treasure.h"
#include "vector.h"
#include "wclock.h"
#include "wcoll.h"
#include "winmain.h"
#include "network.h"

#define MAX_OOMESSAGES (32)
#define MAX_PINGTIMES (128)
#define MAX_PINGSENT (256)

#define PLAYER_TIMEOUT (60000)
#define PCAOP_TIMEOUT (10000)
#define TIMEOUT_CHECKTIME (1000)
#define MIN_PINGTIMES (16)

typedef struct {
	DPID sender;
	DPID recipient;
	DWORD bytes;
} MessageInfo;

extern LPDIRECTPLAY4A gDP;
extern void *gSendBuffer;

D6MSG_SWITCHPACK D6msg_SWITCHPACK;
D6MSG_GENTPACK D6msg_GENTPACK;
D6MSG_GOXTPACK D6msg_GOXTPACK;
D6MSG_GTERPACK D6msg_GTERPACK;

void NetMsg_SENDSWITCHPACK(u32 dest, int count);
void ProcMsgSWITCHPACK(D6MSG_SWITCHPACK *msg);
void NetMsg_SENDGENTPACK(u32 dest, int count);
void ProcMsgGENTPACK(D6MSG_GENTPACK *msg);
void NetMsg_SENDGTERPACK(u32 dest, int count);
void NetMsg_ADDGTERPACK(u32 dest, int object);
void NetMsg_FLUSHGTERPACK(u32 dest);
void ProcMsgGTERPACK(D6MSG_GTERPACK *msg);
void NetMsg_SENDGOXTPACK(u32 dest, int count);
void NetMsg_ADDGOXTPACK(u32 dest, int index);
void NetMsg_FLUSHGOXTPACK(u32 dest);
void ProcMsgGOXTPACK(D6MSG_GOXTPACK *msg);
void ProcMsgSENDMOUNTPACK(D6MSG_MOUNTPACK *msg);
void NetMsg_SENDMOUNTPACK(u32 dest);
void NetMsg_SENDGMONPACK(u32 dest, int count);
void NetMsg_ADDGMONPACK(u32 dest, int index);
void NetMsg_FLUSHGMONPACK(u32 dest);
void ProcMsgGMONPACK(D6MSG_GMONPACK *msg);
void NetMsg_SENDPCDATA(int count);
void ProcMsgPCPACK(D6MSG_PCPACK *msg);
void NetMsg_SENDMONDATA(int count);
void ProcMsgMDPACK(D6MSG_MDPACK *msg);
void NetMsg_SENDPUSHPACK(int count);
void NetMsg_ADDPUSHPACK(GraphObj *object);
void ProcMsgPUSHPACK(D6MSG_PUSHPACK *msg);

D6MSG_PUSHPACK D6msg_PUSHPACK;
D6MSG_MDPACK D6msg_MDPACK;
D6MSG_GMONPACK D6msg_GMONPACK;

extern PCMount gPCMount[MAX_PCMOUNT];
extern PCAction PCActionQ[];
extern Model *gModelPtr[MAX_MONMODEL + MAX_PC];
extern void PropEFX_ActivateEmitter(short, int);

void ProcMsgPCAOP(D6MSG_PCAOP *msg);
void ProcMsgNEWMONS(D6MSG_NEWMONS *msg);
void ProcMsgMONVANISHREMOVE(D6MSG_MONVANREM *msg);
void ProcMsgMONCLEAR(D6MSG_MONCLEAR *msg);
void ProcMsgMONXLATE(D6MSG_MONXLATE *msg);
void ProcMsgMONFADE(D6MSG_MONFADE *msg);
void ProcMsgSFX(D6MSG_SFX *msg);
void ProcMsgEFX(D6MSG_EFX *msg);
void ProcMsgMOVENT(D6MSG_MOVENT *msg);
void ProcMsgAWARDEXP(D6MSG_AWARDEXP *msg);
void ProcMsgNEWMISSILE(D6MSG_NEWMISSILE *msg);
void ProcMsgMSLMOVE(D6MSG_MSLMOVE *msg);
void ProcMsgMSLORIGIN(D6MSG_MSLORIGIN *msg);
void ProcMsgMSLATTACH(D6MSG_MSLATTACH *msg);
void ProcMsgOBJANIM(D6MSG_OBJANIM *msg);
void ProcMsgOBJTWID(D6MSG_OBJTWID *msg);
void ProcMsgREVIEW(D6MSG_REVIEW *msg);
void ProcMsgZEROINVITEM(D6MSG_ZEROINVITEM *msg);
void ProcMsgNEWATTACH(D6MSG_NEWATTACH *msg);
void ProcMsgEQITEM(D6MSG_EQITEM *msg);
void NetMsg_EQITEM(int player, int item, int slot);
void ProcMsgPOLYMONS(D6MSG_POLYMONS *msg);
void ProcMsgPOLYMORPH(D6MSG_POLYMORPH *msg);

vec3_t gPCAOPDeltaMove[MAX_PLAYERS];
FILE *net_fp;

void ProcMsgPOLYCET(D6MSG_POLYCET *msg);
void ProcMsgORDEROPS(D6MSG_ORDEROPS *msg);
void ProcMsgHPMAX(D6MSG_HPMAX *msg);
void ProcMsgPCUPDATE(D6MSG_PCUPDATE *msg);
void ProcMsgPCINV(D6MSG_PCINV *msg);
void ProcMsgDETACHITEM(D6MSG_DETACHITEM *msg);
void ProcMsgADDOEXT(D6MSG_ADDOEXT *msg);
void ProcMsgDELOEXT(D6MSG_DELOEXT *msg);
void ProcMsgNEWITEM(D6MSG_NEWITEM *msg);
void ProcMsgNEWPROP(D6MSG_NEWPROP *msg);
void ProcMsgDROPITEM(D6MSG_DROPITEM *msg);
void ProcMsgINVCHARGES(D6MSG_INVCHARGES *msg);
void ProcMsgI2ITEM(D6MSG_I2ITEM *msg);
void ProcMsgSWAPWEAPONEQUIP(D6MSG_SWAPWEAP *msg);
void ProcMsgMONSWAPWEAPONEQUIP(D6MSG_MONSWAPWEAP *msg);
void ProcMsgREQSWAPWEAP(D6MSG_REQSWAPWEAP *msg);
void ProcMsgREQUIVER(D6MSG_REQUIVER *msg);
void ProcMsgEQUIPQUIVER(D6MSG_EQUIPQUIVER *msg);
void ProcMsgTORCHLIGHT(D6MSG_TORCHLIGHT *msg);
void ProcMsgSPIRITEYE(D6MSG_SPIRITEYE *msg);
void ProcMsgPCGAMEREG(D6MSG_PCGAMEREG *msg);
void ProcMsgPCQFLAG(D6MSG_PCQFLAG *msg);
void ProcMsgGIVEITEMTOPC(D6MSG_GIVEITPC *msg);
void ProcMsgTAKEITEMFROMPC(D6MSG_TAKEITPC *msg);

GUID gGuid;
DPSESSIONDESC2 gDPDesc;
GUID gSessionAvail[4];
char *gDPDriverDesc[MAX_DPDRIVERS];
char gSessionName[MAX_SESSIONS][MAX_SESSIONNAME];
GUID gDPDriverGUID[MAX_DPDRIVERS];

void ProcMsgDELTERROBJ(D6MSG_DELTERRO *msg);
void ProcMsgREQITEMACK(D6MSG_REQITEMACK *ack);
void ProcMsgREQITEM(D6MSG_REQITEM *msg);
void ProcMsgPCITEM(D6MSG_PCITEM *msg);
void ProcMsgDAMITEM(D6MSG_DAMITEM *msg);
void NetMsg_DAMITEM(int player, int slot, int item, int condition);
void ProcMsgPCGOLD(D6MSG_PCGOLD *msg);
void ProcMsgCHATMSG(D6MSG_CHATMSG *msg);
void ProcMsgNPCBUYACK(D6MSG_NPCBUYACK *ack);
void ProcMsgNPCBUYSELL(D6MSG_NPCBUYSELL *msg);
void ProcMsgNPCTRADE(D6MSG_NPCTRADE *msg);
void ProcMsgNPCINV(D6MSG_NPCINV *msg);
void ProcMsgNPCREGS(D6MSG_NPCREGS *msg);
void ProcMsgNPCKILLMSGQ(D6MSG_NPCKILLMSGQ *msg);
void ProcMsgNPCMDR(D6MSG_NPCMDR *msg);
void ProcMsgNPCMSG(D6MSG_NPCMSG *msg);
void ProcMsgRLOCK(D6MSG_RLOCK *msg);
void ProcMsgREPLY(D6MSG_REPLY *msg);
void ProcMsgNPCTLK(D6MSG_NPCTLK *msg);
void ProcMsgADDKEY(D6MSG_ADDKEY *msg);
void ProcMsgNPCBYE(D6MSG_NPCBYE *msg);
void ProcMsgNPCADIOS(D6MSG_NPCADIOS *msg);
void ProcMsgTEXTMSG(D6MSG_TEXTMSG *msg);
void ProcMsgCOMBMSG(D6MSG_COMBMSG *msg);
void ProcMsgPCTALK(D6MSG_PCTALK *msg);
void ProcMsgXPOLYS(D6MSG_XPOLYS *msg);
void ProcMsgDOMOUNT(D6MSG_DOMOUNT *msg);

u32 gLastPingCount[MAX_PLAYERS];
u16 gRemoteGuarenteedCounter[MAX_PLAYERS][2];
i32 gLastPCAOP[MAX_PLAYERS];
i32 remlist[MAX_PLAYERS];
u32 gPingTimes[MAX_PINGTIMES];
SendBuffer *gOO_Message_Buffer[MAX_PLAYERS][MAX_OOMESSAGES];
u32 gPingSentTimeStack[MAX_PINGSENT];
u32 gAveragePing[MAX_PLAYERS][2];

int gMDPackIdx, gGTERPackIdx, gPCPackIdx, gGOXTPackIdx, gGMONPackIdx;
D6MSG_PCPACK D6msg_PCPACK;
u16 gLocalStreamCounter;

void ProcMsgMOUNTACK(D6MSG_MOUNTACK *msg);
void ProcMsgMOUNT(D6MSG_MOUNT *msg);
void ProcMsgINSPECTACK(D6MSG_INSPECTACK *ack);
void ProcMsgINSPECT(D6MSG_INSPECT *msg);
void ProcMsgDISARMTRAPACK(D6MSG_DISARMTRAPACK *msg);
void ProcMsgDISARMTRAP(D6MSG_DISARMTRAP *msg);
void ProcMsgHITSWACK(D6MSG_HITSWACK *ack);
void ProcMsgHITSW(D6MSG_HITSW *msg);
void ProcMsgSMASHACK(D6MSG_SMASHACK *ack);
void ProcMsgSMASH(D6MSG_SMASH *msg);
void ProcMsgFOUNTAINACK(D6MSG_FOUNTAINACK *ack);
void ProcMsgFOUNTAIN(D6MSG_FOUNTAIN *msg);
void ProcMsgLATCHPROPACK(D6MSG_LATCHPROPACK *ack);
void ProcMsgLATCHPROP(D6MSG_LATCHPROP *msg);
void ProcMsgPCLATCH(D6MSG_PCLATCH *msg);
void ProcMsgPCORDERS(D6MSG_PCORDERS *msg);
void ProcMsgGIVEACK(D6MSG_GIVEACK *ack);
void ProcMsgGIVEITEM(D6MSG_GIVEITEM *msg);
void ProcMsgUSEACK(D6MSG_USEACK *ack);
void ProcMsgUSEITEM(D6MSG_USEITEM *msg);
void ProcMsgSPELLACK(D6MSG_SPELLACK *ack);
void ProcMsgSPELL(D6MSG_SPELL *msg);
void ProcMsgCHESTSPELLACK(D6MSG_CHESTSPELLACK *ack);
void NetMsg_CHESTSPELLACK(int player);
void ProcMsgCHESTSPELL(D6MSG_CHESTSPELL *msg);
void ProcMsgCHESTUSEACK(D6MSG_CHESTUSEACK *ack);
void NetMsg_CHESTUSEACK(int player, int slot);
void ProcMsgCHESTUSE(D6MSG_CHESTUSE *msg);
void ProcMsgFIGHTACK(D6MSG_FIGHTACK *ack);
void ProcMsgFIGHT(D6MSG_FIGHT *msg);
void ProcMsgVBITE(D6MSG_VBITE *msg);
void ProcMsgHIDE(D6MSG_HIDE *msg);
void ProcMsgSPECOP(D6MSG_SPECOP *msg);
void ProcMsgSTEALACK(D6MSG_STEALACK *ack);
void ProcMsgSTEAL(D6MSG_STEAL *msg);
void LoadNetPCToPC(PC *player, NetPC *netpc);
void LoadPCToNetPC(NetPC *netpc, const PC *player, u32 owner);
void ProcMsgACKNO(D6MSG_ACKNO *msg);
void NetMsg_ACKNO(u32 dest, int status, int data);
void ProcMsgDSTACK(D6MSG_DSTACK *msg);
void ProcMsgTALENT(D6MSG_TALENT *msg);
void ProcMsgAFFLI(D6MSG_AFFLI *msg);
void ProcMsgPMAN(D6MSG_PMAN *msg);
void ProcMsgPCDATA(D6MSG_PCDATA *msg);
void ProcMsgDELPARTY(D6MSG_DELPARTY *msg);
void NetMsg_DELPARTY(u32 owner);
void ProcMsgADDPARTY(D6MSG_ADDPARTY *msg);
void NetMsg_ADDPARTY(u32 owner);
void ProcMsgPEXIT(D6MSG_PEXIT *msg);
void ProcMsgPENTRY(D6MSG_PENTRY *msg);
void ProcMsgPPC(D6MSG_PPC *msg);
void NetMsg_PPC(const PC *player, int index, u32 dest);
void ProcMsgPALL(D6MSG_PALL *msg);
void NetMsg_PALL(u32 dest);
void ProcMsgREQPARTY(D6MSG_RQP *msg);
void NetMsg_PARTY(u32 dest);
void ProcMsgDELPC(D6MSG_DELPC *msg);
void ProcMsgADDPC(D6MSG_ADDPC *msg);
void ProcMsgPLOC(D6MSG_PLOC *msg);
void ProcMsgIDS(D6MSG_ID *msg);
void NetMsg_IDS(void);
void ProcMsgSTARTTOWN(D6MSG_START_TOWN *msg);
void ProcMsgPKILLS(D6MSG_PKILLS *msg);
void ProcMsgPLAYERREADY(D6MSG_PLAYER_READY *msg);
void ProcMsgALLPLAYERSREADY(D6MSG_ALL_PLAYERS_READY *msg);
void ProcMsgMONSTERDIFF(D6MSG_MONSTER_DIFF *msg);
void ProcMsgENCFREQ(D6MSG_ENC_FREQ *msg);
void ProcMsgLEAVEPREGAME(D6MSG_LEAVE_PREGAME *msg);
void ProcMsgREQALLGAMEOPTS(D6MSG_REQALLGAMEOPT *msg);
void ProcMsgPREGAMEMSG(D6MSG_PREGAME_MSG *msg);
void NetMsg_GAMEINFO(u32 dest);
void ProcMsgGAMEINFO(D6MSG_GAMEINFO *msg);
void HostLost(void);
i32 DropFromSession(u32 id);
void CheckForTimeouts(void);

int InitPlayerMessages(int player);
int PingCompare(const u32 *left, const u32 *right);
void LinearFilter(const u32 *source, int count, u32 *filtered);
void DiscreteDerivative(const u32 *source, int count, u32 *delta);
int CalcNewPingValue(u16 echo, unsigned player);
int FindMessageInBuffer(unsigned player, u16 previous, u8 broadcast);
int InitOOBuffer(void);
int AddMessageToBuffer(int player, u32 sender, u32 recipient, const void *message, u32 bytes);
int GetMessageFromBuffer(int player, int i, void *out);
int PlayerInSpoke(u32 id);
int NumPlayers(void);
void Network_Send(u32 id, void *data, u32 bytes);
u32 Network_QSend(u32 id, const void *data, u32 bytes);
void ProcMsgWAITCON(void);
void NetMsg_WAITCON(u32 dest);
void ProcMsgPWAIT(D6MSG_PWAIT *msg);
void NetMsg_PWAIT(void);
void ProcMsgNOWAIT(void);
void NetMsg_NOWAIT(void);
void ProcMsgNEWCON(D6MSG_NEWCON *msg);
void NetMsg_NEWCON(int index);
void ProcMsgREQCON(D6MSG_REQCON *msg);
void NetMsg_REQCON(u32 request);
void Network_TransferControl(i32 request);
void ProcMsgSEGLOAD(D6MSG_SEGLOAD *msg);
void ProcMsgSRQPARTY(D6MSG_SRQPARTY *msg);
void NetMsg_SRQPARTY(u32 dest);
void ProcMsgSRQDONE(D6MSG_SRQDONE *msg);
void NetMsg_SRQDONE(u32 dest);
void ProcMsgSRQINIT(D6MSG_SRQINIT *msg);

#include <initguid.h>
#include "dpcon.h"

const char *netmsgstr[162] = {
	"D6sys_msgzero      (0)",
	"D6sys_id           (1)",
	"D6sys_ploc         (2)",
	"D6sys_addpc        (3)",
	"D6sys_ackno        (4)",
	"D6sys_ppc          (5)",
	"D6sys_pall         (6)",
	"D6sys_delpc        (7)",
	"D6sys_dropitem     (8)",
	"D6sys_rqp          (9)",
	"D6sys_iswap       (10)",
	"D6sys_waitcon     (11)",
	"D6sys_pwait       (12)",
	"D6sys_nowait      (13)",
	"D6sys_newcon      (14)",
	"D6sys_reqcon      (15)",
	"D6sys_mdpack      (16)",
	"D6sys_pcpack      (17)",
	"D6sys_dstack      (18)",
	"D6sys_npcmsg      (19)",
	"D6sys_rlock       (20)",
	"D6sys_reply       (21)",
	"D6sys_npctlk      (22)",
	"D6sys_addkey      (23)",
	"D6sys_npcbye      (24)",
	"D6sys_npcadios    (25)",
	"D6sys_steal       (26)",
	"D6sys_stealack    (27)",
	"D6sys_defend      (28)",
	"D6sys_defendack   (29)",
	"D6sys_srqinit     (30)",
	"D6sys_srqdone     (31)",
	"D6sys_gterpack    (32)",
	"D6sys_gmonpack    (33)",
	"D6sys_combmsg     (34)",
	"D6sys_pentry      (35)",
	"D6sys_pexit       (36)",
	"D6sys_pman        (37)",
	"D6sys_tradinit    (38)",
	"D6sys_traditem    (39)",
	"D6sys_traddone    (40)",
	"D6sys_divinit     (41)",
	"D6sys_divdeli     (42)",
	"D6sys_giveitpc    (43)",
	"D6sys_divend      (44)",
	"D6sys_divpdone    (45)",
	"D6sys_divchoose   (46)",
	"D6sys_pcitem      (47)",
	"D6sys_pcinv       (48)",
	"D6sys_reqitemack  (49)",
	"D6sys_useitem     (50)",
	"D6sys_useack      (51)",
	"D6sys_spell       (52)",
	"D6sys_spellack    (53)",
	"D6sys_reqitem     (54)",
	"D6sys_delterro    (55)",
	"D6sys_fight       (56)",
	"D6sys_fightack    (57)",
	"D6sys_addparty    (58)",
	"D6sys_delparty    (59)",
	"D6sys_newitem     (60)",
	"D6sys_detachitem  (61)",
	"D6sys_monclear    (62)",
	"D6sys_newmons     (63)",
	"D6sys_awardexp    (64)",
	"D6sys_npcinv      (65)",
	"D6sys_mslattach   (66)",
	"D6sys_mslorigin   (67)",
	"D6sys_mslmove     (68)",
	"D6sys_newattach   (69)",
	"D6sys_objanim     (70)",
	"D6sys_monxlate    (71)",
	"D6sys_movent      (72)",
	"D6sys_hitsw       (73)",
	"D6sys_hitswack    (74)",
	"D6sys_xpolys      (75)",
	"D6sys_gentpack    (76)",
	"D6sys_textmsg     (77)",
	"D6sys_switchpack  (78)",
	"D6sys_sfx         (79)",
	"D6sys_efx         (80)",
	"D6sys_inspect     (81)",
	"D6sys_inspectack  (82)",
	"D6sys_mount       (83)",
	"D6sys_mountack    (84)",
	"D6sys_domount     (85)",
	"D6sys_pcaop       (86)",
	"D6sys_pushpack    (87)",
	"D6sys_srqparty    (88)",
	"D6sys_segload     (89)",
	"D6sys_talent      (90)",
	"D6sys_zeroinvitem (91)",
	"D6sys_review      (92)",
	"D6sys_pcupdate    (93)",
	"D6sys_hpmax       (94)",
	"D6sys_addoext     (95)",
	"D6sys_deloext     (96)",
	"D6sys_goxtpack    (97)",
	"D6sys_pctalk      (98)",
	"D6sys_latchprop   (99)",
	"sys_latchpropack (100)",
	"sys_pclatch      (101)",
	"sys_objtwid      (102)",
	"sys_monfade      (103)",
	"sys_pcorders     (104)",
	"sys_giveitem     (105)",
	"sys_giveack      (106)",
	"sys_pcgold       (107)",
	"sys_mountpack    (108)",
	"sys_takeitpc     (109)",
	"sys_invcharges   (110)",
	"sys_eqitem       (111)",
	"sys_orderops     (112)",
	"sys_polymorph    (113)",
	"sys_gameinfo\t  (114)",
	"sys_npcmdr       (115)",
	"sys_npckillmsgq  (116)",
	"sys_npcregs      (117)",
	"sys_chatmsg      (118)",
	"sys_polymons     (119)",
	"sys_i2item       (120)",
	"sys_swapweap     (121)",
	"sys_damitem      (122)",
	"sys_start_town   (123)",
	"sys_pkills       (124)",
	"sys_player_ready (125)",
	"sys_all_players_r(126)",
	"sys_monster_diff (127)",
	"sys_enc_freq     (128)",
	"sys_leave_pregame(129)",
	"sys_pregame_msg  (130)",
	"sys_reqallgameopt(131)",
	"sys_pcgamereg    (132)",
	"sys_pcqflag      (133)",
	"sys_torchlight   (134)",
	"sys_affli        (135)",
	"sys_vbite        (136)",
	"sys_hide         (137)",
	"sys_specop       (138)",
	"sys_disarmtrap   (139)",
	"sys_disarmtrapack(140)",
	"sys_pcdata       (141)",
	"sys_monvanrem    (142)",
	"sys_reqswapweap  (143)",
	"sys_requiver     (144)",
	"sys_equipquiver  (145)",
	"sys_npctrade     (146)",
	"sys_npcbuysell   (147)",
	"sys_npcbuyack    (148)",
	"sys_smash        (149)",
	"sys_smashack     (150)",
	"sys_newprop\t  (151)",
	"sys_fountain     (152)",
	"sys_fountainack  (153)",
	"sys_polycet      (154)",
	"sys_chestspell   (155)",
	"sys_chestspellack(156)",
	"sys_monswapweap  (157)",
	"sys_chestuse     (158)",
	"sys_chestuseack  (159)",
	"sys_spiriteye    (160)",
	"sys_newmissile   (161)",
};

u16 gLocalBroadcastCounter;
u16 gLocalGuarenteedBroadcastCounter;

MessageInfo gOO_Message_Buffer_Info[MAX_PLAYERS][MAX_OOMESSAGES];

int gGENTPackIdx;
SendBuffer gSysSendBuffer;
SendBuffer gSysMsgBuffer;
i32 remFlag;
int gPUSHPackIdx;
u32 gAveragePingCriticalPoint;
u16 gLocalGuarenteedCounter[MAX_PLAYERS];
i32 remidx;
u16 gRemoteStreamCounter[MAX_PLAYERS];
int gSWITCHPackIdx;

u8 sendFlag[MAX_PLAYERS];
D6MSG_PCAOP D6msg_PCAOP;

LPDIRECTPLAY4A gDP = NULL;
LPDIRECTPLAYLOBBY2A gDPLobby = NULL;
i32 gSessionCount = 0;
i32 gDPDriverCount = 0;
void *gMsgBuffer = gSysMsgBuffer.payload;
void *gSendBuffer = gSysSendBuffer.payload;

int InitPlayerMessages(int player)
{
	int i;

	if (player >= MAX_PLAYERS) {
		D6Debug("invalid player id", 1);
		return -1;
	}
	gLastPCAOP[player] = -1;
	gAveragePing[player][0] = 0;
	gLastPingCount[player] = 0;
	gAveragePing[player][1] = 0;
	gLocalGuarenteedCounter[player] = 0;
	gRemoteGuarenteedCounter[player][0] = 0;
	gRemoteStreamCounter[player] = 0;
	gRemoteGuarenteedCounter[player][1] = 0;
	for (i = 0; i < MAX_OOMESSAGES; i++) {
		gOO_Message_Buffer[player][i] = NULL;
		gOO_Message_Buffer_Info[player][i].sender = 0;
		gOO_Message_Buffer_Info[player][i].recipient = 0;
		gOO_Message_Buffer_Info[player][i].bytes = 0;
	}
	gPCAOPDeltaMove[player][0] = 0;
	gPCAOPDeltaMove[player][1] = 0;
	gPCAOPDeltaMove[player][2] = 0;
	return 0;
}

int PingCompare(const u32 *left, const u32 *right)
{
	if (!*left && *right)
		return 1;
	if (!*right && *left)
		return 0;
	if (*left > *right)
		return 1;
	if (*left < *right)
		return -1;
	return 0;
}

void LinearFilter(const u32 *source, int count, u32 *filtered)
{
	int i;

	for (i = 0; i < count - 1; i++) {
		filtered[i + 1] = source[i] + source[i + 1] +
		    source[i + 1] + source[i + 2];
		filtered[i + 1] >>= 2;
	}
	if (count > 2) {
		filtered[0] = filtered[1];
		filtered[count - 1] = filtered[count - 2];
	}
}

void DiscreteDerivative(const u32 *source, int count, u32 *delta)
{
	int i;

	for (i = 0; i < count - 1; i++)
		delta[i] = source[i + 1] - source[i];
	delta[count - 1] = 0;
}

int CalcNewPingValue(u16 echo, unsigned player)
{
	int sample, i, split, count = 0;
	u32 filtered[MAX_PINGTIMES], sorted[MAX_PINGTIMES], changes[MAX_PINGTIMES], elapsed, offset;
	u32 largest = 0;

	if (player >= MAX_PLAYERS) {
		D6Debug("Invalid Player Idx!", 1);
		return -2;
	}
	echo &= NETSEQ_MASK;
	offset = gLocalStreamCounter - echo;
	if (offset >= MAX_PINGSENT || !gPingSentTimeStack[offset])
		return -1;
	elapsed = MMClockTicks() - gPingSentTimeStack[offset];
	for (i = MAX_PINGTIMES - 1; i > 0; i--)
		gPingTimes[i] = gPingTimes[i - 1];
	gPingTimes[0] = elapsed;
	for (i = 0; i < MAX_PINGTIMES; i++)
		if (gPingTimes[i])
			count++;
	if (count < MIN_PINGTIMES)
		return -4;
	memcpy(sorted, gPingTimes, sizeof(sorted));
	qsort(sorted, MAX_PINGTIMES, sizeof(sorted[0]), (int (*)(const void *, const void *))PingCompare);
	LinearFilter(sorted, count, filtered);
	DiscreteDerivative(filtered, count, sorted);
	LinearFilter(sorted, count, changes);
	for (sample = 0; sample < count - 1; sample++) {
		if (changes[sample] > largest) {
			largest = changes[sample];
			split = sample;
		}
	}
	gAveragePingCriticalPoint = split;
	gAveragePing[player][0] = filtered[split / 2];
	gAveragePing[player][1] = filtered[split + (count - split) / 2];
	return 0;
}

int FindMessageInBuffer(unsigned player, u16 previous, u8 broadcast)
{
	u16 sequence;
	int i = 0;
	int broadcastFlag;

	if (player >= MAX_PLAYERS) {
		D6Debug("Invalid Player Idx: FindMessageInBuffer", 1);
		return -1;
	}
	while (i < MAX_OOMESSAGES) {
		if (gOO_Message_Buffer[player][i]) {
			sequence = gOO_Message_Buffer[player][i]->sequence;
			broadcastFlag = (sequence & NETSEQ_BROADCAST) >> 14;
			if (broadcastFlag == broadcast) {
				sequence &= NETSEQ_MASK;
				if (sequence == previous + 1)
					break;
			}
		}
		i++;
	}
	return i;
}

int InitOOBuffer(void)
{
	int i, j;

	for (i = 0; i < MAX_PLAYERS; i++) {
		for (j = 0; j < MAX_OOMESSAGES; j++) {
			gOO_Message_Buffer[i][j] = NULL;
			gOO_Message_Buffer_Info[i][j].bytes = 0;
			gOO_Message_Buffer_Info[i][j].sender = 0;
			gOO_Message_Buffer_Info[i][j].recipient = 0;
		}
		InitPlayerMessages(i);
		gLastPCAOP[i] = -1;
		gLastPingCount[i] = 0;
		gAveragePing[i][0] = 0;
		gAveragePingCriticalPoint = 0;
		gAveragePing[i][1] = 0;
		gRemoteGuarenteedCounter[i][0] = 0;
		gLocalGuarenteedCounter[i] = 0;
		gRemoteGuarenteedCounter[i][1] = 0;
		gRemoteStreamCounter[i] = 0;
	}
	for (j = 0; j < MAX_PINGSENT; j++)
		gPingSentTimeStack[j] = 0;
	for (j = 0; j < MAX_PINGTIMES; j++)
		gPingTimes[j] = 0;
	gLocalGuarenteedBroadcastCounter = 0;
	gLocalStreamCounter = 0;
	gLocalBroadcastCounter = 0;
	return 0;
}

int AddMessageToBuffer(int player, u32 sender, u32 recipient,
	const void *message, u32 bytes)
{
	int i = 0;

	if (player >= MAX_PLAYERS) {
		D6Debug("Invalid Player Idx: AddMessageToBuffer", 1);
		return -1;
	}
	while (gOO_Message_Buffer[player][i] && i < MAX_OOMESSAGES)
		i++;
	if (i >= MAX_OOMESSAGES) {
		D6Debug("Invalid Idx: AddMessageToBuffer", 1);
		return -1;
	}
	gOO_Message_Buffer[player][i] = malloc(bytes);
	memcpy(gOO_Message_Buffer[player][i], message, bytes);
	gOO_Message_Buffer_Info[player][i].bytes = bytes;
	gOO_Message_Buffer_Info[player][i].sender = sender;
	gOO_Message_Buffer_Info[player][i].recipient = recipient;
	return 0;
}

int GetMessageFromBuffer(int player, int i, void *out)
{
	if (player >= MAX_PLAYERS) {
		D6Debug("Invalid Player Idx: AddMessageToBuffer", 1);
	} else if (i >= MAX_OOMESSAGES) {
		D6Debug("Invalid Idx: GetMessage", 1);
		return -1;
	} else if (gOO_Message_Buffer[player][i]) {
		memcpy(out, gOO_Message_Buffer[player][i],
		    gOO_Message_Buffer_Info[player][i].bytes);
		free(gOO_Message_Buffer[player][i]);
		gOO_Message_Buffer_Info[player][i].bytes = 0;
		gOO_Message_Buffer_Info[player][i].sender = 0;
		gOO_Message_Buffer[player][i] = NULL;
		gOO_Message_Buffer_Info[player][i].recipient = 0;
		return 0;
	}
	return -1;
}

int PlayerInSpoke(u32 id)
{
	int i = PlayerIndex(id);

	return i == -1 || gPlayerLoc[i] != PLOC_SPOKE ? 0 : 1;
}

int NumPlayers(void)
{
	int count, i;

	for (count = 0, i = 0; i < MAX_PLAYERS; i++)
		if (gPlayerIds[i])
			count++;
	return count;
}

void Network_Send(u32 id, void *data, u32 bytes)
{
	u16 sequence;
	int player, broadcast;
	SendBuffer *buffer;
	D6MSG_GENERIC *msg = data;

	if (!gDP)
		return;
	if (data != gSendBuffer)
		memcpy(gSendBuffer, data, bytes);
	if (msg->type != D6sys_gameinfo) {
		if (!id)
			broadcast = 1;
		else {
			player = PlayerIndex(id);
			broadcast = 0;
		}
		if (broadcast)
			sequence = gLocalBroadcastCounter;
		else
			sequence = gLocalGuarenteedCounter[player];
		if (((D6MSG_GENERIC *)data)->type != D6sys_id)
			sequence++;
		if (sequence >= MAX_NETSEQ)
			sequence = 1;
		if (broadcast)
			gLocalBroadcastCounter = sequence;
		else
			gLocalGuarenteedCounter[player] = sequence;
	} else {
		sequence = 0;
		broadcast = 0;
	}
	buffer = &gSysSendBuffer;
	bytes += offsetof(SendBuffer, payload);
	gSysSendBuffer.sequence = sequence | NETSEQ_GUARANTEED;
	if (broadcast)
		gSysSendBuffer.sequence |= NETSEQ_BROADCAST;
	gSysSendBuffer.echo = 0;
	gDP->lpVtbl->Send(gDP, gLocalPlayer, id, DPSEND_GUARANTEED, buffer, bytes);
}

u32 Network_QSend(u32 id, const void *data, u32 bytes)
{
	int i;

	if (!gDP)
		return id;
	memcpy(gSendBuffer, data, bytes);
	gSysSendBuffer.sequence = gLocalStreamCounter++;
	if (gLocalStreamCounter >= MAX_NETSEQ)
		gLocalStreamCounter = 0;
	if (gController) {
		gSysSendBuffer.echo = 0;
		for (i = MAX_PINGSENT - 2; i >= 0; i--)
			gPingSentTimeStack[i + 1] = gPingSentTimeStack[i];
		gPingSentTimeStack[0] = MMClockTicks();
	} else
		gSysSendBuffer.echo = gLastPingCount[controllerIDidx];
	if (!id)
		gSysSendBuffer.sequence |= NETSEQ_BROADCAST;
	return gDP->lpVtbl->Send(gDP, gLocalPlayer, id, DPSEND_NONGUARANTEED, &gSysSendBuffer,
	    bytes + offsetof(SendBuffer, payload));
}

void ProcMsgWAITCON(void)
{
	gWaitNetController = 1;
	NetMsg_PWAIT();
}

void NetMsg_WAITCON(u32 dest)
{
	D6MSG_WAITCON *msg;
	long i;

	msg = gSendBuffer;
	msg->type = D6sys_waitcon;
	for (i = 0; i < MAX_PLAYERS; i++)
		gPlayerWaitFlag[i] = 0;
	gPlayerWaitFlag[PlayerIndex(gLocalPlayer)] = 1;
	Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgPWAIT(D6MSG_PWAIT *msg)
{
	int i = PlayerIndex(msg->id);

	if (i == -1)
		D6Debug("DEEP6: PWAIT PlayerIndex == -1", 1);
	else
		gPlayerWaitFlag[i] = 1;
}

void NetMsg_PWAIT(void)
{
	D6MSG_PWAIT *msg = gSendBuffer;

	msg->id = gLocalPlayer;
	msg->type = D6sys_pwait;
	Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgNOWAIT(void)
{
	gWaitNetController = 0;
}

void NetMsg_NOWAIT(void)
{
	D6MSG_NOWAIT *msg = gSendBuffer;

	msg->type = D6sys_nowait;
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
	gWaitNetController = 0;
}

void ProcMsgNEWCON(D6MSG_NEWCON *msg)
{
	int index = msg->index;

	controllerIDidx = index;
	if (gPlayerIds[index] == gLocalPlayer) {
		gController = 1;
		NetMsg_NOWAIT();
	} else
		gController = 0;
}

void NetMsg_NEWCON(int index)
{
	D6MSG_NEWCON *msg = gSendBuffer;

	msg->type = D6sys_newcon;
	msg->index = index;
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
	controllerIDidx = index;
	gController = 0;
}

void ProcMsgREQCON(D6MSG_REQCON *msg)
{
	u32 request;

	if (gController) {
		request = msg->request;
		if (!request && gPlayerLoc[controllerIDidx] != PLOC_SPOKE)
			Network_TransferControl(-msg->id);
	}
}

void NetMsg_REQCON(u32 request)
{
	D6MSG_REQCON *msg;

	if (gController)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_reqcon;
	msg->id = gLocalPlayer;
	msg->request = request;
	Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void Network_TransferControl(i32 request)
{
	int ready, i;
	u32 dest;

	if (!gController)
		return;
	gWaitConFlag = 1;
	NetMsg_WAITCON(0);
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		ready = 1;
		for (i = 0; i < MAX_PLAYERS; i++)
			if (gPlayerIds[i] && !gPlayerWaitFlag[i])
				ready = 0;
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!ready);
	gWaitConFlag = 0;
	if (request < 0) {
		dest = abs(request);
		i = dest == gLocalPlayer ? MAX_PLAYERS : PlayerIndex(dest);
	} else {
		switch (request) {
		case 1:
			for (i = 0; i < MAX_PLAYERS; i++) {
				if (gPlayerIds[i] && gPlayerIds[i] != gLocalPlayer && gPlayerLoc[i] == PLOC_SPOKE)
					break;
			}
			break;
		case 0:
		default:
			for (i = 0; i < MAX_PLAYERS; i++) {
				if (gPlayerIds[i] && gPlayerIds[i] != gLocalPlayer)
					break;
			}
			break;
		}
	}
	if (i == MAX_PLAYERS)
		NetMsg_NOWAIT();
	else {
		gWaitNetController = 1;
		NetMsg_NEWCON(i);
		CheckW95Msg();
		gNewInfoReady = 1;
	}
}

void ProcMsgSEGLOAD(D6MSG_SEGLOAD *msg)
{
	int i;

	if (gController) {
		i = PlayerIndex(msg->id);
		if (i == -1)
			D6Debug("DEEP6: SEGLOAD PlayerIndex == -1", 1);
		else
			SegHoldStatus[i] = msg->status;
	} else {
		i = PlayerIndex(gLocalPlayer);
		if (i == -1)
			D6Debug("DEEP6: SEGLOAD PlayerIndex == -1", 1);
		else
			SegHoldStatus[i] = msg->status;
		switch (msg->status) {
		case SEGHOLD_NONE:
			break;
		case SEGHOLD_HOLD:
			NetMsg_SEGLOAD(SEGHOLD_HOLD, 0);
			break;
		case SEGHOLD_LOAD:
			gSegLoadSeg = msg->segment;
			break;
		case SEGHOLD_DONE:
			break;
		}
	}
}

void NetMsg_SEGLOAD(int status, int segment)
{
	int i;
	u32 dest;
	D6MSG_SEGLOAD *msg;

	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_segload;
	msg->id = gLocalPlayer;
	msg->status = status;
	msg->segment = segment;
	if (gController)
		dest = 0;
	else {
		dest = gPlayerIds[controllerIDidx];
		i = PlayerIndex(gLocalPlayer);
		if (i == -1)
			D6Debug("DEEP6: NetMsg_SEGLOAD PlayerIndex == -1", 1);
		else
			SegHoldStatus[i] = status;
	}
	Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgSRQPARTY(D6MSG_SRQPARTY *msg)
{
	int i, index;

	for (i = 0; i < gPartyN; i++) {
		index = gPartyI[i];
		if (!msg->active[index])
			continue;
		if (!gMonster[index].active) {
			PCMonsterEntry(index);
			RemOList(gMonster[index].object, gMonster[index].position);
		} else
			SetPCCostume(index, index + MAX_MONMODEL);
		VectorCopy(msg->members[index].position, gMonster[index].position);
		gMonster[index].rotation[1] = msg->members[index].rotation[1];
		PCCamRotation[index][0] = msg->members[index].rotation[0];
		PCCamRotation[index][2] = msg->members[index].rotation[2];
		Monster_UpdateMatrix(&gMonster[index]);
		AddOList(gMonster[index].object, gMonster[index].position);
		GraphObj_CalcCollBase(gMonster[index].object, gMonster[index].position);
		gMonster[index].flags = msg->members[index].flags;
		gMonster[index].mount = msg->members[index].mount;
		gMonster[index].mountSlot = msg->members[index].mountSlot;
		gMonster[index].motion = msg->members[index].motion;
		gMonster[index].object->velocity = msg->members[index].velocity;
		gMonster[index].object->physFlags = msg->members[index].physFlags;
	}
	PCEntry_QuestInit();
}

void NetMsg_SRQPARTY(u32 dest)
{
	long i;
	int index;
	D6MSG_SRQPARTY *msg;

	if (!gController)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_srqparty;
	for (i = 0; i < MAX_PC; i++)
		msg->active[i] = 0;
	for (i = 0; i < gPartyN; i++) {
		index = gPartyI[i];
		if (!gMonster[index].active)
			continue;
		msg->active[index] = 1;
		VectorCopy(gMonster[index].position, msg->members[index].position);
		msg->members[index].rotation[1] = gMonster[index].rotation[1];
		msg->members[index].rotation[0] = PCCamRotation[index][0];
		msg->members[index].rotation[2] = PCCamRotation[index][2];
		msg->members[index].flags = gMonster[index].flags;
		msg->members[index].mount = gMonster[index].mount;
		msg->members[index].mountSlot = gMonster[index].mountSlot;
		msg->members[index].motion = gMonster[index].motion;
		msg->members[index].velocity = gMonster[index].object->velocity;
		msg->members[index].physFlags = gMonster[index].object->physFlags;
	}
	Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgSRQDONE(D6MSG_SRQDONE *msg)
{
	int i;

	gTerrObjN = msg->terrObjN;
	gCreaturesN = msg->creaturesN;
	UserPhaseClock = msg->phaseClock;
	gWorldClock = msg->worldClock;
	numActiveNpc = msg->numActiveNpc;
	UserPhaseMult = (double)UserPhaseClock * UserPhaseClock;
	memcpy(ActiveNpc, msg->activeNpc, sizeof(ActiveNpc));
	i = PlayerIndex(gLocalPlayer);
	if (i == -1)
		D6Debug("DEEP6: SRQDONE PlayerIndex == -1", 1);
	else
		gPlayerLoc[i] = PLOC_SPOKE;
	gSRQInit = 1;
}

void NetMsg_SRQDONE(u32 dest)
{
	D6MSG_SRQDONE *msg = gSendBuffer;

	msg->terrObjN = gTerrObjN;
	msg->creaturesN = gCreaturesN;
	msg->phaseClock = UserPhaseClock;
	msg->worldClock = gWorldClock;
	msg->numActiveNpc = numActiveNpc;
	msg->type = D6sys_srqdone;
	memcpy(msg->activeNpc, ActiveNpc, sizeof(ActiveNpc));
	Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgSRQINIT(D6MSG_SRQINIT *msg)
{
	D6MSG_SRQDONE *reply;
	u32 dest;
	int i;

	if (!gMultiPlayer || !gController)
		return;
	dest = msg->id;
	for (i = gFirstTerrObject; i < gTerrObjN; i++)
		NetMsg_ADDGTERPACK(dest, i);
	NetMsg_FLUSHGTERPACK(dest);
	for (i = gFirstTerrObject; i < gTerrObjN; i++)
		if (gTerrObjExt[i])
			NetMsg_ADDGOXTPACK(dest, i);
	NetMsg_FLUSHGOXTPACK(dest);
	for (i = MAX_PLAYERS; i < gCreaturesN; i++)
		NetMsg_ADDGMONPACK(dest, i);
	NetMsg_FLUSHGMONPACK(dest);
	NetMsg_SENDMOUNTPACK(dest);
	NetMsg_SRQPARTY(dest);
	SendBSPEntityData(dest);
	SendSWITCHData(dest);
	reply = gSendBuffer;
	reply->type = D6sys_srqdone;
	reply->terrObjN = gTerrObjN;
	reply->creaturesN = gCreaturesN;
	reply->phaseClock = UserPhaseClock;
	reply->worldClock = gWorldClock;
	reply->numActiveNpc = numActiveNpc;
	memcpy(reply->activeNpc, ActiveNpc, sizeof(ActiveNpc));
	Network_Send(dest, reply, sizeof(*reply));
}

void NetMsg_SRQINIT(void)
{
	D6MSG_SRQINIT *msg;

	if (!gMultiPlayer || gController)
		D6Err("DEEP6: Error - Controller Sending SRQINIT Request!");
	msg = gSendBuffer;
	msg->id = gLocalPlayer;
	msg->type = D6sys_srqinit;
	Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void NetMsg_SENDSWITCHPACK(u32 dest, int count)
{
	D6msg_SWITCHPACK.count = count;
	D6msg_SWITCHPACK.type = D6sys_switchpack;
	Network_Send(dest, &D6msg_SWITCHPACK, offsetof(D6MSG_SWITCHPACK, records) + count * sizeof(NetSwitch));
}

void NetMsg_ADDSWITCHPACK(u32 dest, int object, i16 changed, i16 frame,
	const u8 *hidden)
{
	NetSwitch *record;
	int i;

	if (gSWITCHPackIdx == MAX_SWITCHPACK) {
		NetMsg_SENDSWITCHPACK(dest, gSWITCHPackIdx);
		gSWITCHPackIdx = 0;
	}
	record = &D6msg_SWITCHPACK.records[gSWITCHPackIdx];
	record->object = object;
	record->changed = changed;
	record->frame = frame;
	for (i = 0; i < NUM_SWITCHGROUPS; i++)
		record->hidden[i] = hidden[i];
	gSWITCHPackIdx++;
}

void NetMsg_FLUSHSWITCHPACK(u32 dest)
{
	if (gSWITCHPackIdx > 0)
		NetMsg_SENDSWITCHPACK(dest, gSWITCHPackIdx);
	gSWITCHPackIdx = 0;
}

void ProcMsgSWITCHPACK(D6MSG_SWITCHPACK *msg)
{
	NetSwitch *record;
	int i, j, object;
	i16 frame, changed;

	for (i = 0; i < msg->count; i++) {
		record = &msg->records[i];
		object = record->object;
		changed = record->changed;
		frame = record->frame;
		if (!gTerrObj[object]) {
			D6Debug("DEEP6: SWITCHPACK gTerrObj[] == NULL", 1);
			continue;
		}
		if (changed)
			for (j = 1; j < NUM_SWITCHGROUPS; j++)
				if (record->hidden[j])
					GraphObj_HidePolys(gTerrObj[object], j, 1);
		gTerrObj[object]->frame = frame;
	}
}

void NetMsg_SENDGENTPACK(u32 dest, int count)
{
	D6msg_GENTPACK.count = count;
	D6msg_GENTPACK.type = D6sys_gentpack;
	Network_Send(dest, &D6msg_GENTPACK, offsetof(D6MSG_GENTPACK, records) + count * sizeof(NetEntity));
}

void NetMsg_ADDGENTPACK(u32 dest, int bsp, int entity, float position,
	int nav, int navFlag)
{
	NetEntity *record;

	if (gGENTPackIdx == MAX_GENTPACK) {
		NetMsg_SENDGENTPACK(dest, gGENTPackIdx);
		gGENTPackIdx = 0;
	}
	record = &D6msg_GENTPACK.records[gGENTPackIdx];
	record->bsp = bsp;
	record->entity = entity;
	record->position = position;
	record->nav = nav;
	gGENTPackIdx++;
	record->navFlag = navFlag;
}

void NetMsg_FLUSHGENTPACK(u32 dest)
{
	if (gGENTPackIdx > 0)
		NetMsg_SENDGENTPACK(dest, gGENTPackIdx);
	gGENTPackIdx = 0;
}

void ProcMsgGENTPACK(D6MSG_GENTPACK *msg)
{
	NetEntity *record;
	int i, bsp, nav, navFlag, entity;
	float position, out;

	for (i = 0; i < msg->count; i++) {
		record = &msg->records[i];
		bsp = record->bsp;
		entity = record->entity;
		position = record->position;
		nav = record->nav;
		navFlag = record->navFlag;
		MoveEntity(bspListBSP[bsp], entity, position,
		    1, 3, &out);
		if (nav > 0) {
			switch (navFlag) {
			case 0:
				bspListBSP[bsp]->navpnts[nav].flags &= ~1;
				break;
			case 1:
				bspListBSP[bsp]->navpnts[nav].flags |= 1;
				break;
			}
		}
	}
}

void NetMsg_SENDGTERPACK(u32 dest, int count)
{
	D6msg_GTERPACK.count = count;
	D6msg_GTERPACK.type = D6sys_gterpack;
	Network_Send(dest, &D6msg_GTERPACK, offsetof(D6MSG_GTERPACK, records) + count * sizeof(NetTerrObj));
}

void NetMsg_ADDGTERPACK(u32 dest, int object)
{
	NetTerrObj *record;
	int hidden;

	if (gGTERPackIdx == MAX_GTERPACK) {
		NetMsg_SENDGTERPACK(dest, gGTERPackIdx);
		gGTERPackIdx = 0;
	}
	record = &D6msg_GTERPACK.records[gGTERPackIdx];
	record->skip = 0;
	record->object = object;
	record->kind = 0;
	if (gTerrObj[object]) {
		record->id = gTerrObjData[object];
		hidden = 0;
		if (gTerrObj[object]->objID & OBJID_ITEM)
			record->kind = 'I';
		else if (gTerrObj[object]->objID & OBJID_PROP) {
			record->kind = 'P';
			if ((Prop[gTerrObjData[object]]->flags & PROPF_CHEST) &&
			    !gTerrObj[object]->visibility[1])
				hidden = 1;
		}
		VectorCopy(gTerrObj[object]->position, record->position);
		VectorCopy(gTerrObj[object]->rotation, record->rotation);
		record->visible = gTerrObj[object]->visible;
		record->frame = gTerrObj[object]->frame;
		record->hidden = hidden;
	}
	gGTERPackIdx++;
}

void NetMsg_FLUSHGTERPACK(u32 dest)
{
	if (gGTERPackIdx > 0)
		NetMsg_SENDGTERPACK(dest, gGTERPackIdx);
	gGTERPackIdx = 0;
}

void ProcMsgGTERPACK(D6MSG_GTERPACK *msg)
{
	NetTerrObj *record;
	u8 skip;
	int i, slot;
	vec3_t base;

	for (i = 0; i < msg->count; i++) {
		record = &msg->records[i];
		slot = record->object;
		skip = record->skip;
		if (skip)
			continue;
		if (gTerrObj[slot]) {
			D6Debug("DEEP6: Oops! GTERPACK contains already created objects!", 1);
			continue;
		}
		gTerrObjExt[slot] = NULL;
		gTerrObjData[slot] = 0;
		switch (record->kind) {
		case 'I':
			LoadItemObject(slot, record->id, record->position, record->rotation, 0);
			gTerrObj[slot]->visible = record->visible;
			break;
		case 'P':
			if (LoadPropObject(slot, record->id, record->position, record->rotation, 0)) {
				VectorCopy(record->position, base);
				sprintf(zStr, "DEEP6: LoadPropObj() ERR NDX=%d BASE=%5.2f %5.2f %5.2f",
				    slot, base[0], base[1], base[2]);
				D6Err(zStr);
			}
			gTerrObj[slot]->visible = record->visible;
			if (record->id == PROP_MYSTICFIRE && !gTerrObj[slot]->visible && gTerrObj[slot]->emitter != -1)
				PropEFX_ActivateEmitter(gTerrObj[slot]->emitter, 0);
			gTerrObj[slot]->frame = record->frame;
			if (record->hidden)
				GraphObj_HidePolys(gTerrObj[slot], 1, 0);
		}
	}
}

void NetMsg_SENDGOXTPACK(u32 dest, int count)
{
	D6msg_GOXTPACK.count = count;
	D6msg_GOXTPACK.type = D6sys_goxtpack;
	Network_Send(dest, &D6msg_GOXTPACK, offsetof(D6MSG_GOXTPACK, records) + count * sizeof(NetObjExt));
}

void NetMsg_ADDGOXTPACK(u32 dest, int index)
{
	NetObjExt *record;

	if (gGOXTPackIdx == MAX_GOXTPACK) {
		NetMsg_SENDGOXTPACK(dest, gGOXTPackIdx);
		gGOXTPackIdx = 0;
	}
	record = &D6msg_GOXTPACK.records[gGOXTPackIdx];
	record->object = index;
	memcpy(&record->extension, gTerrObjExt[index], sizeof(ObjExt));
	gGOXTPackIdx++;
}

void NetMsg_FLUSHGOXTPACK(u32 dest)
{
	if (gGOXTPackIdx > 0)
		NetMsg_SENDGOXTPACK(dest, gGOXTPackIdx);
	gGOXTPackIdx = 0;
}

void ProcMsgGOXTPACK(D6MSG_GOXTPACK *msg)
{
	NetObjExt *record;
	int index, i;

	for (i = 0; i < msg->count; i++) {
		record = &msg->records[i];
		index = record->object;
		gTerrObjExt[index] = ObjExt_Create(index, record->extension.type);
		memcpy(gTerrObjExt[index], &record->extension, sizeof(ObjExt));
	}
}

void ProcMsgSENDMOUNTPACK(D6MSG_MOUNTPACK *msg)
{
	int i;

	for (i = 0; i < MAX_PCMOUNT; i++)
		memcpy(&gPCMount[i], &msg->mounts[i], sizeof(PCMount));
}

void NetMsg_SENDMOUNTPACK(u32 dest)
{
	D6MSG_MOUNTPACK *msg = gSendBuffer;
	int i;

	msg->type = D6sys_mountpack;
	for (i = 0; i < MAX_PCMOUNT; i++)
		memcpy(&msg->mounts[i], &gPCMount[i], sizeof(PCMount));
	Network_Send(dest, msg, sizeof(*msg));
}

void NetMsg_SENDGMONPACK(u32 dest, int count)
{
	D6msg_GMONPACK.creaturesN = gCreaturesN;
	D6msg_GMONPACK.count = count;
	D6msg_GMONPACK.type = D6sys_gmonpack;
	Network_Send(dest, &D6msg_GMONPACK, offsetof(D6MSG_GMONPACK, records) + count * sizeof(NetMonster));
}

void NetMsg_ADDGMONPACK(u32 dest, int index)
{
	NetMonster *record;
	int i, n;
	GraphObj *graph, *part;

	if (gGMONPackIdx == MAX_GMONPACK) {
		NetMsg_SENDGMONPACK(dest, gGMONPackIdx);
		gGMONPackIdx = 0;
	}
	record = &D6msg_GMONPACK.records[gGMONPackIdx];
	record->index = index;
	record->monsterId = 0;
	if (gMonster[index].active) {
		record->monsterId = gMonster[index].monsterId;
		record->flags = gMonster[index].flags;
		record->visible = gMonster[index].object->visible;
		record->shadow = gMonster[index].object->shadow;
		memset(record->attachments, 0, sizeof(record->attachments));
		graph = gMonster[index].object;
		for (i = 0, n = 0; i < graph->model->nAttachments; i++) {
			part = graph->attachments[i];
			if (part)
				record->attachments[n++] = part->objID & OBJID_INDEX;
		}
		memcpy(record->equipment, gMonster[index].equipment, sizeof(record->equipment));
		record->quiver = gMonster[index].quiver;
		if (gMonster[index].npc) {
			record->gold = gMonster[index].npc->gold;
			for (i = 0; i < MAX_NPCITEM; i++) {
				record->inventory[i] = gMonster[index].npc->inventory[i];
				record->itemValues[i] = gMonster[index].npc->itemValues[i];
			}
			for (i = 0; i < numActiveNpc; i++)
				if (ActiveNpc[i] == index)
					record->activeNpc = i;
			record->npcState = gMonster[index].npc->npcState;
			record->enemy = gMonster[index].npc->enemy;
			record->tradeFlag = gMonster[index].npc->tradeFlag;
		} else {
			for (i = 0; i < MAX_MONITEM; i++)
				record->inventory[i] = gMonster[index].inventory[i];
			record->activeNpc = -1;
		}
		VectorCopy(gMonster[index].goal, record->goal);
		VectorCopy(gMonster[index].position, record->position);
		VectorCopy(gMonster[index].rotation, record->rotation);
		record->unk_01E0 = gMonster[index].unk_0294;
		VectorCopy(gMonster[index].offset, record->offset);
		record->mount = gMonster[index].mount;
		record->mountSlot = gMonster[index].mountSlot;
		record->motion = gMonster[index].motion;
		record->velocity = gMonster[index].object->velocity;
		record->physFlags = gMonster[index].object->physFlags;
		LoadManToNetMan(&record->man, index);
	}
	gGMONPackIdx++;
}

void NetMsg_FLUSHGMONPACK(u32 dest)
{
	if (gGMONPackIdx > 0)
		NetMsg_SENDGMONPACK(dest, gGMONPackIdx);
	gGMONPackIdx = 0;
}

void ProcMsgGMONPACK(D6MSG_GMONPACK *msg)
{
	int i, total, index;
	long part;
	NetMonster *record;

	total = msg->creaturesN;
	for (i = 0; i < msg->count; i++) {
		record = &msg->records[i];
		index = record->index;
		memset(&gMonster[index], 0, sizeof(gMonster[index]));
		gMonster[index].object = NULL;
		gMonster[index].active = 0;
		if (record->monsterId <= 0)
			continue;
		gMonster[index].definition = MonRec_Load(record->monsterId);
		gMonster[index].form = record->man.form;
		LoadMonsterGFX(index, MyMONModel(index));
		InitMONSToMonster(index, record->position, record->rotation, record->monsterId);
		for (part = 0; part < MAX_MONITEM; part++)
			gMonster[index].inventory[part] = record->inventory[part];
		SetMonEquipment(index, record->attachments);
		memcpy(gMonster[index].equipment, record->equipment, sizeof(gMonster[index].equipment));
		gMonster[index].quiver = record->quiver;
		if (gMonster[index].npcId)
			NpcInitNPC(index, record->activeNpc);
		gMonster[index].flags = record->flags;
		VectorCopy(record->goal, gMonster[index].goal);
		LoadNetManToMan(index, &record->man);
		gMonster[index].mount = record->mount;
		gMonster[index].mountSlot = record->mountSlot;
		gMonster[index].motion = record->motion;
		gMonster[index].object->velocity = record->velocity;
		gMonster[index].object->physFlags = record->physFlags;
		gMonster[index].object->visible = record->visible;
		gMonster[index].unk_0294 = record->unk_01E0;
		VectorCopy(record->offset, gMonster[index].offset);
		if (!(gMonster[index].flags & MONF_VANISHED)) {
			AddOList(gMonster[index].object, gMonster[index].position);
			GraphObj_CalcCollBase(gMonster[index].object, gMonster[index].position);
		}
		GraphObj_SetTL(gMonster[index].object, gMonster[index].fadeLevel);
		if (gMonster[index].npc) {
			gMonster[index].npc->gold = record->gold;
			for (part = 0; part < MAX_NPCITEM; part++) {
				gMonster[index].npc->inventory[part] = record->inventory[part];
				gMonster[index].npc->itemValues[part] = record->itemValues[part];
			}
			gMonster[index].npc->npcState = record->npcState;
			gMonster[index].npc->enemy = record->enemy;
			gMonster[index].npc->tradeFlag = record->tradeFlag;
		}
		if (record->shadow == SHADOW_NONE)
			gMonster[index].object->shadow = SHADOW_NONE;
	}
	gCreaturesN = total;
}

void NetMsg_SENDPCDATA(int count)
{
	if (NumPlayers() < 2)
		return;
	D6msg_PCPACK.type = D6sys_pcpack;
	D6msg_PCPACK.count = count;
	D6msg_PCPACK.worldClock = gWorldClock;
	D6msg_PCPACK.npcStopTime = gNpcStopTime;
	Network_QSend(0, &D6msg_PCPACK, offsetof(D6MSG_PCPACK, records) + count * sizeof(NetPCMove));
}

void NetMsg_ADDPCDATA(int index)
{
	NetPCMove *record;

	record = &D6msg_PCPACK.records[gPCPackIdx];
	record->index = index;
	VectorCopy(gMonster[index].position, record->position);
	VectorCopy(gMonster[index].rotation, record->rotation);
	record->anim.sequence = gMonster[index].sequence;
	record->anim.frame = gMonster[index].object->frame;
	record->anim.mode = gMonster[index].mode;
	record->anim.nextMode = gMonster[index].nextMode;
	record->anim.action = gMonster[index].action;
	record->anim.animation = gMonster[index].animation;
	record->timer = gMonster[index].timer;
	record->physFlags = gMonster[index].object->physFlags;
	record->motion = gMonster[index].motion;
	if (index < MAX_PLAYERS)
		record->swimRotation = PCSwimRot[index];
	gPCPackIdx++;
}

void NetMsg_FLUSHPCDATA(void)
{
	if (gPCPackIdx > 0)
		NetMsg_SENDPCDATA(gPCPackIdx);
	gPCPackIdx = 0;
}

void ProcMsgPCPACK(D6MSG_PCPACK *msg)
{
	NetPCMove *record;
	int i, index, mountIndex, apply, j;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	gWorldClock = msg->worldClock;
	gNpcStopTime = msg->npcStopTime;
	for (i = 0; i < msg->count; i++) {
		record = &msg->records[i];
		index = record->index;
		if (!gMonster[index].active)
			continue;
		if (index != gPCaop) {
			RemOList(gMonster[index].object, gMonster[index].position);
			VectorCopy(record->position, gMonster[index].position);
			AddOList(gMonster[index].object, gMonster[index].position);
			GraphObj_CalcCollBase(gMonster[index].object, gMonster[index].position);
			if (index < MAX_PLAYERS)
				PCSwimRot[index] = record->swimRotation;
		}
		gMonster[index].timer = record->timer;
		apply = 1;
		if (index < MAX_PLAYERS) {
			if (index == gPCaop && !gPCOrders[gPCaop].action)
				apply = 0;
		} else {
			mountIndex = gMonster[index].mountSlot;
			if (mountIndex != -1 && !gPCOrders[gPCaop].action) {
				for (j = 0; j < gPCMount[mountIndex].capacity; j++)
					if (gPCMount[mountIndex].seats[j] == gPCaop)
						apply = 0;
			}
		}
		if (!apply)
			continue;
		VectorCopy(record->rotation, gMonster[index].rotation);
		Monster_UpdateMatrix(&gMonster[index]);
		gMonster[index].sequence = record->anim.sequence;
		gMonster[index].object->frame = record->anim.frame;
		gMonster[index].mode = record->anim.mode;
		gMonster[index].nextMode = record->anim.nextMode;
		gMonster[index].action = record->anim.action;
		gMonster[index].animation = record->anim.animation;
		gMonster[index].object->physFlags = record->physFlags;
		gMonster[index].motion = record->motion;
		gMonster[index].flags |= MONF_NETMOVE;
	}
}

void NetMsg_SENDMONDATA(int count)
{
	if (NumPlayers() < 2)
		return;
	D6msg_MDPACK.type = D6sys_mdpack;
	D6msg_MDPACK.count = count;
	Network_QSend(0, &D6msg_MDPACK, offsetof(D6MSG_MDPACK, records) + count * sizeof(NetMonMove));
}

void NetMsg_ADDMONDATA(int index)
{
	NetMonMove *record;

	if (gMDPackIdx == MAX_MDPACK) {
		NetMsg_SENDMONDATA(gMDPackIdx);
		gMDPackIdx = 0;
	}
	record = &D6msg_MDPACK.records[gMDPackIdx];
	record->index = index;
	record->target = gMonster[index].target;
	if (gMonster[index].target >= 0 && gMonster[index].inCombat)
		record->target += TARGET_INCOMBAT;
	record->distance = gMonster[index].distance;
	VectorCopy(gMonster[index].position, record->position);
	record->heading = gMonster[index].rotation[1];
	record->anim.sequence = gMonster[index].sequence;
	record->anim.frame = gMonster[index].object->frame;
	record->anim.mode = gMonster[index].mode;
	record->anim.nextMode = gMonster[index].nextMode;
	record->anim.action = gMonster[index].action;
	record->timer = gMonster[index].timer;
	record->anim.animation = gMonster[index].animation;
	record->physFlags = gMonster[index].object->physFlags;
	record->motion = gMonster[index].motion;
	gMDPackIdx++;
}

void NetMsg_FLUSHMONDATA(void)
{
	if (gMDPackIdx > 0)
		NetMsg_SENDMONDATA(gMDPackIdx);
	gMDPackIdx = 0;
}

void ProcMsgMDPACK(D6MSG_MDPACK *msg)
{
	NetMonMove *record;
	int i, index;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	for (i = 0; i < msg->count; i++) {
		record = &msg->records[i];
		index = record->index;
		if (!gMonster[index].active)
			continue;
		if (record->target >= TARGET_INCOMBAT) {
			gMonster[index].inCombat = 1;
			gMonster[index].target = record->target - TARGET_INCOMBAT;
		} else {
			gMonster[index].inCombat = 0;
			gMonster[index].target = record->target;
		}
		gMonster[index].distance = record->distance;
		RemOList(gMonster[index].object, gMonster[index].position);
		VectorCopy(record->position, gMonster[index].position);
		gMonster[index].rotation[1] = record->heading;
		Monster_UpdateMatrix(&gMonster[index]);
		AddOList(gMonster[index].object, gMonster[index].position);
		GraphObj_CalcCollBase(gMonster[index].object, gMonster[index].position);
		gMonster[index].sequence = record->anim.sequence;
		gMonster[index].object->frame = record->anim.frame;
		gMonster[index].mode = record->anim.mode;
		gMonster[index].nextMode = record->anim.nextMode;
		gMonster[index].action = record->anim.action;
		gMonster[index].timer = record->timer;
		gMonster[index].animation = record->anim.animation;
		gMonster[index].object->physFlags = record->physFlags;
		gMonster[index].motion = record->motion;
		gMonster[index].flags |= MONF_NETMOVE;
	}
}

void NetMsg_SENDPUSHPACK(int count)
{
	if (NumPlayers() >= 2) {
		D6msg_PUSHPACK.count = count;
		D6msg_PUSHPACK.type = D6sys_pushpack;
		Network_Send(0, &D6msg_PUSHPACK, offsetof(D6MSG_PUSHPACK, records) + count * sizeof(NetPush));
	}
}

void NetMsg_ADDPUSHPACK(GraphObj *object)
{
	int i;
	NetPush *record;

	if (!(object->objID & OBJID_PROP))
		return;
	for (i = 0; i < gPUSHPackIdx; i++) {
		if (D6msg_PUSHPACK.records[i].tag == object->objID) {
			record = &D6msg_PUSHPACK.records[i];
			VectorCopy(object->position, record->position);
			return;
		}
	}
	if (gPUSHPackIdx == MAX_PUSHPACK) {
		NetMsg_SENDPUSHPACK(gPUSHPackIdx);
		gPUSHPackIdx = 0;
	}
	record = &D6msg_PUSHPACK.records[gPUSHPackIdx];
	record->tag = object->objID;
	gPUSHPackIdx++;
	VectorCopy(object->position, record->position);
}

void NetMsg_PUSHPACK(GraphObj *object)
{
	if (NumPlayers() >= 2) {
		while (object) {
			NetMsg_ADDPUSHPACK(object);
			object = object->pushNext;
		}
	}
}

void NetMsg_FLUSHPUSHPACK(void)
{
	if (gPUSHPackIdx > 0)
		NetMsg_SENDPUSHPACK(gPUSHPackIdx);
	gPUSHPackIdx = 0;
}

void ProcMsgPUSHPACK(D6MSG_PUSHPACK *msg)
{
	NetPush *record;
	GraphObj *object;
	int i, index;
	u32 objectId;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	for (i = 0; i < msg->count; i++) {
		record = &msg->records[i];
		objectId = record->tag;
		if (objectId & OBJID_PROP) {
			index = objectId & OBJID_INDEX;
			object = gTerrObj[index];
			if (!object) {
				D6Debug("DEEP6: PUSHPACK TERROBJ == NULL", 1);
				continue;
			}
			RemOList(object, object->position);
			VectorCopy(record->position, object->position);
			GraphObj_CalcCollBase(object, object->position);
			Terrain_MoveObject(gTerrain, object, object->position);
			AddOList(object, object->position);
			if (gTerrObjExt[index])
				UpdateExtObjects(index);
		} else
			D6Debug("DEEP6: PUSHYPACK OBJ != PROP", 1);
	}
}

void ProcMsgPCAOP(D6MSG_PCAOP *msg)
{
	NetAnim *anim;
	u32 now;
	vec3_t offset, old, velocity;
	MoveRequest move;
	float elapsed;
	Monster *actor;
	int mount, rider, sender;

	if (!gController)
		return;
	rider = msg->rider;
	mount = msg->mount;
	sender = PlayerIndex(pc[rider].owner);
	if (sender == -1)
		D6Debug("DEEP6: NETPCAOP PlayerIndex == -1", 1);
	else
		gPlayerPCAop[sender] = rider;
	PCSwimRot[rider] = msg->swimRotation;
	actor = &gMonster[rider];
	if (mount != -1) {
		actor = &gMonster[mount];
		if (gMonster[mount].status == STATUS_INANIMATE) {
			anim = &msg->riderAnim;
			gMonster[rider].sequence = anim->sequence;
			gMonster[rider].object->frame = anim->frame;
			gMonster[rider].mode = anim->mode;
			gMonster[rider].nextMode = anim->nextMode;
			gMonster[rider].action = anim->action;
			gMonster[rider].animation = anim->animation;
			return;
		}
	}
	if (!actor->active) {
		D6Debug("DEEP6: NETPCAOP PC (or MOUNT) NOT VALID!", 1);
		return;
	}
	old[0] = actor->position[0];
	actor->position[0] = msg->position[0];
	old[1] = actor->position[1];
	actor->position[1] = msg->position[1];
	old[2] = actor->position[2];
	actor->position[2] = msg->position[2];
	Vec3_SubVec3(actor->position, msg->delta);
	if (actor->object->rot) {
		if (mount == -1)
			D6Err("DEEP6: PCAOP netmsg movmonster is rotObj Mount=-1");
		WarshipRotate(mount, msg->rotation[1]);
	} else {
		VectorCopy(msg->rotation, actor->rotation);
		Monster_UpdateMatrix(actor);
	}
	VectorCopy(msg->velocity, actor->velocity);
	actor->object->physFlags = msg->physFlags;
	actor->motion = msg->motion;
	now = MMClockTicks();

	if (gLastPCAOP[sender] != -1) {
		elapsed = (i32)(now - gLastPCAOP[sender]);
		if (elapsed > 50.0 && VectorMagnitude(msg->delta) > 1.0) {
			Vec3_MulScalarCopy(msg->delta, 0.5 / elapsed, offset);
			Vec3_MulScalarCopy(actor->velocity, 0.5 / elapsed, velocity);
			if ((int)elapsed > gAveragePingCriticalPoint) {
				Vec3_MulScalar(offset, 0.5 * gAveragePing[sender][1]);
				Vec3_MulScalar(velocity, 0.5 * gAveragePing[sender][1]);
			} else {
				Vec3_MulScalar(offset, 0.5 * gAveragePing[sender][0]);
				Vec3_MulScalar(velocity, 0.5 * gAveragePing[sender][0]);
			}
			VectorAdd(actor->position, offset, actor->position);
			VectorAdd(actor->velocity, velocity, actor->velocity);
		}
		gLastPCAOP[sender] = now;
	} else
		gLastPCAOP[sender] = now;
	move.object = actor->object;
	VectorCopy(old, move.old);
	move.stepHeight = MOVE_STEPHEIGHT;
	move.flags = MOVEF_SLIDE | MOVEF_PHYSICS | MOVEF_PUSH;
	VectorCopy(actor->velocity, move.velocity);
	world_move(&move);
	NetMsg_PUSHPACK(g_pushlist);
	CheckPushyExtObjects(g_pushlist);
	anim = &msg->riderAnim;
	gMonster[rider].sequence = anim->sequence;
	gMonster[rider].object->frame = anim->frame;
	gMonster[rider].mode = anim->mode;
	gMonster[rider].nextMode = anim->nextMode;
	gMonster[rider].action = anim->action;
	gMonster[rider].animation = anim->animation;
	if (mount != -1) {
		if (gMonster[mount].mountSlot != -1)
			SetMonsterMount(mount, gMonster[mount].mountSlot);
		anim = &msg->mountAnim;
		gMonster[mount].sequence = anim->sequence;
		gMonster[mount].object->frame = anim->frame;
		gMonster[mount].mode = anim->mode;
		gMonster[mount].nextMode = anim->nextMode;
		gMonster[mount].action = anim->action;
		gMonster[mount].animation = anim->animation;
	}
}

void NetMsg_PCAOP(int player)
{
	int mount, bytes;
	u8 flags;

	if (NumPlayers() < 2)
		return;

	bytes = sizeof(D6msg_PCAOP) - sizeof(D6msg_PCAOP.mountAnim);
	D6msg_PCAOP.type = D6sys_pcaop;
	D6msg_PCAOP.rider = player;
	D6msg_PCAOP.riderAnim.sequence = gMonster[player].sequence;
	D6msg_PCAOP.riderAnim.frame = gMonster[player].object->frame;
	D6msg_PCAOP.riderAnim.mode = gMonster[player].mode;
	D6msg_PCAOP.riderAnim.nextMode = gMonster[player].nextMode;
	D6msg_PCAOP.riderAnim.action = gMonster[player].action;
	D6msg_PCAOP.riderAnim.animation = gMonster[player].animation;
	D6msg_PCAOP.swimRotation = PCSwimRot[player];
	mount = gMonster[player].mount;
	D6msg_PCAOP.mount = mount;
	if (mount == -1) {
		VectorCopy(gMonster[player].position, D6msg_PCAOP.position);
		VectorCopy(gMonster[player].rotation, D6msg_PCAOP.rotation);
		VectorCopy(gMonster[player].velocity, D6msg_PCAOP.velocity);
		VectorCopy(gPCAOPDeltaMove[player], D6msg_PCAOP.delta);
		D6msg_PCAOP.physFlags = gMonster[player].object->physFlags;
		D6msg_PCAOP.motion = gMonster[player].motion;
		gMonster[player].velocity[0] = 0;
		gMonster[player].velocity[1] = 0;
		gMonster[player].velocity[2] = 0;
		gPCAOPDeltaMove[player][0] = 0;
		gPCAOPDeltaMove[player][1] = 0;
		gPCAOPDeltaMove[player][2] = 0;
	} else {
		VectorCopy(gMonster[mount].position, D6msg_PCAOP.position);
		VectorCopy(gPCAOPDeltaMove[player], D6msg_PCAOP.delta);
		gPCAOPDeltaMove[player][0] = 0;
		gPCAOPDeltaMove[player][1] = 0;
		gPCAOPDeltaMove[player][2] = 0;

		bytes = sizeof(D6msg_PCAOP);
		VectorCopy(gMonster[mount].rotation, D6msg_PCAOP.rotation);
		VectorCopy(gMonster[mount].velocity, D6msg_PCAOP.velocity);
		flags = gMonster[mount].object->physFlags;
		D6msg_PCAOP.physFlags = flags;
		D6msg_PCAOP.motion = gMonster[mount].motion;
		gMonster[mount].velocity[0] = 0;
		gMonster[mount].velocity[1] = 0;
		gMonster[mount].velocity[2] = 0;
		D6msg_PCAOP.mountAnim.sequence = gMonster[mount].sequence;
		D6msg_PCAOP.mountAnim.frame = gMonster[mount].object->frame;
		D6msg_PCAOP.mountAnim.mode = gMonster[mount].mode;
		D6msg_PCAOP.mountAnim.nextMode = gMonster[mount].nextMode;
		D6msg_PCAOP.mountAnim.action = gMonster[mount].action;
		D6msg_PCAOP.mountAnim.animation = gMonster[mount].animation;
	}

	Network_QSend(gPlayerIds[controllerIDidx], &D6msg_PCAOP, bytes);
}

void ProcMsgNEWMONS(D6MSG_NEWMONS *msg)
{
	int total, index;
	long part;
	NetMonster *record;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	total = msg->creaturesN;
	record = &msg->monster;
	index = record->index;
	memset(&gMonster[index], 0, sizeof(gMonster[index]));
	gMonster[index].object = NULL;
	gMonster[index].active = 0;
	gMonster[index].definition = MonRec_Load(record->monsterId);
	gMonster[index].form = record->man.form;
	LoadMonsterGFX(index, MyMONModel(index));
	InitMONSToMonster(index, record->position, record->rotation, record->monsterId);
	SetMonEquipment(index, record->attachments);
	gMonster[index].flags = record->flags;
	for (part = 0; part < MAX_MONITEM; part++)
		gMonster[index].inventory[part] = record->inventory[part];
	if (gMonster[index].npcId)
		NpcInitNPC(index, record->activeNpc);
	VectorCopy(record->goal, gMonster[index].goal);
	LoadNetManToMan(index, &record->man);
	gMonster[index].mount = record->mount;
	gMonster[index].mountSlot = record->mountSlot;
	gMonster[index].motion = record->motion;
	gMonster[index].object->velocity = record->velocity;
	gMonster[index].object->physFlags = record->physFlags;
	gMonster[index].object->visible = record->visible;
	gMonster[index].unk_0294 = record->unk_01E0;
	VectorCopy(record->offset, gMonster[index].offset);
	if (!(gMonster[index].flags & MONF_VANISHED)) {
		AddOList(gMonster[index].object, gMonster[index].position);
		GraphObj_CalcCollBase(gMonster[index].object, gMonster[index].position);
	}
	GraphObj_SetTL(gMonster[index].object, gMonster[index].fadeLevel);
	if (gMonster[index].npc) {
		gMonster[index].npc->gold = record->gold;
		for (part = 0; part < MAX_NPCITEM; part++) {
			gMonster[index].npc->inventory[part] = record->inventory[part];
			gMonster[index].npc->itemValues[part] = record->itemValues[part];
		}
		gMonster[index].npc->npcState = record->npcState;
		gMonster[index].npc->enemy = record->enemy;
		gMonster[index].npc->tradeFlag = record->tradeFlag;
	}
	if (record->shadow == SHADOW_NONE)
		gMonster[index].object->shadow = SHADOW_NONE;
	gCreaturesN = total;
}

void NetMsg_NEWMONS(int index, int target)
{
	D6MSG_NEWMONS *msg;
	NetMonster *record;
	GraphObj *graph, *part;
	int i, n;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_newmons;
	msg->creaturesN = gCreaturesN;
	record = &msg->monster;
	record->index = index;
	record->monsterId = gMonster[index].monsterId;
	record->flags = gMonster[index].flags;
	record->visible = gMonster[index].object->visible;
	record->shadow = gMonster[index].object->shadow;
	memset(record->attachments, 0, sizeof(record->attachments));
	graph = gMonster[index].object;
	for (i = 0, n = 0; i < graph->model->nAttachments; i++) {
		part = graph->attachments[i];
		if (part)
			record->attachments[n++] = part->objID & OBJID_INDEX;
	}
	if (gMonster[index].npc) {
		record->gold = gMonster[index].npc->gold;
		for (i = 0; i < MAX_NPCITEM; i++) {
			record->inventory[i] = gMonster[index].npc->inventory[i];
			record->itemValues[i] = gMonster[index].npc->itemValues[i];
		}
		for (i = 0; i < numActiveNpc; i++)
			if (ActiveNpc[i] == index)
				record->activeNpc = i;
		record->npcState = gMonster[index].npc->npcState;
		record->enemy = gMonster[index].npc->enemy;
		record->tradeFlag = gMonster[index].npc->tradeFlag;
	} else {
		for (i = 0; i < MAX_MONITEM; i++)
			record->inventory[i] = gMonster[index].inventory[i];
		record->activeNpc = -1;
	}
	VectorCopy(gMonster[index].goal, record->goal);
	VectorCopy(gMonster[index].position, record->position);
	VectorCopy(gMonster[index].rotation, record->rotation);
	record->unk_01E0 = gMonster[index].unk_0294;
	VectorCopy(gMonster[index].offset, record->offset);
	LoadManToNetMan(&record->man, index);
	record->mount = gMonster[index].mount;
	record->mountSlot = gMonster[index].mountSlot;
	record->motion = gMonster[index].motion;
	record->velocity = gMonster[index].object->velocity;
	record->physFlags = gMonster[index].object->physFlags;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMONVANISHREMOVE(D6MSG_MONVANREM *msg)
{
	if (PlayerInSpoke(gLocalPlayer))
		MonsterVanishRemove(msg->monster);
}

void NetMsg_MONVANISHREMOVE(int monster)
{
	D6MSG_MONVANREM *msg;

	if (!gMultiPlayer || !gController)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_monvanrem;
	msg->monster = monster;
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMONCLEAR(D6MSG_MONCLEAR *msg)
{
	if (PlayerInSpoke(gLocalPlayer))
		MonsterClear(msg->monster);
}

void NetMsg_MONCLEAR(int monster)
{
	D6MSG_MONCLEAR *msg;

	if (!gMultiPlayer || !gController)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_monclear;
	msg->monster = monster;
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMONXLATE(D6MSG_MONXLATE *msg)
{
	Monster *actor;
	int index;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	index = msg->monster;
	actor = &gMonster[index];
	if (!actor->active) {
		D6Debug("DEEP6: MONXLATE NOT VALID!", 1);
		return;
	}
	RemOList(actor->object, actor->position);
	VectorCopy(msg->position, actor->position);
	actor->path.destNav = msg->destNav;
	actor->path.lastNav = msg->lastNav;
	actor->path.destTnav = 0;
	actor->path.lastTnav = 0;
	actor->path.linkNav = 0;
	actor->path.timer = 0;
	actor->path.waitTime = 0;
	actor->path.waitNav = 0;
	AddOList(actor->object, actor->position);
	GraphObj_CalcCollBase(actor->object, actor->position);
	SetMonsterGraphObject(index);
	if (index == gCamMan)
		gResetSkyFlag = 1;
	if (gMonster[index].mountSlot != -1)
		SetMonsterMount(index, gMonster[index].mountSlot);
}

void NetMsg_MONXLATE(int index)
{
	D6MSG_MONXLATE *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->monster = index;
	msg->type = D6sys_monxlate;
	VectorCopy(gMonster[index].position, msg->position);
	msg->destNav = gMonster[index].path.destNav;
	msg->lastNav = gMonster[index].path.lastNav;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMONFADE(D6MSG_MONFADE *msg)
{
	int index, delay, dir, level, goal;

	if (PlayerInSpoke(gLocalPlayer)) {
		index = msg->monster;
		if (gMonster[index].active) {
			dir = msg->fadeDir;
			level = msg->fadeLevel;
			goal = msg->fadeGoal;
			delay = msg->fadeDelay;
			Monster_SetFade(index, dir, level, goal, delay);
		}
	}
}

void NetMsg_MONFADE(int index)
{
	D6MSG_MONFADE *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->monster = index;
	msg->type = D6sys_monfade;
	msg->fadeDir = gMonster[index].fadeDir;
	msg->fadeLevel = gMonster[index].fadeLevel;
	msg->fadeGoal = gMonster[index].fadeGoal;
	msg->fadeDelay = gMonster[index].fadeDelay;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgSFX(D6MSG_SFX *msg)
{
	int sound, index, kind;
	vec3_t offset;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	sound = msg->sound;
	if (sound < 0 || sound >= MAX_SFX)
		return;
	if (sfxHandle[sound] < 0)
		return;
	kind = msg->kind;
	if (!kind)
		Audio__WavePlay(sfxHandle[sound], 0);
	else {
		index = msg->index;
		VectorCopy(msg->offset, offset);
		Audio__WavePlay_Ex(sfxHandle[sound], 0, kind, index, offset);
	}
}

void NetMsg_SFX(int sound)
{
	D6MSG_SFX *msg = gSendBuffer;

	msg->type = D6sys_sfx;
	msg->sound = sound;
	msg->kind = SFXKIND_NONE;
	msg->index = -1;
	ProcMsgSFX(msg);
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
}

void NetMsg_SFX_Ex(int sound, int kind, int index, vec3_t offset)
{
	D6MSG_SFX *msg = gSendBuffer;

	msg->type = D6sys_sfx;
	msg->sound = sound;
	msg->kind = kind;
	msg->index = index;
	if (offset) {
		VectorCopy(offset, msg->offset);
	} else {
		msg->offset[0] = 0;
		msg->offset[1] = 0;
		msg->offset[2] = 0;
	}
	ProcMsgSFX(msg);
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgEFX(D6MSG_EFX *msg)
{
	vec3_t start, end;
	mat3_t matrix;
	int effect, owner, target, spell, flags, slot;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	effect = msg->effect;
	VectorCopy(msg->start, start);
	VectorCopy(msg->matrix[0], matrix[0]);
	VectorCopy(msg->matrix[1], matrix[1]);
	VectorCopy(msg->matrix[2], matrix[2]);
	VectorCopy(msg->end, end);
	owner = msg->owner;
	target = msg->target;
	spell = msg->spell;
	flags = msg->flags;
	slot = msg->slot;
	EFX_Init(EFX_Camera, effect, start, matrix, end, owner, target, spell, (i16)flags, slot);
}

void NetMsg_EFX(int effect, vec3_t start, mat3_t matrix, vec3_t end,
	int owner, int target, int spell, int flags, int slot)
{
	D6MSG_EFX *msg = gSendBuffer;

	msg->type = D6sys_efx;
	msg->effect = effect;
	VectorCopy(start, msg->start);
	VectorCopy(matrix[0], msg->matrix[0]);
	VectorCopy(matrix[1], msg->matrix[1]);
	VectorCopy(matrix[2], msg->matrix[2]);
	VectorCopy(end, msg->end);
	msg->owner = owner;
	msg->target = target;
	msg->spell = spell;
	msg->flags = flags;
	msg->slot = slot;
	ProcMsgEFX(msg);
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMOVENT(D6MSG_MOVENT *msg)
{
	NetPush *record;
	GraphObj *object;
	Monster *actor;
	int i, bsp, entity, nav, navFlag, slot;
	float position, current;
	u32 tag;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	bsp = msg->bsp;
	entity = msg->entity;
	position = msg->position;
	nav = msg->nav;
	navFlag = msg->navFlag;
	MoveEntity(bspListBSP[bsp], entity, position, 1, 3, &current);
	if (nav > 0) {
		switch (navFlag) {
		case 0:
			bspListBSP[bsp]->navpnts[nav].flags &= ~1;
			break;
		case 1:
			bspListBSP[bsp]->navpnts[nav].flags |= 1;
			break;
		}
	}
	for (i = 0; i < msg->count; i++) {
		record = &msg->objects[i];
		tag = record->tag;
		slot = tag & OBJID_INDEX;
		if (tag & OBJID_MONSTER) {
			actor = &gMonster[slot];
			if (!actor->active)
				continue;
			RemOList(actor->object, actor->position);
			VectorCopy(record->position, actor->position);
			GraphObj_CalcCollBase(actor->object, actor->position);
			AddOList(actor->object, actor->position);
		} else if ((object = gTerrObj[slot]) != NULL) {
			RemOList(object, object->position);
			VectorCopy(record->position, object->position);
			GraphObj_CalcCollBase(object, object->position);
			Terrain_MoveObject(gTerrain, object, object->position);
			AddOList(object, object->position);
		}
	}
}

void NetMsg_MOVENT(int bsp, int entity, float position, int nav, int navFlag,
	GraphObj *object)
{
	D6MSG_MOVENT *msg;
	int n;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_movent;
	msg->bsp = bsp;
	msg->entity = entity;
	msg->position = position;
	msg->nav = nav;
	msg->navFlag = navFlag;
	n = 0;
	while (object) {
		NetPush *record;
		if (n >= MAX_MOVENT)
			return;
		record = &msg->objects[n];
		record->tag = object->objID;
		if (object->objID & OBJID_MONSTER) {
			VectorCopy(gMonster[object->objID & OBJID_INDEX].position, record->position);
		} else {
			VectorCopy(object->position, record->position);
		}
		n++;
		object = object->pushNext;
	}
	msg->count = n;
	Network_Send(0, msg, offsetof(D6MSG_MOVENT, objects) + n * sizeof(NetPush));
}

void ProcMsgAWARDEXP(D6MSG_AWARDEXP *msg)
{
	int player;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	pc[player].experience = msg->experience;
	memcpy(pc[player].kills, msg->kills, sizeof(pc[player].kills));
	gPartyU[player] = 1;
	sprintf(zStr, combatstr[113], pc[player].name, msg->gain);
	QueueCombatMsg(zStr, 2000, COLOR_WHITE);
}

void NetMsg_AWARDEXP(int player, int gain)
{
	D6MSG_AWARDEXP *msg = gSendBuffer;

	msg->type = D6sys_awardexp;
	msg->player = player;
	msg->experience = pc[player].experience;
	msg->gain = gain;
	memcpy(msg->kills, pc[player].kills, sizeof(pc[player].kills));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgAWARDEXP(msg);
	else
		Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgNEWMISSILE(D6MSG_NEWMISSILE *msg)
{
	GraphObj *object;
	int slot, enabled;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	slot = msg->object;
	object = gTerrObj[slot];
	enabled = msg->enabled;
	if (!object) {
		D6Debug("DEEP6: NEWMISSILE MISSILE TERROBJ == NULL", 1);
		return;
	}
	if (enabled)
		object->objID |= OBJID_MISSILE;
	else
		object->objID &= ~OBJID_MISSILE;
}

void NetMsg_NEWMISSILE(int slot, int enabled)
{
	D6MSG_NEWMISSILE *msg;

	if (!gTerrObj[slot])
		return;
	if (enabled)
		gTerrObj[slot]->objID |= OBJID_MISSILE;
	else
		gTerrObj[slot]->objID &= ~OBJID_MISSILE;
	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_newmissile;
	msg->object = slot;
	msg->enabled = enabled;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMSLMOVE(D6MSG_MSLMOVE *msg)
{
	GraphObj *object;
	int slot;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	slot = msg->object;
	object = gTerrObj[slot];
	if (!object) {
		D6Debug("DEEP6: MSLMOVE MISSILE TERROBJ == NULL", 1);
		return;
	}
	RemOList(object, object->position);
	VectorCopy(msg->position, object->position);
	VectorCopy(msg->rotation, object->rotation);
	GraphObj_UpdateMatrix(object);
	GraphObj_CalcCollBase(object, object->position);
	Terrain_MoveObject(gTerrain, object, object->position);
	AddOList(object, object->position);
}

void NetMsg_MSLMOVE(int slot)
{
	D6MSG_MSLMOVE *msg;

	if (!gMultiPlayer) {
		GraphObj_CalcCollBase(gTerrObj[slot], gTerrObj[slot]->position);
		Terrain_MoveObject(gTerrain, gTerrObj[slot], gTerrObj[slot]->position);
		return;
	}
	if (!gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->object = slot;
	msg->type = D6sys_mslmove;
	VectorCopy(gTerrObj[slot]->position, msg->position);
	VectorCopy(gTerrObj[slot]->rotation, msg->rotation);
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMSLORIGIN(D6MSG_MSLORIGIN *msg)
{
	GraphObj *object;
	int slot, origin;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	slot = msg->object;
	origin = msg->origin;
	object = gTerrObj[slot];
	if (!object) {
		D6Debug("DEEP6: MSLORIGIN MISSILE TERROBJ == NULL", 1);
		return;
	}
	RemOList(object, object->position);
	GraphObj_SetOrigin(object, origin);
	GraphObj_CalcCollBase(object, object->position);
	Terrain_MoveObject(gTerrain, object, object->position);
	AddOList(object, object->position);
}

void NetMsg_MSLORIGIN(int slot, int origin)
{
	D6MSG_MSLORIGIN *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_mslorigin;
	msg->object = slot;
	msg->origin = origin;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMSLATTACH(D6MSG_MSLATTACH *msg)
{
	GraphObj *object;
	int target, slot;
	unsigned attachment;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	attachment = msg->attachment;
	target = msg->target;
	slot = msg->object;
	object = gTerrObj[slot];
	if (!object) {
		D6Debug("DEEP6: MSLATTACH MISSILE TERROBJ == NULL", 1);
		return;
	}
	object->objID = gTerrObjData[slot] + OBJID_ATTACH;
	gTerrObj[slot] = NULL;
	gTerrObjData[slot] = 0;
	object->ext = gTerrObjExt[slot];
	gTerrObjExt[slot] = NULL;
	RemOList(object, object->position);
	if (object->leaf != -1 && object->area != -1)
		bsp_remove_object(bspListBSP[object->area], object);
	if (object->tileX != -1 && object->tileY != -1)
		Tile_RemoveObject(gTerrain, object);
	if (target == -1) {
		GraphObj_Free(object);
		return;
	}
	if (!gMonster[target].object) {
		D6Debug("DEEP6: MSLATTACH MONSTER NOT VALID!!!", 1);
		return;
	}
	if (gMonster[target].object->attachments[attachment]) {
		D6Debug("DEEP6: MSLATTACH MONSTER ALREADY HAS ATTACH!", 1);
		return;
	}
	GraphObj_AttachObject(gMonster[target].object, attachment, object);
}

void NetMsg_MSLATTACH(int slot, int target, int attachment)
{
	D6MSG_MSLATTACH *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_mslattach;
	msg->object = slot;
	msg->attachment = attachment;
	msg->target = target;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgOBJANIM(D6MSG_OBJANIM *msg)
{
	int slot, frame, sequence;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	slot = msg->object;
	frame = msg->frame;
	sequence = msg->sequence;
	if (gTerrObj[slot]) {
		gTerrObj[slot]->frame = frame;
		ATQAnimSet(gTerrObj[slot], sequence);
	} else
		D6Debug("DEEP6: OBJANIM TERROBJ == NULL", 1);
}

void NetMsg_OBJANIM(int slot, int frame, int sequence)
{
	D6MSG_OBJANIM *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->object = slot;
	msg->sequence = sequence;
	msg->frame = frame;
	msg->type = D6sys_objanim;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgOBJTWID(D6MSG_OBJTWID *msg)
{
	int prop, value, twidType;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	twidType = msg->twidType;
	prop = msg->prop;
	value = msg->value;
	if (gTerrObj[prop]) {
		if (twidType == TWIDTYPE_VISIBLE) {
			if (gTerrObjData[prop] == PROP_MYSTICFIRE) {
				if (gTerrObj[prop]->emitter != -1)
					PropEFX_ActivateEmitter(gTerrObj[prop]->emitter, value != 0);
			} else
				gTerrObj[prop]->visible = value;
		}
	} else
		D6Debug("DEEP6: OBJTWID TERROBJ == NULL", 1);
}

void NetMsg_OBJTWID(int prop, int twidType, int value)
{
	D6MSG_OBJTWID *msg = gSendBuffer;

	msg->type = D6sys_objtwid;
	msg->prop = prop;
	msg->twidType = twidType;
	msg->value = value;
	ProcMsgOBJTWID(msg);
	if (!gMultiPlayer)
		return;
	if (NumPlayers() >= 2)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgREVIEW(D6MSG_REVIEW *msg)
{
	int player = msg->player, enabled = msg->enabled;

	gPlayerReview[player] = enabled;
	if (enabled) {
		DropArrowAttachments(player);
	}
	NetMsg_ACKNO(pc[player].owner, ACKNO_OK, 0);
}

void NetMsg_REVIEW(int player, int enabled)
{
	D6MSG_REVIEW *msg = gSendBuffer;

	msg->type = D6sys_review;
	msg->enabled = enabled;
	msg->player = player;
	if (!gMultiPlayer || gController)
		ProcMsgREVIEW(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgZEROINVITEM(D6MSG_ZEROINVITEM *msg)
{
	int player = msg->player, slot = msg->slot;
	int item, model, attachment, equipped, next, replacement;
	GraphObj *object;

	item = pc[player].inventory[slot].id;
	if (Item[item].type == ITEMTYPE_STORAGE)
		return;
	if (Item[item].type == ITEMTYPE_GOLD && !slot) {
		pc[player].inventory[slot].quantity = 0;
		pc[player].gold = CountPCGold(&pc[player]);
		pc[player].carryLoad = CarryLoad(&pc[player]);
		return;
	}
	if (pc[player].owner == gLocalPlayer)
		gLexiClear = 1;
	replacement = 0;
	equipped = 0;
	if (item) {
		equipped = (pc[player].inventory[slot].flags & INV_EQUIPPED) != 0;
		if (equipped && Item[item].type == ITEMTYPE_SHIELD)
			pc[player].shield = 0;
	}
	pc[player].inventory[slot].id = 0;
	pc[player].inventory[slot].flags &= ~INV_EQUIPPED;
	pc[player].gold = CountPCGold(&pc[player]);
	pc[player].carryLoad = CarryLoad(&pc[player]);

	if (pc[player].equipment[EQUIP_PRIMARY] == slot) {
		next = -1;
		if (Item[item].type == ITEMTYPE_WEAPON && Item[item].subtype == WEAPONTYPE_THROWING)
			next = NextHurlSlot(player);
		if (next != -1) {
			pc[player].equipment[EQUIP_PRIMARY] = next;
			replacement = pc[player].inventory[pc[player].equipment[EQUIP_PRIMARY]].id;
			if (replacement && !(Item[replacement].flags & ITEM_ATTACH))
				replacement = 0;
		} else if (pc[player].equipment[EQUIP_ALTERNATE] == -1 || pc[player].equipment[EQUIP_ALTERNATE] == SLOT_PUNCH) {
			pc[player].equipment[EQUIP_PRIMARY] = SLOT_PUNCH;
			pc[player].equipment[EQUIP_ALTERNATE] = -1;
		} else {
			replacement = pc[player].inventory[pc[player].equipment[EQUIP_ALTERNATE]].id;
			if (replacement) {
				pc[player].equipment[EQUIP_PRIMARY] = pc[player].equipment[EQUIP_ALTERNATE];
				pc[player].equipment[EQUIP_ALTERNATE] = -1;
				if (!(Item[replacement].flags & ITEM_ATTACH))
					replacement = 0;
			} else {
				pc[player].equipment[EQUIP_PRIMARY] = SLOT_PUNCH;
				pc[player].equipment[EQUIP_ALTERNATE] = -1;
			}
		}
	}
	if (pc[player].equipment[EQUIP_SECONDARY] == slot)
		pc[player].equipment[EQUIP_SECONDARY] = -1;
	if (pc[player].equipment[EQUIP_ALTERNATE] == slot)
		pc[player].equipment[EQUIP_ALTERNATE] = -1;
	if (pc[player].quiver == slot)
		pc[player].quiver = -1;
	if (pc[player].equipment[EQUIP_PRIMARY] == SLOT_PUNCH && pc[player].equipment[EQUIP_SECONDARY] == -1 &&
	    pc[player].equipment[EQUIP_ALTERNATE] == -1 && pc[player].skills[SKILL_KUNGFU] > 0)
		pc[player].equipment[EQUIP_SECONDARY] = SLOT_KICK;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	attachment = -1;
	if (!equipped)
		return;
	if (!gMultiPlayer || gController || pc[player].owner == gLocalPlayer) {
		ReEquip(&pc[player]);
		gMonster[player].armor = pc[player].armor;
		gMonster[player].shield = pc[player].shield;
	}
	if (Item[item].type == ITEMTYPE_ARMOR) {
		if (Item[item].subtype == ARMORTYPE_HELM) {
			if (Item[item].flags & ITEM_ATTACH)
				attachment = ATTACH_HELMET;
		} else {
			model = player + MAX_MONMODEL;
			if (gModelPtr[model])
				SetPCCostume(player, model);
		}
	} else if (Item[item].type == ITEMTYPE_WEAPON) {
		if (Item[item].flags & ITEM_ATTACH) {
			if (Item[item].flags & ITEM_2NDHAND)
				attachment = 13;
			else
				attachment = 14;
		}
	} else if (Item[item].type == ITEMTYPE_SHIELD) {
		if (Item[item].flags & ITEM_ATTACH)
			attachment = 12;
	} else if (Item[item].type == ITEMTYPE_LIGHT) {
		if (Item[item].flags & ITEM_ATTACH)
			attachment = 13;
	}
	if (attachment != -1) {
		object = gMonster[player].object->attachments[attachment];
		if (object) {
			GraphObj_UnAttachObject(gMonster[player].object, attachment);
			GraphObj_Free(object);
			gMonster[player].object->attachments[attachment] = NULL;
		}
	}
	if (replacement)
		ResetWeaponAttach(player, replacement);
}

void NetMsg_ZEROINVITEM(int player, int slot)
{
	D6MSG_ZEROINVITEM *msg = gSendBuffer;

	msg->type = D6sys_zeroinvitem;
	msg->player = player;
	msg->slot = slot;
	ProcMsgZEROINVITEM(msg);
	if (!gMultiPlayer)
		return;
	if (NumPlayers() >= 2)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgNEWATTACH(D6MSG_NEWATTACH *msg)
{
	int monster, item, attachment;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	monster = msg->monster;
	item = msg->item;
	attachment = msg->attachment;
	if (!gMonster[monster].object) {
		D6Debug("DEEP6: NEWATTACH MONSTER GOBJ == NULL", 1);
		return;
	}
	LoadAttachItemObject(Item[item].model, monster, attachment, item);
}

void NetMsg_NEWATTACH(int monster, int item, int attachment)
{
	D6MSG_NEWATTACH *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_newattach;
	msg->monster = monster;
	msg->attachment = attachment;
	msg->item = item;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgEQITEM(D6MSG_EQITEM *msg)
{
	int player, item, slot;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	item = msg->item;
	slot = msg->slot;
	if (!gMonster[player].object) {
		D6Debug("DEEP6: EQITEM MONSTER GOBJ == NULL", 1);
		return;
	}
	if (slot == -1) {
		D6Debug("DEEP6: EQITEM slot == -1", 1);
		return;
	}
	if (Item[item].type == ITEMTYPE_WEAPON) {
		if (Item[item].flags & ITEM_2NDHAND) {
			if (gMonster[player].object->attachments[ATTACH_SWORD_L] ||
			    (pc[player].equipment[EQUIP_SECONDARY] != -1 && pc[player].equipment[EQUIP_SECONDARY] != SLOT_KICK))
				return;
			pc[player].equipment[EQUIP_SECONDARY] = slot;
			pc[player].inventory[slot].flags |= INV_EQUIPPED;
			if (Item[item].flags & ITEM_ATTACH)
				LoadAttachItemObject(Item[item].model, player, ATTACH_SWORD_L, item);
		} else {
			if (gMonster[player].object->attachments[ATTACH_SWORD_R] ||
			    (pc[player].equipment[EQUIP_PRIMARY] != -1 && pc[player].equipment[EQUIP_PRIMARY] != SLOT_PUNCH))
				return;
			pc[player].equipment[EQUIP_PRIMARY] = slot;
			pc[player].inventory[slot].flags |= INV_EQUIPPED;
			if (Item[item].flags & ITEM_ATTACH)
				LoadAttachItemObject(Item[item].model, player, ATTACH_SWORD_R, item);
		}
	}
	if (pc[player].equipment[EQUIP_PRIMARY] != SLOT_PUNCH && pc[player].equipment[EQUIP_SECONDARY] == SLOT_KICK)
		pc[player].equipment[EQUIP_SECONDARY] = -1;
}

void NetMsg_EQITEM(int player, int item, int slot)
{
	D6MSG_EQITEM *msg = gSendBuffer;

	msg->type = D6sys_eqitem;
	msg->player = player;
	msg->item = item;
	msg->slot = slot;
	ProcMsgEQITEM(msg);
	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgPOLYMONS(D6MSG_POLYMONS *msg)
{
	int monster = msg->monster;
	Model *model;

	gMonster[monster].form = msg->form;
	switch (gMonster[monster].form) {
	case FORM_POSSESSED:
		model = gMonster[monster].object->model;
		Model_ResetTextures(model, model->parts);
		Model_AddOverlay(model, model->parts, 1);
		Model_DoneOverlays(model);
		break;
	case FORM_RELEASED:
		model = gMonster[monster].object->model;
		Model_ResetTextures(model, model->parts);
		Model_DoneOverlays(model);
		gMonster[monster].form = FORM_NORMAL;
		break;
	default:
		PolymorphMonsterModel(monster, msg->model);
	}
}

void NetMsg_POLYMONS(int monster, int form, int model)
{
	D6MSG_POLYMONS *msg;

	if (gMultiPlayer && !gController)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_polymons;
	msg->monster = monster;
	msg->form = form;
	msg->model = model;
	ProcMsgPOLYMONS(msg);
	if (NumPlayers() >= 2)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgPOLYMORPH(D6MSG_POLYMORPH *msg)
{
	int player = msg->player;

	pc[player].form = msg->form;
	LoadNetManToMan(player, &msg->man);
	PolymorphMonsterModel(player, MyPCModel(player));
	gPartyU[player] = 1;
}

void NetMsg_POLYMORPH(int player)
{
	D6MSG_POLYMORPH *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_polymorph;
	msg->player = player;
	msg->form = pc[player].form;
	LoadManToNetMan(&msg->man, player);
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgPOLYCET(D6MSG_POLYCET *msg)
{
	PolymorphCet(msg->monster);
}

void NetMsg_POLYCET(int monster)
{
	D6MSG_POLYCET *msg;

	if (gMultiPlayer && !gController)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_polycet;
	msg->monster = monster;
	PolymorphCet(monster);
	if (NumPlayers() >= 2)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgORDEROPS(D6MSG_ORDEROPS *msg)
{
	int player = msg->player;
	int banner = pc[player].orderOps.banner;

	memcpy(&pc[player].orderOps, &msg->orderOps, sizeof(OrderOps));
	if (banner != pc[player].orderOps.banner) {
		AssignBannerFollowLeader(banner);
		AssignPartyFollow(player);
	}
	gNewInfoReady = 1;
}

void NetMsg_ORDEROPS(int player)
{
	D6MSG_ORDEROPS *msg;

	if (!gMultiPlayer || gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->player = player;
	msg->type = D6sys_orderops;
	memcpy(&msg->orderOps, &pc[player].orderOps, sizeof(OrderOps));
	Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgHPMAX(D6MSG_HPMAX *msg)
{
	int player = msg->player;
	u32 delta = msg->delta;

	pc[player].maxHP += delta;
	if (pc[player].currentHP > 0)
		pc[player].currentHP += delta;
	NetMsg_PMAN(player);
	NetMsg_ACKNO(pc[player].owner, ACKNO_OK, 0);
}

void NetMsg_HPMAX(int player, int delta)
{
	D6MSG_HPMAX *msg = gSendBuffer;

	msg->type = D6sys_hpmax;
	msg->delta = delta;
	msg->player = player;
	if (!gMultiPlayer || gController)
		ProcMsgHPMAX(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgPCUPDATE(D6MSG_PCUPDATE *msg)
{
	int model, player = msg->player;

	if (gController) {
		msg->pc.status = pc[player].status;
		msg->pc.currentHP = pc[player].currentHP;
		msg->pc.maxHP = pc[player].maxHP;
		memcpy(msg->pc.affliction, pc[player].affliction, sizeof(msg->pc.affliction));
		msg->pc.fatigue = pc[player].fatigue;
		msg->pc.count = pc[player].count;
		memcpy(msg->pc.effect, pc[player].effect, sizeof(msg->pc.effect));
		memcpy(msg->pc.strength, pc[player].strength, sizeof(msg->pc.strength));
		memcpy(msg->pc.duration, pc[player].duration, sizeof(msg->pc.duration));
		LoadNetPCToPC(&pc[player], &msg->pc);
		ChangeAirSupply(player, pc[player].ability[ABILITY_FORTITUDE]);
		NetMsg_PCUPDATE(player, 0);
	} else
		LoadNetPCToPC(&pc[player], &msg->pc);
	LoadPCToMonster(player);
	ReadPCPortrait(player);
	gNewInfoReady = 1;
	if (pc[player].owner != gLocalPlayer) {
		if (PlayerInSpoke(gLocalPlayer)) {
			model = player + MAX_MONMODEL;
			if (gModelPtr[model])
				SetPCCostume(player, model);
		}
	}
}

void NetMsg_PCUPDATE(int player, u32 dest)
{
	D6MSG_PCUPDATE *msg;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->player = player;
	msg->type = D6sys_pcupdate;
	LoadPCToNetPC(&msg->pc, &pc[player], pc[player].owner);
	if (dest == gLocalPlayer)
		ProcMsgPCUPDATE(msg);
	else
		Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgPCINV(D6MSG_PCINV *msg)
{
	int player = msg->player, model = msg->model;
	long i;

	for (i = 0; i < INVENTORY_NUMOF; i++) {
		pc[player].inventory[i].id = msg->inventory[i].id;
		pc[player].inventory[i].condition = msg->inventory[i].condition;
		pc[player].inventory[i].quantity = msg->inventory[i].quantity;
		pc[player].inventory[i].flags = msg->inventory[i].flags;
	}
	pc[player].gold = msg->gold;
	memcpy(pc[player].equipment, msg->equipment, sizeof(msg->equipment));
	pc[player].quiver = msg->quiver;
	pc[player].armor = msg->armor;
	pc[player].armorRating = msg->armorRating;
	pc[player].carryLoad = CarryLoad(&pc[player]);
	gNewInfoReady = 1;
	if (model == -1)
		return;
	if (PlayerInSpoke(gLocalPlayer) && gModelPtr[model])
		SetPCCostume(player, model);
}

void NetMsg_PCINV(int player, int model)
{
	D6MSG_PCINV *msg;
	int i;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->player = player;
	msg->type = D6sys_pcinv;
	msg->model = model;
	msg->gold = pc[player].gold;
	memcpy(msg->equipment, pc[player].equipment, sizeof(msg->equipment));
	msg->quiver = pc[player].quiver;
	msg->armor = pc[player].armor;
	msg->armorRating = pc[player].armorRating;
	for (i = 0; i < INVENTORY_NUMOF; i++) {
		msg->inventory[i].id = pc[player].inventory[i].id;
		msg->inventory[i].condition = pc[player].inventory[i].condition;
		msg->inventory[i].quantity = pc[player].inventory[i].quantity;
		msg->inventory[i].flags = pc[player].inventory[i].flags;
	}
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgDETACHITEM(D6MSG_DETACHITEM *msg)
{
	int monster, count, slot, attachment, item;
	GraphObj *object;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	slot = msg->object;
	attachment = msg->attachment;
	item = msg->item;
	monster = msg->monster;
	count = msg->terrObjN;
	if (gTerrObj[slot])
		D6Debug("DEEP6: $NET -> DETACHITEM gTerrObj[] != NULL", 1);
	object = gMonster[monster].object->attachments[attachment];
	if (!object)
		D6Debug("DEEP6: $NET - DETACHITEM OBJ == NULL", 1);
	if (!(object->objID & OBJID_ATTACH))
		D6Debug("DEEP6: $NET - DETACHITEM Object Not Attachment!", 1);
	GraphObj_UnAttachObject(gMonster[monster].object, attachment);
	object->type = OBJTYPE_ITEM;
	object->velocity = 0;
	object->objID = OBJID_ITEM + slot;
	object->flags &= ~OBJF_NOPHYSICS;
	gTerrObj[slot] = object;
	gTerrObjData[slot] = item;
	gTerrObjExt[slot] = NULL;
	if (msg->hasExtension) {
		gTerrObjExt[slot] = ObjExt_Create(slot, msg->extension.type);
		memcpy(gTerrObjExt[slot], &msg->extension, sizeof(msg->extension));
	}
	VectorCopy(msg->position, object->position);
	VectorCopy(msg->rotation, object->rotation);
	GraphObj_UpdateMatrix(object);
	Terrain_MoveObject(gTerrain, object, object->position);
	AddOList(object, object->position);
	GraphObj_CalcCollBase(object, object->position);
	gTerrObjN = count;
}

void NetMsg_DETACHITEM(int monster, int attachment, int object)
{
	D6MSG_DETACHITEM *msg;
	int bytes;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_detachitem;
	msg->terrObjN = gTerrObjN;
	msg->monster = monster;
	msg->object = object;
	msg->attachment = attachment;
	msg->item = gTerrObjData[object];
	if (gTerrObjExt[object]) {
		msg->hasExtension = 1;
		memcpy(&msg->extension, gTerrObjExt[object], sizeof(msg->extension));
		bytes = sizeof(*msg);
	} else {
		msg->hasExtension = 0;
		bytes = sizeof(*msg) - sizeof(msg->extension);
	}
	VectorCopy(gTerrObj[object]->position, msg->position);
	VectorCopy(gTerrObj[object]->rotation, msg->rotation);
	Network_Send(0, msg, bytes);
}

void ProcMsgADDOEXT(D6MSG_ADDOEXT *msg)
{
	int item, type, object, i;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	type = msg->extType;
	object = msg->object;
	item = msg->item;
	if (!gTerrObjExt[object])
		gTerrObjExt[object] = ObjExt_Create(object, type);
	if (!type) {
		i = 0;
		while (i < MAX_OEXTITEM && gTerrObjExt[object]->contents.items[i] > 0)
			i++;
		if (i < MAX_OEXTITEM) {
			gTerrObjExt[object]->contents.items[i] = item;
			Vec3_SubVec3Copy(gTerrObj[object]->position, gTerrObj[item]->position,
			    gTerrObjExt[object]->contents.offsets[i]);
		} else
			D6Debug("DEEP6: ADDOBJEXT NUMITEMS OVERFLOW!", 1);
	} else if (type == OEXT_MONSTER) {
		gTerrObjExt[object]->monster.index = item;
		gTerrObjExt[object]->monster.offset[0] = 0;
		gTerrObjExt[object]->monster.offset[2] = 0;
		gTerrObjExt[object]->monster.offset[1] = 140.0f;
	}
}

void NetMsg_ADDOEXT(int object, int item, int type)
{
	D6MSG_ADDOEXT *msg;

	if (gMultiPlayer && !gController)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_addoext;
	msg->object = object;
	msg->item = item;
	msg->extType = type;
	ProcMsgADDOEXT(msg);
	if (!gMultiPlayer)
		return;
	if (NumPlayers() >= 2)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgDELOEXT(D6MSG_DELOEXT *msg)
{
	int count, object, item, i;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	object = msg->object;
	item = msg->item;
	if (gTerrObjExt[object] && !gTerrObjExt[object]->type) {
		for (count = i = 0; i < MAX_OEXTITEM; i++) {
			if (gTerrObjExt[object]->contents.items[i] == item)
				gTerrObjExt[object]->contents.items[i] = 0;
			if (gTerrObjExt[object]->contents.items[i] > 0)
				count++;
		}
		if (!count) {
			GraphObj_HidePolys(gTerrObj[object], 1, 0);
			ObjExt_Free(gTerrObjExt[object]);
			gTerrObjExt[object] = NULL;
		}
	}
}

void NetMsg_DELOEXT(int object, int item)
{
	D6MSG_DELOEXT *msg;

	if (gMultiPlayer && !gController)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_deloext;
	msg->object = object;
	msg->item = item;
	ProcMsgDELOEXT(msg);
	if (!gMultiPlayer)
		return;
	if (NumPlayers() >= 2)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgNEWITEM(D6MSG_NEWITEM *msg)
{
	int count, object, item;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	object = msg->object;
	item = msg->item;
	count = msg->terrObjN;
	if (gTerrObj[object])
		D6Debug("DEEP6: $NET -> NEWITEM gTerrObj[] != NULL", 1);
	LoadItemObject(object, item, msg->position, msg->rotation, 0);
	gTerrObjN = count;
	if (msg->hasExtension) {
		gTerrObjExt[object] = ObjExt_Create(object, msg->extension.type);
		memcpy(gTerrObjExt[object], &msg->extension, sizeof(ObjExt));
	}
}

void NetMsg_NEWITEM(int object)
{
	D6MSG_NEWITEM *msg;
	int bytes;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->terrObjN = gTerrObjN;
	msg->object = object;
	msg->type = D6sys_newitem;
	msg->item = gTerrObjData[object];
	VectorCopy(gTerrObj[object]->position, msg->position);
	VectorCopy(gTerrObj[object]->rotation, msg->rotation);
	if (gTerrObjExt[object]) {
		msg->hasExtension = 1;
		memcpy(&msg->extension, gTerrObjExt[object], sizeof(ObjExt));
		bytes = sizeof(*msg);
	} else {
		msg->hasExtension = 0;
		bytes = sizeof(*msg) - sizeof(msg->extension);
	}
	Network_Send(0, msg, bytes);
}

void ProcMsgNEWPROP(D6MSG_NEWPROP *msg)
{
	int object, prop;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	object = msg->object;
	prop = msg->prop;
	if (gTerrObj[object])
		D6Debug("DEEP6: $NET -> NEWPROP gTerrObj[] != NULL", 1);
	LoadPropObject(object, prop, msg->position, msg->rotation, 0);
}

void NetMsg_NEWPROP(int object)
{
	D6MSG_NEWPROP *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->object = object;
	msg->type = D6sys_newprop;
	msg->prop = gTerrObjData[object];
	VectorCopy(gTerrObj[object]->position, msg->position);
	VectorCopy(gTerrObj[object]->rotation, msg->rotation);
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgDROPITEM(D6MSG_DROPITEM *msg)
{
	int item;
	const void *position;
	ItemSlot entry;

	if (gMultiPlayer && !gController)
		return;
	if (!PlayerInSpoke(gLocalPlayer))
		return;
	item = msg->item;
	position = msg->position;
	if (msg->hasEntry) {
		memcpy(&entry, &msg->entry, sizeof(entry));
		DropItemInTheWorld(item, position, 512, &entry);
	} else
		DropItemInTheWorld(item, position, 512, NULL);
}

void NetMsg_DROPITEM(int item, const vec3_t position, const ItemSlot *entry)
{
	D6MSG_DROPITEM *msg = gSendBuffer;
	int bytes;

	msg->type = D6sys_dropitem;
	msg->item = item;
	VectorCopy(position, msg->position);
	if (entry) {
		if (Item[item].type == ITEMTYPE_GOLD && !entry->quantity)
			return;
		msg->hasEntry = 1;
		memcpy(&msg->entry, entry, sizeof(*entry));
		bytes = sizeof(*msg);
	} else {
		msg->hasEntry = 0;
		bytes = sizeof(*msg) - sizeof(msg->entry);
	}
	if (!gMultiPlayer || gController)
		ProcMsgDROPITEM(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, bytes);
}

void ProcMsgINVCHARGES(D6MSG_INVCHARGES *msg)
{
	int player = msg->player, slot = msg->slot, item = msg->item, charges = msg->charges;

	if (pc[player].owner != gLocalPlayer)
		return;
	if (slot != -1 && charges > 0) {
		if (pc[player].inventory[slot].id == item) {
			pc[player].inventory[slot].quantity = charges;
			pc[player].carryLoad = CarryLoad(&pc[player]);
		}
	}
	gLexiClear = 1;
}

void NetMsg_INVCHARGES(int player, int slot)
{
	D6MSG_INVCHARGES *msg = gSendBuffer;

	msg->player = player;
	msg->slot = slot;
	msg->type = D6sys_invcharges;
	msg->item = pc[player].inventory[slot].id;
	msg->charges = pc[player].inventory[slot].quantity;
	if (pc[player].owner == gLocalPlayer || !gMultiPlayer)
		ProcMsgINVCHARGES(msg);
	else {
		pc[player].carryLoad = CarryLoad(&pc[player]);
		Network_Send(pc[player].owner, msg, sizeof(*msg));
	}
}

void ProcMsgI2ITEM(D6MSG_I2ITEM *msg)
{
	int player = msg->player, slot = msg->slot, oldItem = msg->oldItem;
	int charges, item, spell, ready;

	item = msg->item;
	charges = msg->charges;
	if (slot == -1 || pc[player].inventory[slot].id != oldItem)
		return;
	ItemToInv(&pc[player].inventory[slot], item, ITEMINIT_FULL);
	pc[player].inventory[slot].quantity = charges;
	if (pc[player].owner != gLocalPlayer || gPCReadyMode[player] != ACTION_USE || gPCReadyData[player] != slot)
		return;
	if (pc[player].inventory[slot].enchant.spell > 0) {
		spell = ItemSpell(pc[player].inventory[slot].enchant.spell);
		if (spell != -1) {
			gMonster[player].selectedItem = slot;
			ready = gSpellData[spell].target;
			SetPCReadyMode(player, ACTION_USE, gMonster[player].selectedItem, ready);
			gPartyU[player] = 1;
		}
	} else if (Item[pc[player].inventory[slot].id].usable) {
		gMonster[player].selectedItem = slot;
		SetPCReadyMode(player, ACTION_USE, gMonster[player].selectedItem, 0);
		gPartyU[player] = 1;
	}
	if (gPCaop == player)
		SetActionCursor(player);
}

void NetMsg_I2ITEM(int player, int slot, int item, int charges)
{
	D6MSG_I2ITEM *msg = gSendBuffer;

	msg->type = D6sys_i2item;
	msg->player = player;
	msg->slot = slot;
	msg->oldItem = pc[player].inventory[slot].id;
	msg->item = item;
	msg->charges = charges;
	ProcMsgI2ITEM(msg);
	if (pc[player].owner != gLocalPlayer)
		Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgSWAPWEAPONEQUIP(D6MSG_SWAPWEAP *msg)
{
	int player, item;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->index;
	item = msg->item;
	if (!gMonster[player].active)
		return;
	if (pc[player].owner == gLocalPlayer)
		gLexiClear = 1;
	pc[player].equipment[EQUIP_PRIMARY] = msg->primary;
	pc[player].equipment[EQUIP_ALTERNATE] = msg->alternate;
	ResetWeaponAttach(player, item);
}

void NetMsg_SWAPWEAPONEQUIP(int player, int item)
{
	D6MSG_SWAPWEAP *msg;

	if (pc[player].owner == gLocalPlayer)
		gLexiClear = 1;
	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->index = player;
	msg->type = D6sys_swapweap;
	msg->item = item;
	msg->primary = pc[player].equipment[EQUIP_PRIMARY];
	msg->alternate = pc[player].equipment[EQUIP_ALTERNATE];
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMONSWAPWEAPONEQUIP(D6MSG_MONSWAPWEAP *msg)
{
	int index, item;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	index = msg->index;
	item = msg->item;
	if (gMonster[index].active) {
		gMonster[index].equipment[EQUIP_PRIMARY] = msg->primary;
		gMonster[index].equipment[EQUIP_ALTERNATE] = msg->alternate;
		ResetWeaponAttach(index, item);
	}
}

void NetMsg_MONSWAPWEAPONEQUIP(int index, int item)
{
	D6MSG_MONSWAPWEAP *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->index = index;
	msg->type = D6sys_monswapweap;
	msg->item = item;
	msg->primary = gMonster[index].equipment[EQUIP_PRIMARY];
	msg->alternate = gMonster[index].equipment[EQUIP_ALTERNATE];
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgREQSWAPWEAP(D6MSG_REQSWAPWEAP *msg)
{
	int player;

	if (gMultiPlayer && !gController)
		return;
	player = msg->player;
	if (gMonster[player].active)
		SwapWeaponEquip(player);
}

void NetMsg_REQSWAPWEAP(int player)
{
	D6MSG_REQSWAPWEAP *msg = gSendBuffer;

	msg->type = D6sys_reqswapweap;
	msg->player = player;
	if (!gMultiPlayer || gController)
		ProcMsgREQSWAPWEAP(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgREQUIVER(D6MSG_REQUIVER *msg)
{
	int player;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	if (gMonster[player].active)
		PCReQuiver(player);
}

void NetMsg_REQUIVER(int player)
{
	D6MSG_REQUIVER *msg = gSendBuffer;

	msg->player = player;
	msg->type = D6sys_requiver;
	if (pc[player].owner == gLocalPlayer)
		ProcMsgREQUIVER(msg);
	else
		Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgEQUIPQUIVER(D6MSG_EQUIPQUIVER *msg)
{
	int player;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	if (gMonster[player].active) {
		pc[player].equipment[EQUIP_PRIMARY] = msg->equipment[EQUIP_PRIMARY];
		pc[player].equipment[EQUIP_SECONDARY] = msg->equipment[EQUIP_SECONDARY];
		pc[player].equipment[EQUIP_ALTERNATE] = msg->equipment[EQUIP_ALTERNATE];
		pc[player].equipment[EQUIP_ALTERNATE2] = msg->equipment[EQUIP_ALTERNATE2];
		pc[player].quiver = msg->quiver;
		ResetWeaponAttach(player, msg->item);
	}
}

void NetMsg_EQUIPQUIVER(int player)
{
	int item;
	D6MSG_EQUIPQUIVER *msg;

	item = pc[player].inventory[pc[player].equipment[EQUIP_PRIMARY]].id;
	ResetWeaponAttach(player, item);
	gLexiClear = 1;
	gPartyU[player] = 1;
	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->player = player;
	msg->type = D6sys_equipquiver;
	msg->equipment[EQUIP_PRIMARY] = pc[player].equipment[EQUIP_PRIMARY];
	msg->equipment[EQUIP_SECONDARY] = pc[player].equipment[EQUIP_SECONDARY];
	msg->equipment[EQUIP_ALTERNATE] = pc[player].equipment[EQUIP_ALTERNATE];
	msg->equipment[EQUIP_ALTERNATE2] = pc[player].equipment[EQUIP_ALTERNATE2];
	msg->quiver = pc[player].quiver;
	msg->item = item;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgTORCHLIGHT(D6MSG_TORCHLIGHT *msg)
{
	int player;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	gPCSpellLight[player] = msg->spellLight;
	gPCSpellBrite[player] = msg->spellBrite;
	gPCTorchLight[player] = msg->torchLight;
	gPCTorchBrite[player] = msg->torchBrite;
}

void NetMsg_TORCHLIGHT(int player)
{
	D6MSG_TORCHLIGHT *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->player = player;
	msg->type = D6sys_torchlight;
	msg->spellLight = gPCSpellLight[player];
	msg->spellBrite = gPCSpellBrite[player];
	msg->torchLight = gPCTorchLight[player];
	msg->torchBrite = gPCTorchBrite[player];
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgSPIRITEYE(D6MSG_SPIRITEYE *msg)
{
	int player;

	if (PlayerInSpoke(gLocalPlayer)) {
		player = msg->player;
		gPCSpiritEye[player] = msg->value;
	}
}

void NetMsg_SPIRITEYE(int player)
{
	D6MSG_SPIRITEYE *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_spiriteye;
	msg->player = player;
	msg->value = gPCSpiritEye[player];
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgPCGAMEREG(D6MSG_PCGAMEREG *msg)
{
	int player;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	if (pc[player].owner == gLocalPlayer) {
		pc[player].gameReg = msg->gameReg;
		memcpy(pc[player].gameData, msg->gameData, sizeof(pc[player].gameData));
	}
}

void NetMsg_PCGAMEREG(int player)
{
	D6MSG_PCGAMEREG *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->player = player;
	msg->type = D6sys_pcgamereg;
	msg->gameReg = pc[player].gameReg;
	memcpy(msg->gameData, pc[player].gameData, sizeof(msg->gameData));
	Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgPCQFLAG(D6MSG_PCQFLAG *msg)
{
	int player, value, flag;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	if (pc[player].owner == gLocalPlayer) {
		flag = msg->flag;
		value = msg->value;
		pc[player].questFlags[flag] = value;
	}
}

void NetMsg_PCQFLAG(int player, int flag)
{
	D6MSG_PCQFLAG *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->player = player;
	msg->type = D6sys_pcqflag;
	msg->flag = flag;
	msg->value = pc[player].questFlags[flag];
	Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgGIVEITEMTOPC(D6MSG_GIVEITPC *msg)
{
	ItemSlot entry;
	char name[80], *prefix;
	PC *recipient;
	int item, player, reason, quantity, slot;
	const char *display;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	item = msg->item;
	reason = msg->reason;
	if (pc[player].owner != gLocalPlayer)
		D6Debug("DEEP6: OOPS! GIVEITEMTOPC IS NOT OUR PC!!!", 1);
	if (msg->hasEntry) {
		memcpy(&entry, &msg->entry, sizeof(entry));
		recipient = &pc[player];
		slot = GiveItemToPC(recipient, player, item, ITEMINIT_COPY, &entry, &quantity);
	} else {
		recipient = &pc[player];
		slot = GiveItemToPC(recipient, player, item, ITEMINIT_ROLL, NULL, &quantity);
	}
	if (quantity > 0) {
		if (slot >= 0)
			NetMsg_PCITEM(gPlayerIds[controllerIDidx], player, slot, &pc[player].inventory[slot]);
		switch (reason) {
		case GIVE_FOUND:
		case GIVE_BOUGHT:
		case GIVE_GIFT:
		case GIVE_RETURNED:
			PCTalkX(player, PCTALK_TAKEN, Item[item].alternateName);
			display = pc[player].name;
			sprintf(zStr, combatstr[114], display, quantity);
			QueueCombatMsg(zStr, 2000, COLOR_WHITE);
			break;
		case GIVE_STOLEN:
			gPCStealSlot[player] = 0;
			gPCStealData[player] = quantity;
			gPCStealTime[player] = 5000;
			if (player == gPCaop)
				gLexiClear = 1;
			sprintf(zStr, combatstr[115], pc[player].name, quantity);
			QueueCombatMsg(zStr, 2000, COLOR_WHITE);
			break;
		}
	} else if (slot >= 0) {
		NetMsg_PCITEM(gPlayerIds[controllerIDidx], player, slot, &pc[player].inventory[slot]);
		ItemName(player, item, slot, name);
		if (name[0] == '?')
			prefix = LPrefixString(name + 1);
		else
			prefix = LPrefixString(name);
		switch (reason) {
		case GIVE_RETURNED:
			sprintf(zStr, combatstr[116], pc[player].name, name);
			QueueCombatMsg(zStr, 2000, COLOR_WHITE);
			NetMsg_EQITEM(player, item, slot);
			break;
		case GIVE_FOUND:
		case GIVE_BOUGHT:
		case GIVE_GIFT:
			PCTalkX(player, PCTALK_TAKEN, name);
			break;
		case GIVE_STOLEN:
			gPCStealSlot[player] = slot;
			gPCStealData[player] = item;
			gPCStealTime[player] = 5000;
			if (player == gPCaop)
				gLexiClear = 1;
			sprintf(zStr, combatstr[119], pc[player].name, prefix, name);
			QueueCombatMsg(zStr, 2000, COLOR_WHITE);
			break;
		}
	} else {
		switch (reason) {
		case GIVE_RETURNED:
			display = pc[player].name;
			sprintf(zStr, combatstr[116], display, name);
			QueueCombatMsg(zStr, 2000, COLOR_WHITE);
		case GIVE_FOUND:
		case GIVE_BOUGHT:
		case GIVE_GIFT:
			PCTalk(player, PCTALK_CANTCARRY);
			break;
		case GIVE_STOLEN:
			gPCStealSlot[player] = slot;
			gPCStealData[player] = item;
			gPCStealTime[player] = 5000;
			if (player == gPCaop)
				gLexiClear = 1;
			display = pc[player].name;
			sprintf(zStr, combatstr[121], display);
			QueueCombatMsg(zStr, 2000, COLOR_WHITE);
			break;
		}
	}
}

void NetMsg_GIVEITEMTOPC(int player, int item, int reason, const ItemSlot *entry)
{
	D6MSG_GIVEITPC *msg = gSendBuffer;
	int bytes;

	msg->type = D6sys_giveitpc;
	msg->player = player;
	msg->item = item;
	msg->reason = reason;
	if (entry) {
		msg->hasEntry = 1;
		memcpy(&msg->entry, entry, sizeof(*entry));
		bytes = sizeof(*msg);
	} else {
		msg->hasEntry = 0;
		bytes = sizeof(*msg) - sizeof(msg->entry);
	}
	if (pc[player].owner == gLocalPlayer)
		ProcMsgGIVEITEMTOPC(msg);
	else
		Network_Send(pc[player].owner, msg, bytes);
}

void ProcMsgTAKEITEMFROMPC(D6MSG_TAKEITPC *msg)
{
	int player, item;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	item = msg->item;
	if (pc[player].owner != gLocalPlayer)
		D6Debug("DEEP6: OOPS! TAKEITEMFROMPC IS NOT OUR PC!!!", 1);
	TakeItemFromPC(&pc[player], player, item);
}

void NetMsg_TAKEITEMFROMPC(int player, int item)
{
	D6MSG_TAKEITPC *msg = gSendBuffer;

	msg->player = player;
	msg->item = item;
	msg->type = D6sys_takeitpc;
	if (pc[player].owner == gLocalPlayer)
		ProcMsgTAKEITEMFROMPC(msg);
	else
		Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgDELTERROBJ(D6MSG_DELTERRO *msg)
{
	if (PlayerInSpoke(gLocalPlayer))
		DeleteTerrObject(msg->object);
}

void NetMsg_DELTERROBJ(int object)
{
	D6MSG_DELTERRO *msg = gSendBuffer;

	msg->type = D6sys_delterro;
	msg->object = object;
	ProcMsgDELTERROBJ(msg);
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgREQITEMACK(D6MSG_REQITEMACK *ack)
{
	int player = ack->player;
	int bits = ack->bits, trap = ack->trap, target = ack->target;

	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].timer = ack->timer;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	if (trap >= 0) {
		SetPCReadyMode(player, ACTION_DISARM, trap, 1);
		gPCInspectBits[player] = bits;
		gPCInspectTrap[player] = trap;
		gPCInspectID[player] = target;
		SetBallGlow(player);
		SetActionCursor(player);
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgREQITEM(D6MSG_REQITEM *msg)
{
	D6MSG_REQITEMACK *ack;
	int player = msg->player, target = msg->target, mode = msg->mode;
	int bits, trap, slot;

	gPartyU[player] = 1;
	bits = 0;
	slot = target & 0xffff;
	trap = ExamineTrap(player, target, -1, &bits);
	if (trap == -1)
		OpGetItem(player, slot, mode);
	ack = gSendBuffer;
	ack->type = D6sys_reqitemack;
	ack->player = player;
	ack->bits = bits;
	ack->target = target;
	ack->trap = trap;
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->timer = gMonster[player].timer;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgREQITEMACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_REQITEM(int player, int target, int mode)
{
	D6MSG_REQITEM *msg;

	if (!gTerrObj[target & 0xffff])
		return;
	msg = gSendBuffer;
	gActionLock[player] = 1;
	gPartyU[player] = 1;
	msg->type = D6sys_reqitem;
	msg->target = target;
	msg->player = player;
	msg->mode = mode;
	if (!gMultiPlayer || gController)
		ProcMsgREQITEM(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgPCITEM(D6MSG_PCITEM *msg)
{
	int player;

	player = msg->player;
	memcpy(&pc[player].inventory[msg->slot], &msg->entry, sizeof(ItemSlot));
	pc[player].carryLoad = CarryLoad(&pc[player]);
}

void NetMsg_PCITEM(u32 dest, int player, int slot, const ItemSlot *entry)
{
	D6MSG_PCITEM *msg;

	if (!gMultiPlayer || dest == gLocalPlayer)
		return;
	msg = gSendBuffer;
	msg->player = player;
	msg->type = D6sys_pcitem;
	msg->slot = slot;
	memcpy(&msg->entry, entry, sizeof(*entry));
	Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgDAMITEM(D6MSG_DAMITEM *msg)
{
	int player = msg->player, slot = msg->slot, item = msg->item, condition = msg->condition;

	if (slot != -1 && pc[player].inventory[slot].id == item)
		pc[player].inventory[slot].condition = condition;
}

void NetMsg_DAMITEM(int player, int slot, int item, int condition)
{
	D6MSG_DAMITEM *msg;

	if (!gMultiPlayer || pc[player].owner == gLocalPlayer)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_damitem;
	msg->player = player;
	msg->slot = slot;
	msg->item = item;
	msg->condition = condition;
	Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgPCGOLD(D6MSG_PCGOLD *msg)
{
	int player = msg->player, delta = msg->delta;

	if (pc[player].owner != gLocalPlayer)
		D6Debug("DEEP6: OOPS! PCGOLD PC IS NOT OUR PC!!!", 1);
	if (delta > 0)
		GivePCGold(&pc[player], player, delta);
	else
		TakePCGold(&pc[player], player, abs(delta));
}

void NetMsg_PCGOLD(int player, int delta)
{
	D6MSG_PCGOLD *msg = gSendBuffer;

	msg->player = player;
	msg->delta = delta;
	msg->type = D6sys_pcgold;
	if (pc[player].owner == gLocalPlayer || !gMultiPlayer)
		ProcMsgPCGOLD(msg);
	else
		Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgCHATMSG(D6MSG_CHATMSG *msg)
{
	DisplayLocalMsg(msg->text, -1, msg->player, 0, 0, 0, 0, 0);
}

void NetMsg_CHATMSG(int player, int destination, const char *text)
{
	D6MSG_CHATMSG *msg;
	int len;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_chatmsg;
	msg->player = player;
	len = strlen(text);
	if (len >= NPCMESSAGESIZE) {
		sprintf(zStr, "DEEP6: CHAT NPCMESSAGESIZE EXCEEDED (%dBytes)", len);
		D6Debug(zStr, 1);
		len = NPCMESSAGESIZE - 1;
	}
	strncpy(msg->text, text, len);
	msg->text[len] = 0;
	len += sizeof(*msg) - sizeof(msg->text) + 1;
	Network_Send(destination == -1 ? 0 : pc[destination].owner, msg, len);
}

void ProcMsgNPCBUYACK(D6MSG_NPCBUYACK *ack)
{
	int player = ack->player;

	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].timer = ack->timer;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	if (gPCReadyMode[player] == ACTION_TRADE)
		ScrollShopOption(player, 0);
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgNPCBUYSELL(D6MSG_NPCBUYSELL *msg)
{
	int player = msg->player, npc = msg->npc, slot, sell;
	D6MSG_NPCBUYACK *ack;

	sell = msg->sell;
	slot = msg->slot;
	gMonster[player].target = npc;
	if (sell)
		memcpy(&pc[player].inventory[slot], &msg->entry, sizeof(ItemSlot));
	gPartyU[player] = 1;
	OpBuySellItem(player, npc, sell, slot);
	ack = gSendBuffer;
	ack->player = player;
	ack->type = D6sys_npcbuyack;
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->timer = gMonster[player].timer;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgNPCBUYACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_NPCBUYSELL(int player, int npc, int sell, int slot)
{
	D6MSG_NPCBUYSELL *msg;

	gActionLock[player] = 1;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_npcbuysell;
	msg->player = player;
	msg->npc = npc;
	msg->slot = slot;
	msg->sell = sell;
	if (sell)
		memcpy(&msg->entry, &pc[player].inventory[slot], sizeof(ItemSlot));
	if (!gMultiPlayer || gController)
		ProcMsgNPCBUYSELL(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgNPCTRADE(D6MSG_NPCTRADE *msg)
{
	int player = msg->player, npc = msg->npc;

	if (pc[player].owner != gLocalPlayer)
		D6Debug("DEEP6: OOPS! NPCTRADE PC IS NOT OUR PC!!!", 1);
	if (npc != -1 && gMonster[npc].npc) {
		SetPCReadyMode(player, ACTION_TRADE, npc, 1);
		InitShopOption(player);
	}
}

void NetMsg_NPCTRADE(int player, int npc)
{
	D6MSG_NPCTRADE *msg = gSendBuffer;

	msg->player = player;
	msg->npc = npc;
	msg->type = D6sys_npctrade;
	if (pc[player].owner == gLocalPlayer || !gMultiPlayer)
		ProcMsgNPCTRADE(msg);
	else
		Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgNPCINV(D6MSG_NPCINV *msg)
{
	int npc, slot, item, value, gold;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	npc = msg->npc;
	slot = msg->slot;
	item = msg->item;
	value = msg->value;
	gold = msg->gold;
	if (!(gMonster[npc].npc))
		return;
	if (slot != -1) {
		gMonster[npc].npc->inventory[slot] = item;
		gMonster[npc].npc->itemValues[slot] = value;
	}
	gMonster[npc].npc->gold = gold;
}

void NetMsg_NPCINV(int npc, int slot, int item, int value)
{
	D6MSG_NPCINV *msg;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	if (!(gMonster[npc].npc))
		return;
	msg = gSendBuffer;
	msg->type = D6sys_npcinv;
	msg->npc = npc;
	msg->slot = slot;
	msg->item = item;
	msg->value = value;
	msg->gold = gMonster[npc].npc->gold;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgNPCREGS(D6MSG_NPCREGS *msg)
{
	int npcId = msg->npcId, player = msg->player;

	pc[player].npcRating[npcId] = msg->npcRating;
	pc[player].npcFlags[npcId] = msg->npcFlags;
}

void NetMsg_NPCREGS(int npcId, int player)
{
	D6MSG_NPCREGS *msg;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	if (pc[player].owner == gLocalPlayer)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_npcregs;
	msg->npcId = npcId;
	msg->player = player;
	msg->npcRating = pc[player].npcRating[npcId];
	msg->npcFlags = pc[player].npcFlags[npcId];
	Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgNPCKILLMSGQ(D6MSG_NPCKILLMSGQ *msg)
{
	int npc;

	if (PlayerInSpoke(gLocalPlayer)) {
		npc = msg->npc;
		PurgeNpcMsgQueue(npc, msg->player);
	}
}

void NetMsg_NPCKILLMSGQ(int npc, int player)
{
	D6MSG_NPCKILLMSGQ *msg = gSendBuffer;

	msg->type = D6sys_npckillmsgq;
	msg->npc = npc;
	msg->player = player;
	ProcMsgNPCKILLMSGQ(msg);
	if (!gMultiPlayer)
		return;
	if (NumPlayers() >= 2)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgNPCMDR(D6MSG_NPCMDR *msg)
{
	int i, actor, player, mdr, j, id;
	NPC *npc;

	if (gMultiPlayer && !gController)
		return;
	if (!PlayerInSpoke(gLocalPlayer))
		return;
	actor = msg->npc;
	player = msg->player;
	mdr = msg->mdr;
	id = msg->id;
	if (!ValidMSGID(id) || !gMonster[actor].active || gMonster[actor].status >= STATUS_DEAD)
		return;
	npc = gMonster[actor].npc;
	if (!npc)
		return;
	if (npc->npcActQN >= MAX_ACTQUEUE) {
		for (i = npc->npcActQN - 1; i >= 0; i--) {
			if (npc->npcActQ[i].type == ACT_EXIT || npc->npcActQ[i].type == ACT_ALONE ||
			    npc->npcActQ[i].type == ACT_MSGRETURN || npc->npcActQ[i].type == ACT_REPLY)
				continue;
			if (npc->npcActQ[i].str) {
				free(npc->npcActQ[i].str);
				npc->npcActQ[i].str = NULL;
			}
			npc->npcActQN--;
			for (j = i; j < npc->npcActQN; j++)
				npc->npcActQ[j] = npc->npcActQ[j + 1];
			npc->npcActQ[npc->npcActQN].pc = player;
			npc->npcActQ[npc->npcActQN].type = ACT_MSGRETURN;
			npc->npcActQ[npc->npcActQN].codex = mdr;
			npc->npcActQ[npc->npcActQN].value = 0;
			npc->npcActQ[npc->npcActQN].key = 0;
			npc->npcActQ[npc->npcActQN].str = NULL;
			npc->npcActQN++;
			return;
		}
		return;
	}
	npc->npcActQ[npc->npcActQN].pc = player;
	npc->npcActQ[npc->npcActQN].type = ACT_MSGRETURN;
	npc->npcActQ[npc->npcActQN].codex = mdr;
	npc->npcActQ[npc->npcActQN].value = 0;
	npc->npcActQ[npc->npcActQN].key = 0;
	npc->npcActQ[npc->npcActQN].str = NULL;
	npc->npcActQN++;
}

void NetMsg_NPCMDR(int npc, int player, int mdr, int id)
{
	D6MSG_NPCMDR *msg = gSendBuffer;

	msg->type = D6sys_npcmdr;
	msg->npc = npc;
	msg->player = player;
	msg->mdr = mdr;
	msg->id = id;
	if (!gMultiPlayer || gController)
		ProcMsgNPCMDR(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgNPCMSG(D6MSG_NPCMSG *msg)
{
	NPC *actor;

	if (msg->npc != -1 && (actor = gMonster[msg->npc].npc) != NULL)
		memcpy(actor->link, msg->link, sizeof(msg->link));
	DisplayLocalMsg(msg->text, msg->npc, msg->player, msg->mdr, msg->question,
	    msg->message, msg->id, msg->response);
}

void NetMsg_NPCMSG(int source, const char *text, int npc, int player,
	int mdr, int question, int message, int id, int response)
{
	D6MSG_NPCMSG *msg;
	int i, send, index, peer, length;

	if (gMultiPlayer && !gController)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_npcmsg;
	msg->npc = npc;
	msg->player = player;
	msg->mdr = mdr;
	msg->question = question;
	msg->message = message;
	msg->id = id;
	msg->response = response;
	if (npc != -1)
		memcpy(msg->link, gMonster[npc].npc->link, sizeof(msg->link));
	length = strlen(text);
	if (length >= NPCMESSAGESIZE) {
		sprintf(zStr, "DEEP6: NPC MESSAGESIZE EXCEEDED (%dBytes)", length);
		D6Debug(zStr, 1);
		length = NPCMESSAGESIZE - 1;
	}
	strncpy(msg->text, text, length);
	msg->text[length] = 0;
	length += sizeof(*msg) - sizeof(msg->text) + 1;
	memset(sendFlag, 0, sizeof(sendFlag));
	for (i = 0; i < gPartyN; i++) {
		send = 0;
		index = gPartyI[i];
		if (index == player)
			send = 1;
		if (npc != -1 && gMonster[source].active && gMonster[source].npc &&
		    gMonster[source].npc->link[index])
			send = 1;
		if (send) {
			peer = PlayerIndex(pc[index].owner);
			if (peer == -1)
				D6Debug("DEEP6: NPCMSG PlayerIndex == -1", 1);
			else if (!sendFlag[peer]) {
				if (pc[index].owner == gLocalPlayer)
					ProcMsgNPCMSG(msg);
				else if (gMultiPlayer)
					Network_Send(pc[index].owner, msg, length);
				sendFlag[peer] = 1;
			}
		}
	}
}

void ProcMsgRLOCK(D6MSG_RLOCK *msg)
{
	int player = msg->player;

	PCReply[player].active = 1;
	PCReply[player].actor = msg->npc;
	PCReply[player].reply = msg->mdr;
	PCReply[player].count = msg->question;
	PCReply[player].response = msg->response;
	PCReply[player].top = 0;
	ClearPCLexiReq(player, 1);
}

void NetMsg_RLOCK(int npc, int player, int mdr, int question, int response)
{
	D6MSG_RLOCK *msg = gSendBuffer;

	msg->type = D6sys_rlock;
	msg->player = player;
	msg->npc = npc;
	msg->mdr = mdr;
	msg->response = response;
	msg->question = question;
	ProcMsgRLOCK(msg);
	if (gMultiPlayer && !gController)
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgREPLY(D6MSG_REPLY *msg)
{
	int i, j, messageSlot, textSlot;
	NPC *npc;

	if (gMultiPlayer && !gController)
		D6Err("DEEP6: *ERROR* Non-Controller Received REPLY!");
	npc = gMonster[msg->npc].npc;
	if (npc->npcActQN >= MAX_ACTQUEUE) {
		for (i = npc->npcActQN - 1; i >= 0; --i) {
			if (npc->npcActQ[i].type == ACT_EXIT || npc->npcActQ[i].type == ACT_ALONE ||
			    npc->npcActQ[i].type == ACT_MSGRETURN || npc->npcActQ[i].type == ACT_REPLY)
				continue;
			if (npc->npcActQ[i].str) {
				free(npc->npcActQ[i].str);
				npc->npcActQ[i].str = NULL;
			}
			--npc->npcActQN;
			for (j = i; j < npc->npcActQN; ++j)
				npc->npcActQ[j] = npc->npcActQ[j + 1];
			npc->npcActQ[npc->npcActQN].pc = msg->player;
			npc->npcActQ[npc->npcActQN].type = ACT_REPLY;
			npc->npcActQ[npc->npcActQN].codex = msg->reply;
			npc->npcActQ[npc->npcActQN].value = msg->selection;
			npc->npcActQ[npc->npcActQN].key = msg->response;
			npc->npcActQ[npc->npcActQN].str = NULL;
			++npc->npcActQN;
			return;
		}
		return;
	}

	npc->npcActQ[npc->npcActQN].pc = msg->player;
	npc->npcActQ[npc->npcActQN].type = ACT_REPLY;
	messageSlot = npc->npcActQN;
	npc->npcActQ[messageSlot].codex = msg->reply;
	npc->npcActQ[npc->npcActQN].value = msg->selection;
	npc->npcActQ[npc->npcActQN].key = msg->response;
	textSlot = npc->npcActQN;
	npc->npcActQ[textSlot].str = NULL;
	++npc->npcActQN;
}

void NetMsg_REPLY(int npc, int player, int reply, int selection, int response)
{
	D6MSG_REPLY *msg = gSendBuffer;

	msg->type = D6sys_reply;
	msg->npc = npc;
	msg->player = player;
	msg->reply = reply;
	msg->response = response;
	msg->selection = selection;
	if (!gMultiPlayer || gController)
		ProcMsgREPLY(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgNPCTLK(D6MSG_NPCTLK *msg)
{
	NPC *npc;
	int player, actor;

	if (gMultiPlayer && !gController)
		D6Err("DEEP6: *ERROR* Non-Controller Received TALK!");
	actor = msg->npc;
	npc = gMonster[actor].npc;
	player = msg->player;
	if (npc->npcActQN >= MAX_ACTQUEUE - 1)
		return;
	npc->npcActQ[npc->npcActQN].pc = player;
	npc->npcActQ[npc->npcActQN].type = ACT_TALK;
	npc->npcActQ[npc->npcActQN].value = msg->topic;
	npc->npcActQ[npc->npcActQN].key = msg->key;
	npc->npcActQ[npc->npcActQN].str = D6malloc(82);
	if (!npc->npcActQ[npc->npcActQN].str)
		D6Debug("W&W: Alloc Error on NPCACTQ.STR", 1);
	else
		strcpy(npc->npcActQ[npc->npcActQN].str, msg->text);
	npc->npcActQN++;
}

void NetMsg_NPCTLK(int npc, int player, int topic, int key, const char *text)
{
	D6MSG_NPCTLK *msg = gSendBuffer;

	msg->type = D6sys_npctlk;
	msg->npc = npc;
	msg->player = player;
	msg->topic = topic;
	msg->key = key;
	strcpy(msg->text, text);
	if (!gMultiPlayer || gController)
		ProcMsgNPCTLK(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgADDKEY(D6MSG_ADDKEY *msg)
{
	int player = msg->player, i, j, fresh, key;

	for (i = 0; i < msg->count; i++) {
		key = msg->keys[i];
		fresh = 1;
		for (j = 0; j < pc[player].lexiconN && fresh; j++)
			if (key == abs(pc[player].lexicon[j]))
				fresh = 0;
		if (fresh)
			pc[player].lexicon[pc[player].lexiconN++] = abs(key);
	}
	if (player == gPCaop && gPCReadyMode[player] == ACTION_TALK)
		gLexiClear = 1;
}

void NetMsg_ADDKEY(int npc, int member, int count)
{
	NPC *speaker;
	D6MSG_ADDKEY *msg = gSendBuffer;
	int i, player;

	msg->type = D6sys_addkey;
	msg->count = count;
	for (i = 0; i < count; i++)
		msg->keys[i] = addKey[i];
	for (i = 0; i < gPartyN; i++) {
		player = gPartyI[i];
		if (player != member) {
			if (npc == -1)
				continue;
			speaker = gMonster[npc].npc;
			if (!speaker->link[player])
				continue;
		}
		msg->player = player;
		if (pc[player].owner == gLocalPlayer)
			ProcMsgADDKEY(msg);
		else
			Network_Send(pc[player].owner, msg, offsetof(D6MSG_ADDKEY, keys) + count * sizeof(msg->keys[0]));
	}
}

void ProcMsgNPCBYE(D6MSG_NPCBYE *msg)
{
	int i, j, player, actor;
	NPC *npc;

	if (gMultiPlayer && !gController)
		D6Err("DEEP6: *ERROR* Non-Controller Received BYE!");
	actor = msg->npc;
	player = msg->player;
	npc = gMonster[actor].npc;
	if (!npc->link[player] || npc->leaving[player])
		return;
	if (npc->npcActQN >= MAX_ACTQUEUE) {
		for (i = npc->npcActQN - 1; i >= 0; i--) {
			if (npc->npcActQ[i].type == ACT_EXIT || npc->npcActQ[i].type == ACT_ALONE ||
			    npc->npcActQ[i].type == ACT_MSGRETURN || npc->npcActQ[i].type == ACT_REPLY)
				continue;
			if (npc->npcActQ[i].str) {
				free(npc->npcActQ[i].str);
				npc->npcActQ[i].str = NULL;
			}
			npc->npcActQN--;
			for (j = i; j < npc->npcActQN; j++)
				npc->npcActQ[j] = npc->npcActQ[j + 1];
			npc->leaving[player] = 1;
			npc->npcActQ[npc->npcActQN].pc = msg->player;
			npc->npcActQ[npc->npcActQN].type = ACT_EXIT;
			npc->npcActQ[npc->npcActQN].str = NULL;
			npc->npcActQN++;
			return;
		}
	} else {
		npc->leaving[player] = 1;
		npc->npcActQ[npc->npcActQN].pc = msg->player;
		npc->npcActQ[npc->npcActQN].type = ACT_EXIT;
		npc->npcActQ[npc->npcActQN].str = NULL;
		npc->npcActQN++;
	}
}

void NetMsg_NPCBYE(int npc, int player)
{
	D6MSG_NPCBYE *msg = gSendBuffer;

	msg->type = D6sys_npcbye;
	msg->player = player;
	msg->npc = npc;
	if (!gMultiPlayer || gController)
		ProcMsgNPCBYE(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgNPCADIOS(D6MSG_NPCADIOS *msg)
{
	int npc, player, locked;

	npc = msg->npc;
	player = msg->player;
	if (PCReply[player].active) {
		locked = PCReply[player].actor;
		if (locked == npc)
			ReleaseReplyLock(locked, player, PCReply[player].response);
	}
	gMonster[npc].npc->timer[player] = 1000 * gMonster[npc].npc->seconds;
	gMonster[npc].npc->leaving[player] = 0;
	gMonster[npc].npc->link[player] = 0;
	if (gMonster[npc].target == player && gMonster[npc].npc->enemy != player)
		gMonster[npc].target = -1;
}

void NetMsg_NPCADIOS(int npc, int player)
{
	D6MSG_NPCADIOS *msg = gSendBuffer;

	msg->type = D6sys_npcadios;
	msg->npc = npc;
	msg->player = player;
	ProcMsgNPCADIOS(msg);
	if (gMultiPlayer && pc[player].owner != gLocalPlayer)
		Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgTEXTMSG(D6MSG_TEXTMSG *msg)
{
	if (PlayerInSpoke(gLocalPlayer))
		QueueTextMsg(msg->text, msg->value, COLOR_YELLOW);
}

void NetMsg_TEXTMSG(u32 dest, int text, int value)
{
	D6MSG_TEXTMSG *msg = gSendBuffer;

	msg->type = D6sys_textmsg;
	msg->text = text;
	msg->value = value;
	if (!dest)
		dest = DPID_ALLPLAYERS;
	if (dest == gLocalPlayer || dest == DPID_ALLPLAYERS) {
		ProcMsgTEXTMSG(msg);
		if (dest == gLocalPlayer)
			return;
	}
	if (NumPlayers() > 1)
		Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgCOMBMSG(D6MSG_COMBMSG *msg)
{
	if (PlayerInSpoke(gLocalPlayer))
		QueueCombatMsg(msg->text, msg->duration, (u8)msg->color);
}

void NetMsg_COMBMSG(u32 dest, const char *text, int duration, int color)
{
	D6MSG_COMBMSG *msg = gSendBuffer;
	int bytes;

	msg->type = D6sys_combmsg;
	msg->color = color;
	msg->duration = duration;
	strcpy(msg->text, text);
	bytes = offsetof(D6MSG_COMBMSG, text) + strlen(text) + 1;
	if (!dest)
		dest = DPID_ALLPLAYERS;
	if (dest == gLocalPlayer || dest == DPID_ALLPLAYERS) {
		QueueCombatMsg(text, duration, (u8)color);
		if (dest == gLocalPlayer)
			return;
	}
	if (NumPlayers() > 1)
		Network_Send(dest, msg, bytes);
}

void ProcMsgPCTALK(D6MSG_PCTALK *msg)
{
	if (PlayerInSpoke(gLocalPlayer)) {
		if (msg->text[0])
			PCTalkX(msg->player, msg->key, msg->text);
		else
			PCTalk(msg->player, msg->key);
	}
}

void NetMsg_PCTALK(int player, int key, const char *text)
{
	int bytes;
	D6MSG_PCTALK *msg;

	msg = gSendBuffer;
	msg->type = D6sys_pctalk;
	msg->player = player;
	msg->key = key;
	strcpy(msg->text, text);
	bytes = offsetof(D6MSG_PCTALK, text) + strlen(text) + 1;
	if (pc[player].owner == gLocalPlayer)
		ProcMsgPCTALK(msg);
	else
		Network_Send(pc[player].owner, msg, bytes);
}

void ProcMsgXPOLYS(D6MSG_XPOLYS *msg)
{
	if (!PlayerInSpoke(gLocalPlayer))
		return;
	if (!gTerrObj[msg->object]) {
		D6Debug("DEEP6: XPOLYS TERROBJ == NULL", 1);
		return;
	}
	GraphObj_HidePolys(gTerrObj[msg->object], msg->group, msg->hidden);
}

void NetMsg_XPOLYS(int slot, int group, int hidden)
{
	D6MSG_XPOLYS *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_xpolys;
	msg->object = slot;
	msg->hidden = hidden;
	msg->group = group;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgDOMOUNT(D6MSG_DOMOUNT *msg)
{
	int player, partner, slot;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	player = msg->player;
	partner = msg->partner;
	gMonster[player].mount = msg->mount;
	gMonster[partner].mountSlot = msg->mountSlot;
	slot = msg->slot;
	if (slot != -1)
		memcpy(&gPCMount[slot], &msg->pcMount, sizeof(PCMount));
	if (msg->riding)
		gMonster[player].flags |= MONF_FELL;
	else
		gMonster[player].flags &= ~MONF_FELL;
	if (msg->mounted)
		gMonster[player].flags |= MONF_RIDING;
	else
		gMonster[player].flags &= ~MONF_RIDING;
	gMonster[player].height = msg->playerHeight;
	gMonster[partner].height = msg->partnerHeight;
	gMonster[player].mode = msg->mode;
	gMonster[player].nextMode = msg->nextMode;
	gMonster[player].action = msg->action;
	gMonster[player].animation = msg->animation;
	gMonster[player].object->frame = msg->frame;
	gMonster[player].sequence = msg->sequence;
	memcpy(gMonster[player].queue, msg->queue, sizeof(gMonster[player].queue));
	RemOList(gMonster[player].object, gMonster[player].position);
	VectorCopy(gMonster[player].position, msg->position);
	AddOList(gMonster[player].object, gMonster[player].position);
	GraphObj_CalcCollBase(gMonster[player].object, gMonster[player].position);
}

void NetMsg_DOMOUNT(int player, int partner, int slot)
{
	D6MSG_DOMOUNT *msg;

	if (!gMultiPlayer || !gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->player = player;
	msg->partner = partner;
	msg->type = D6sys_domount;
	msg->riding = (gMonster[player].flags & MONF_FELL) ? 1 : 0;
	msg->mounted = (gMonster[player].flags & MONF_RIDING) ? 1 : 0;
	msg->mount = gMonster[player].mount;
	msg->mountSlot = gMonster[partner].mountSlot;
	msg->slot = slot;
	if (slot != -1)
		memcpy(&msg->pcMount, &gPCMount[slot], sizeof(PCMount));
	msg->playerHeight = gMonster[player].height;
	msg->partnerHeight = gMonster[partner].height;
	msg->mode = gMonster[player].mode;
	msg->nextMode = gMonster[player].nextMode;
	msg->action = gMonster[player].action;
	msg->animation = gMonster[player].animation;
	msg->frame = gMonster[player].object->frame;
	msg->sequence = gMonster[player].sequence;
	memcpy(msg->queue, gMonster[player].queue, sizeof(msg->queue));
	VectorCopy(gMonster[player].position, msg->position);
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMOUNTACK(D6MSG_MOUNTACK *msg)
{
	int player = msg->player;

	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgMOUNT(D6MSG_MOUNT *msg)
{
	int player = msg->player, target = msg->target;
	D6MSG_MOUNTACK *ack;

	gPartyU[player] = 1;
	OpMount(player, target);
	ack = gSendBuffer;
	ack->player = player;
	ack->type = D6sys_mountack;
	if (pc[player].owner == gLocalPlayer)
		ProcMsgMOUNTACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_MOUNT(int player, int target)
{
	D6MSG_MOUNT *msg;

	gActionLock[player] = 1;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_mount;
	msg->target = target;
	msg->player = player;
	if (!gMultiPlayer || gController)
		ProcMsgMOUNT(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgINSPECTACK(D6MSG_INSPECTACK *ack)
{
	int player = ack->player;
	int bits = ack->bits, trap = ack->trap, target = ack->target;

	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	if (trap >= 0) {
		SetPCReadyMode(player, ACTION_DISARM, trap, 1);
		gPCInspectBits[player] = bits;
		gPCInspectTrap[player] = trap;
		gPCInspectID[player] = target;
		SetBallGlow(player);
		SetActionCursor(player);
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgINSPECT(D6MSG_INSPECT *msg)
{
	D6MSG_INSPECTACK *ack;
	int player = msg->player, target = msg->target;
	int bits, trap;

	gPartyU[player] = 1;
	bits = 0;
	trap = ExamineTrap(player, target, -1, &bits);
	ack = gSendBuffer;
	ack->type = D6sys_inspectack;
	ack->player = player;
	ack->bits = bits;
	ack->trap = trap;
	ack->target = target;
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgINSPECTACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_INSPECT(int player, int target)
{
	D6MSG_INSPECT *msg;

	gActionLock[player] = 1;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_inspect;
	msg->target = target;
	msg->player = player;
	if (!gMultiPlayer || gController)
		ProcMsgINSPECT(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgDISARMTRAPACK(D6MSG_DISARMTRAPACK *msg)
{
	int player = msg->player, success = msg->success;

	if (success) {
		gPCDisarmLock[player] = 0;
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgDISARMTRAP(D6MSG_DISARMTRAP *msg)
{
	int player = msg->player, target = msg->target, trap = msg->trap, trip = msg->trip, success;
	D6MSG_DISARMTRAPACK *ack;

	gPartyU[player] = 1;
	if (trip)
		success = SetOffTheTrap(player, target, trap, trip);
	else
		success = DisarmTheTrap(player, target, trap);
	ack = gSendBuffer;
	ack->player = player;
	ack->success = success;
	ack->type = D6sys_disarmtrapack;
	if (pc[player].owner == gLocalPlayer)
		ProcMsgDISARMTRAPACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_DISARMTRAP(int player, int target, int trap, int trip)
{
	D6MSG_DISARMTRAP *msg;

	gActionLock[player] = 1;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_disarmtrap;
	msg->player = player;
	msg->target = target;
	msg->trap = trap;
	msg->trip = trip;
	if (!gMultiPlayer || gController)
		ProcMsgDISARMTRAP(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgHITSWACK(D6MSG_HITSWACK *ack)
{
	int player = ack->player, slot = ack->slot;
	int bits = ack->bits, trap = ack->trap, target = ack->target;

	if (slot != -1)
		memcpy(&pc[player].inventory[slot], &ack->entry, sizeof(ack->entry));
	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	if (gPCReadyMode[player] == ACTION_USE && !pc[player].inventory[slot].id) {
		pc[player].carryLoad = CarryLoad(&pc[player]);
		gMonster[player].selectedItem = -1;
		gPCReadyData[player] = -1;
		SetPCReadyMode(player, ACTION_FIGHT, 0, 1);
		SetBallGlow(player);
		SetActionCursor(player);
	}
	if (trap >= 0) {
		SetPCReadyMode(player, ACTION_DISARM, trap, 1);
		gPCInspectBits[player] = bits;
		gPCInspectTrap[player] = trap;
		gPCInspectID[player] = target;
		SetBallGlow(player);
		SetActionCursor(player);
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgHITSW(D6MSG_HITSW *msg)
{
	D6MSG_HITSWACK *ack;
	int player = msg->player, target = msg->target, selection, mode;
	int slot, bits, trap;

	mode = msg->readyMode;
	selection = msg->readyData;
	gPCReadyMode[player] = mode;
	gPCReadyData[player] = selection;
	slot = -1;
	if (mode == ACTION_USE)
		slot = selection;
	if (slot != -1)
		memcpy(&pc[player].inventory[slot], &msg->entry, sizeof(ItemSlot));
	gPartyU[player] = 1;
	bits = 0;
	trap = -1;
	if (!(target & TARGET_BSPENTITY))
		trap = ExamineTrap(player, target, slot, &bits);
	if (trap == -1)
		HitTheSwitch(player, target, slot, 0);
	ack = gSendBuffer;
	ack->type = D6sys_hitswack;
	ack->player = player;
	ack->slot = slot;
	ack->bits = bits;
	ack->target = target;
	ack->trap = trap;
	if (slot != -1)
		memcpy(&ack->entry, &pc[player].inventory[slot], sizeof(ack->entry));
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgHITSWACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_HITSW(int player, int target)
{
	D6MSG_HITSW *msg;
	int slot;

	gActionLock[player] = 1;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_hitsw;
	msg->player = player;
	msg->target = target;
	msg->readyMode = gPCReadyMode[player];
	msg->readyData = gPCReadyData[player];
	slot = -1;
	if (gPCReadyMode[player] == ACTION_USE)
		slot = gPCReadyData[player];
	if (slot != -1)
		memcpy(&msg->entry, &pc[player].inventory[slot], sizeof(ItemSlot));
	if (!gMultiPlayer || gController)
		ProcMsgHITSW(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgSMASHACK(D6MSG_SMASHACK *ack)
{
	int player = ack->player;
	int bits = ack->bits, trap = ack->trap, target = ack->target;

	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	if (trap >= 0) {
		SetPCReadyMode(player, ACTION_DISARM, trap, 1);
		gPCInspectBits[player] = bits;
		gPCInspectTrap[player] = trap;
		gPCInspectID[player] = target;
		SetBallGlow(player);
		SetActionCursor(player);
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgSMASH(D6MSG_SMASH *msg)
{
	D6MSG_SMASHACK *ack;
	int player = msg->player, target = msg->target;
	int bits, trap;

	gPartyU[player] = 1;
	bits = 0;
	trap = -1;
	if (!(target & TARGET_BSPENTITY))
		trap = ExamineTrap(player, target, -1, &bits);
	if (trap == -1)
		SmashTheCrate(player, target);
	ack = gSendBuffer;
	ack->type = D6sys_smashack;
	ack->player = player;
	ack->bits = bits;
	ack->trap = trap;
	ack->target = target;
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgSMASHACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_SMASH(int player, int target)
{
	D6MSG_SMASH *msg;

	gActionLock[player] = 1;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_smash;
	msg->target = target;
	msg->player = player;
	if (!gMultiPlayer || gController)
		ProcMsgSMASH(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgFOUNTAINACK(D6MSG_FOUNTAINACK *ack)
{
	int player = ack->player;

	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgFOUNTAIN(D6MSG_FOUNTAIN *msg)
{
	D6MSG_FOUNTAINACK *ack;
	int player = msg->player, target = msg->target;

	gPartyU[player] = 1;
	FountainDrink(player, target);
	ack = gSendBuffer;
	ack->player = player;
	ack->type = D6sys_fountainack;
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgFOUNTAINACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_FOUNTAIN(int player, int target)
{
	D6MSG_FOUNTAIN *msg;

	gActionLock[player] = 1;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_fountain;
	msg->target = target;
	msg->player = player;
	if (!gMultiPlayer || gController)
		ProcMsgFOUNTAIN(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgLATCHPROPACK(D6MSG_LATCHPROPACK *ack)
{
	int player = ack->player;
	u32 replacement = ack->latch, handle = gPCLatchProp[player];
	unsigned index;

	if (handle) {
		index = handle & OBJID_INDEX;
		if (handle & OBJID_PROP) {
			if (gTerrObj[index])
				gTerrObj[index]->flags &= ~OBJF_LATCHED;
		} else if ((handle & OBJID_MONSTER) && gMonster[index].active)
			gMonster[index].flags &= ~MONF_LATCHED;
	}
	gPCLatchProp[player] = replacement;
	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgLATCHPROP(D6MSG_LATCHPROP *msg)
{
	D6MSG_LATCHPROPACK *ack;
	int player = msg->player, target = msg->target;

	gPartyU[player] = 1;
	OpLatchProp(player, target);
	ack = gSendBuffer;
	ack->type = D6sys_latchpropack;
	ack->player = player;
	ack->latch = gPCLatchProp[player];
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgLATCHPROPACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_LATCHPROP(int player, int target)
{
	D6MSG_LATCHPROP *msg;

	gActionLock[player] = 1;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_latchprop;
	msg->target = target;
	msg->player = player;
	if (!gMultiPlayer || gController)
		ProcMsgLATCHPROP(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgPCLATCH(D6MSG_PCLATCH *msg)
{
	int player = msg->player;
	u32 handle = gPCLatchProp[player];
	unsigned index;

	if (handle) {
		index = handle & OBJID_INDEX;
		if (handle & OBJID_PROP) {
			if (gTerrObj[index])
				gTerrObj[index]->flags &= ~OBJF_LATCHED;
		} else if ((handle & OBJID_MONSTER) && gMonster[index].active)
			gMonster[index].flags &= ~MONF_LATCHED;
	}
	gPCLatchProp[player] = 0;
	gLexiClear = 1;
}

void NetMsg_PCLATCH(int player)
{
	D6MSG_PCLATCH *msg = gSendBuffer;

	msg->player = player;
	msg->type = D6sys_pclatch;
	ProcMsgPCLATCH(msg);
	if (gMultiPlayer) {
		if (!gController)
			Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
		if (pc[player].owner != gLocalPlayer)
			Network_Send(pc[player].owner, msg, sizeof(*msg));
	}
}

void ProcMsgPCORDERS(D6MSG_PCORDERS *msg)
{
	int player = msg->player;

	memcpy(&gPCOrders[player], &msg->orders, sizeof(Order));
	gMonster[player].path.timer = 0;
}

void NetMsg_PCORDERS(int player)
{
	D6MSG_PCORDERS *msg;

	if (!gMultiPlayer)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_pcorders;
	msg->player = player;
	gMonster[player].path.timer = 0;
	memcpy(&msg->orders, &gPCOrders[player], sizeof(Order));
	if (!gController)
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
	if (pc[player].owner != gLocalPlayer)
		Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgGIVEACK(D6MSG_GIVEACK *ack)
{
	int player = ack->player, slot = ack->slot;

	memcpy(&pc[player].inventory[slot], &ack->entry, sizeof(ack->entry));
	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].timer = ack->timer;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	if (gPCReadyMode[player] == ACTION_GIVE && !pc[player].inventory[slot].id) {
		pc[player].carryLoad = CarryLoad(&pc[player]);
		gMonster[player].selectedItem = -1;
		gPCReadyData[player] = -1;
		SetPCReadyMode(player, ACTION_FIGHT, 0, 1);
		SetBallGlow(player);
		SetActionCursor(player);
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void ProcMsgGIVEITEM(D6MSG_GIVEITEM *msg)
{
	int player = msg->player, target = msg->target, slot;
	D6MSG_GIVEACK *ack;

	gMonster[player].target = target;
	slot = msg->slot;
	memcpy(&pc[player].inventory[slot], &msg->entry, sizeof(ItemSlot));
	gMonster[player].selectedItem = slot;
	gPartyU[player] = 1;
	OpGiveItem(player, target, slot);
	ack = gSendBuffer;
	ack->type = D6sys_giveack;
	ack->player = player;
	ack->slot = slot;
	memcpy(&ack->entry, &pc[player].inventory[slot], sizeof(ack->entry));
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->timer = gMonster[player].timer;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgGIVEACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void NetMsg_GIVEITEM(int giver, int recipient, int slot)
{
	D6MSG_GIVEITEM *msg;

	gActionLock[giver] = 1;
	gPartyU[giver] = 1;
	msg = gSendBuffer;
	msg->slot = slot;
	msg->player = giver;
	msg->target = recipient;
	msg->type = D6sys_giveitem;
	memcpy(&msg->entry, &pc[giver].inventory[slot], sizeof(ItemSlot));
	if (!gMultiPlayer || gController)
		ProcMsgGIVEITEM(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgUSEACK(D6MSG_USEACK *ack)
{
	int player = ack->player;
	int slot = ack->slot;

	memcpy(&pc[player].inventory[slot], &ack->entry, sizeof(ack->entry));
	gMonster[player].fatigue = ack->fatigue;
	pc[player].fatigue = ack->fatigue;
	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].timer = ack->timer;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));

	if (gPCReadyMode[player] == ACTION_USE && !pc[player].inventory[slot].id) {
		pc[player].carryLoad = CarryLoad(&pc[player]);
		gMonster[player].selectedItem = -1;
		gPCReadyData[player] = -1;
		SetPCReadyMode(player, ACTION_FIGHT, 0, 1);
		SetBallGlow(player);
		SetActionCursor(player);
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void NetMsg_USEACK(int player, int slot)
{
	D6MSG_USEACK *ack = gSendBuffer;

	ack->player = player;
	ack->type = D6sys_useack;
	ack->slot = slot;
	ack->fatigue = gMonster[player].fatigue;
	memcpy(&ack->entry, &pc[player].inventory[slot], sizeof(ack->entry));
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->timer = gMonster[player].timer;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgUSEACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void ProcMsgUSEITEM(D6MSG_USEITEM *msg)
{
	int player = msg->player, target = msg->target, slot, option;

	gMonster[player].target = target;
	slot = msg->slot;
	option = msg->option;
	memcpy(&pc[player].inventory[slot], &msg->entry, sizeof(ItemSlot));
	PCActionQ[player].action = ACTION_USE;
	PCActionQ[player].value = slot;
	PCActionQ[player].target = target;
	PCActionQ[player].option = option;
}

void NetMsg_USEITEM(int player, int target, int slot)
{
	D6MSG_USEITEM *msg;

	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_useitem;
	msg->slot = slot;
	msg->player = player;
	msg->target = target;
	msg->option = 0;
	memcpy(&msg->entry, &pc[player].inventory[slot], sizeof(ItemSlot));
	if (!gMultiPlayer || gController)
		ProcMsgUSEITEM(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgSPELLACK(D6MSG_SPELLACK *ack)
{
	int player = ack->player;
	int selection;

	memcpy(pc[player].mana, ack->mana, sizeof(ack->mana));
	gMonster[player].fatigue = ack->fatigue;
	pc[player].fatigue = ack->fatigue;
	gMonster[player].phaseAdjustment = ack->phaseAdjustment;
	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].timer = ack->timer;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));

	if (gPCReadyMode[player] == ACTION_SPELL) {
		selection = gPCReadyData[player];
		if (pc[player].mana[gSpellData[selection].school] <= 0) {
			AdvanceSpellMemory(player, 1);
			if (selection == gPCReadyData[player]) {
				SetPCReadyMode(player, ACTION_FIGHT, 0, 1);
				SetBallGlow(player);
				SetActionCursor(player);
			}
		}
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void NetMsg_SPELLACK(int player)
{
	D6MSG_SPELLACK *ack = gSendBuffer;

	ack->player = player;
	ack->type = D6sys_spellack;
	ack->fatigue = gMonster[player].fatigue;
	ack->phaseAdjustment = gMonster[player].phaseAdjustment;
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->timer = gMonster[player].timer;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	memcpy(ack->mana, pc[player].mana, sizeof(ack->mana));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgSPELLACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void ProcMsgSPELL(D6MSG_SPELL *msg)
{
	int player = msg->player, target = msg->target, option = msg->option;

	gMonster[player].target = target;
	PCActionQ[player].action = ACTION_SPELL;
	PCActionQ[player].target = target;
	PCActionQ[player].value = msg->value;
	PCActionQ[player].option = option;
}

void NetMsg_SPELL(int player, int target, int spell)
{
	D6MSG_SPELL *msg;

	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->player = player;
	msg->value = spell;
	msg->type = D6sys_spell;
	msg->target = target;
	msg->option = pc[player].orderOps.option[OPTION_SPELL];
	if (!gMultiPlayer || gController)
		ProcMsgSPELL(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgCHESTSPELLACK(D6MSG_CHESTSPELLACK *ack)
{
	int player = ack->player;
	int selection;

	memcpy(pc[player].mana, ack->mana, sizeof(ack->mana));
	gMonster[player].fatigue = ack->fatigue;
	pc[player].fatigue = ack->fatigue;
	gMonster[player].phaseAdjustment = ack->phaseAdjustment;
	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].timer = ack->timer;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));

	if (gPCReadyMode[player] == ACTION_SPELL) {
		selection = gPCReadyData[player];
		if (pc[player].mana[gSpellData[selection].school] <= 0) {
			AdvanceSpellMemory(player, 1);
			if (selection == gPCReadyData[player]) {
				SetPCReadyMode(player, ACTION_FIGHT, 0, 1);
				SetBallGlow(player);
				SetActionCursor(player);
			}
		}
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void NetMsg_CHESTSPELLACK(int player)
{
	D6MSG_CHESTSPELLACK *ack = gSendBuffer;

	ack->player = player;
	ack->type = D6sys_chestspellack;
	ack->fatigue = gMonster[player].fatigue;
	ack->phaseAdjustment = gMonster[player].phaseAdjustment;
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->timer = gMonster[player].timer;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	memcpy(ack->mana, pc[player].mana, sizeof(ack->mana));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgCHESTSPELLACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void ProcMsgCHESTSPELL(D6MSG_CHESTSPELL *msg)
{
	int player = msg->player, chest = msg->target;

	PCActionQ[player].action = -1;
	gMonster[player].selectedSpell = msg->spell;
	gPartyU[player] = 1;
	OpSpell(player, chest);
	NetMsg_CHESTSPELLACK(player);
}

void NetMsg_CHESTSPELL(int player, int chest, int spell)
{
	D6MSG_CHESTSPELL *msg;

	if (gMonster[player].mode != MODE_READY && gMonster[player].mode != MODE_MOVE)
		return;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->type = D6sys_chestspell;
	msg->player = player;
	msg->target = chest;
	msg->spell = spell;
	if (!gMultiPlayer || gController)
		ProcMsgCHESTSPELL(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgCHESTUSEACK(D6MSG_CHESTUSEACK *ack)
{
	int player = ack->player;
	int slot = ack->slot;

	memcpy(&pc[player].inventory[slot], &ack->entry, sizeof(ack->entry));
	gMonster[player].fatigue = ack->fatigue;
	pc[player].fatigue = ack->fatigue;
	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].timer = ack->timer;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));

	if (gPCReadyMode[player] == ACTION_USE && !pc[player].inventory[slot].id) {
		pc[player].carryLoad = CarryLoad(&pc[player]);
		gMonster[player].selectedItem = -1;
		gPCReadyData[player] = -1;
		SetPCReadyMode(player, ACTION_FIGHT, 0, 1);
		SetBallGlow(player);
		SetActionCursor(player);
	}
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void NetMsg_CHESTUSEACK(int player, int slot)
{
	D6MSG_CHESTUSEACK *ack = gSendBuffer;

	ack->player = player;
	ack->type = D6sys_chestuseack;
	ack->slot = slot;
	ack->fatigue = gMonster[player].fatigue;
	memcpy(&ack->entry, &pc[player].inventory[slot], sizeof(ack->entry));
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->timer = gMonster[player].timer;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgCHESTUSEACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void ProcMsgCHESTUSE(D6MSG_CHESTUSE *msg)
{
	int player = msg->player, chest = msg->target, slot;

	PCActionQ[player].action = -1;
	slot = msg->slot;
	gMonster[player].selectedItem = slot;
	memcpy(&pc[player].inventory[slot], &msg->entry, sizeof(ItemSlot));
	gPartyU[player] = 1;
	OpUse(player, chest);
	NetMsg_CHESTUSEACK(player, slot);
}

void NetMsg_CHESTUSE(int player, int chest, int slot)
{
	D6MSG_CHESTUSE *msg;

	if (gMonster[player].mode && gMonster[player].mode != MODE_MOVE)
		return;
	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->slot = slot;
	msg->player = player;
	msg->target = chest;
	msg->type = D6sys_chestuse;
	memcpy(&msg->entry, &pc[player].inventory[slot], sizeof(ItemSlot));
	if (!gMultiPlayer || gController)
		ProcMsgCHESTUSE(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgFIGHTACK(D6MSG_FIGHTACK *ack)
{
	int player = ack->player;

	gMonster[player].attackFlags = ack->attackFlags;
	gMonster[player].fatigue = ack->fatigue;
	pc[player].fatigue = gMonster[player].fatigue;
	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].timer = ack->timer;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void NetMsg_FIGHTACK(int player)
{
	D6MSG_FIGHTACK *ack = gSendBuffer;

	ack->player = player;
	ack->type = D6sys_fightack;
	ack->fatigue = gMonster[player].fatigue;
	ack->attackFlags = gMonster[player].attackFlags;
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->timer = gMonster[player].timer;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgFIGHTACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void ProcMsgFIGHT(D6MSG_FIGHT *msg)
{
	int target, player, option;

	player = msg->player;
	target = msg->target;
	option = msg->option;
	gMonster[player].target = target;
	PCActionQ[player].action = ACTION_FIGHT;
	PCActionQ[player].target = target;
	PCActionQ[player].value = 0;
	PCActionQ[player].option = option;
}

void NetMsg_FIGHT(int player, int target)
{
	D6MSG_FIGHT *msg;

	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->player = player;
	msg->target = target;
	msg->type = D6sys_fight;
	msg->option = pc[player].orderOps.option[OPTION_FIGHT];
	if (!gMultiPlayer || gController)
		ProcMsgFIGHT(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgVBITE(D6MSG_VBITE *msg)
{
	int target, player, option;

	player = msg->player;
	target = msg->target;
	option = msg->option;
	gMonster[player].target = target;
	PCActionQ[player].action = ACTION_BITE;
	PCActionQ[player].target = target;
	PCActionQ[player].value = 0;
	PCActionQ[player].option = option;
}

void NetMsg_VBITE(int player, int target)
{
	D6MSG_VBITE *msg;

	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->player = player;
	msg->target = target;
	msg->type = D6sys_vbite;
	msg->option = pc[player].orderOps.option[OPTION_SPECOP];
	if (!gMultiPlayer || gController)
		ProcMsgVBITE(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgHIDE(D6MSG_HIDE *msg)
{
	int player = msg->player;

	gMonster[player].target = player;
	PCActionQ[player].action = ACTION_HIDE;
	PCActionQ[player].target = player;
	PCActionQ[player].value = 0;
	PCActionQ[player].option = 0;
}

void NetMsg_HIDE(int player)
{
	D6MSG_HIDE *msg;

	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->player = player;
	msg->target = player;
	msg->type = D6sys_hide;
	msg->option = 0;
	if (!gMultiPlayer || gController)
		ProcMsgHIDE(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgSPECOP(D6MSG_SPECOP *msg)
{
	int player, target, value, option;

	player = msg->player;
	target = msg->target;
	gMonster[player].target = target;
	value = msg->value;
	option = msg->option;
	PCActionQ[player].action = ACTION_SPECOP;
	PCActionQ[player].target = target;
	PCActionQ[player].value = value;
	PCActionQ[player].option = option;
}

void NetMsg_SPECOP(int player, int target, int op)
{
	D6MSG_SPECOP *msg;

	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->player = player;
	msg->value = op;
	msg->type = D6sys_hide;
	msg->target = target;
	msg->option = pc[player].orderOps.option[OPTION_SPECOP];
	if (!gMultiPlayer || gController)
		ProcMsgSPECOP(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgSTEALACK(D6MSG_STEALACK *ack)
{
	int player = ack->player;

	gMonster[player].fatigue = ack->fatigue;
	pc[player].fatigue = gMonster[player].fatigue;
	gMonster[player].mode = ack->mode;
	gMonster[player].nextMode = ack->nextMode;
	gMonster[player].action = ack->action;
	gMonster[player].animation = ack->animation;
	gMonster[player].timer = ack->timer;
	gMonster[player].object->frame = ack->frame;
	gMonster[player].sequence = ack->sequence;
	memcpy(gMonster[player].queue, ack->queue, sizeof(gMonster[player].queue));
	gActionLock[player] = 0;
	gLexiClear = 1;
	gPartyU[player] = 1;
}

void NetMsg_STEALACK(int player)
{
	D6MSG_STEALACK *ack = gSendBuffer;

	ack->player = player;
	ack->type = D6sys_stealack;
	ack->fatigue = gMonster[player].fatigue;
	ack->mode = gMonster[player].mode;
	ack->nextMode = gMonster[player].nextMode;
	ack->action = gMonster[player].action;
	ack->animation = gMonster[player].animation;
	ack->timer = gMonster[player].timer;
	ack->frame = gMonster[player].object->frame;
	ack->sequence = gMonster[player].sequence;
	memcpy(ack->queue, gMonster[player].queue, sizeof(ack->queue));
	if (pc[player].owner == gLocalPlayer)
		ProcMsgSTEALACK(ack);
	else
		Network_Send(pc[player].owner, ack, sizeof(*ack));
}

void ProcMsgSTEAL(D6MSG_STEAL *msg)
{
	int target, player, option;

	player = msg->player;
	target = msg->target;
	option = msg->option;
	gMonster[player].target = target;
	PCActionQ[player].action = ACTION_STEAL;
	PCActionQ[player].target = target;
	PCActionQ[player].value = 0;
	PCActionQ[player].option = option;
}

void NetMsg_STEAL(int player, int target)
{
	D6MSG_STEAL *msg;

	gPartyU[player] = 1;
	msg = gSendBuffer;
	msg->player = player;
	msg->target = target;
	msg->type = D6sys_steal;
	msg->option = 0;
	if (!gMultiPlayer || gController)
		ProcMsgSTEAL(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void LoadNetManToMan(int index, NetMan *man)
{
	Monster *actor = &gMonster[index];
	int previous = actor->status;

	actor->currentHP = man->currentHP;
	actor->maxHP = man->maxHP;
	actor->fatigue = man->fatigue;
	actor->attack = man->attack;
	actor->parry = man->parry;
	actor->armor = man->armor;
	actor->shield = man->shield;
	actor->status = man->status;
	actor->phaseTime = man->phaseTime;
	memcpy(actor->affliction, man->affliction, sizeof(man->affliction));
	actor->mode = man->mode;
	actor->nextMode = man->nextMode;
	actor->action = man->action;
	actor->animation = man->animation;
	actor->timer = man->timer;
	if (actor->object) {
		actor->object->frame = man->frame;
		if (previous >= STATUS_DEAD && actor->status < STATUS_DEAD)
			SetMonsterShadow(index);
	}
	actor->sequence = man->sequence;
	memcpy(actor->queue, man->queue, sizeof(man->queue));
	actor->floor = man->floor;
	actor->sinkTimer = man->sinkTimer;
	actor->removeTimer = man->removeTimer;
	actor->spellCycle = man->spellCycle;
	actor->movement = man->movement;
	actor->count = man->count;
	memcpy(actor->effect, man->effect, sizeof(man->effect));
	memcpy(actor->strength, man->strength, sizeof(man->strength));
	memcpy(actor->duration, man->duration, sizeof(man->duration));
	actor->hitMod = man->hitMod;
	actor->dodgeMod = man->dodgeMod;
	actor->armorMod = man->armorMod;
	actor->damageMod = man->damageMod;
	actor->attractMod = man->attractMod;
	actor->speedMod = man->speedMod;
	actor->enchantFlags = man->enchantFlags;
	actor->attackFlags = man->attackFlags;
	actor->form = man->form;
	actor->fadeLevel = man->fadeLevel;
	actor->fadeDir = man->fadeDir;
	actor->fadeGoal = man->fadeGoal;
	actor->fadeTimer = man->fadeTimer;
	actor->fadeDelay = man->fadeDelay;
	actor->baseAir = man->baseAir;
	actor->baseMaxAir = man->baseMaxAir;
	actor->currentAir = man->currentAir;
	actor->maxAir = man->maxAir;
	actor->breathDelay = man->breathDelay;
	if (index < MAX_PLAYERS) {
		LoadMonsterToPC(index);
		memcpy(pc[index].mana, man->mana, sizeof(man->mana));
	} else
		memcpy(actor->mana, man->mana, sizeof(man->mana));
}

void LoadManToNetMan(NetMan *man, int index)
{
	const Monster *actor = &gMonster[index];

	memset(man, 0, sizeof(*man));
	man->currentHP = actor->currentHP;
	man->maxHP = actor->maxHP;
	man->fatigue = actor->fatigue;
	man->attack = actor->attack;
	man->parry = actor->parry;
	man->armor = actor->armor;
	man->shield = actor->shield;
	man->status = actor->status;
	man->phaseTime = actor->phaseTime;
	memcpy(man->affliction, actor->affliction, sizeof(man->affliction));
	man->mode = actor->mode;
	man->nextMode = actor->nextMode;
	man->action = actor->action;
	man->animation = actor->animation;
	man->timer = actor->timer;
	if (actor->object)
		man->frame = actor->object->frame;
	else
		man->frame = 0;
	man->sequence = actor->sequence;
	memcpy(man->queue, actor->queue, sizeof(man->queue));
	man->floor = actor->floor;
	man->sinkTimer = actor->sinkTimer;
	man->removeTimer = actor->removeTimer;
	man->spellCycle = actor->spellCycle;
	man->movement = actor->movement;
	man->count = actor->count;
	memcpy(man->effect, actor->effect, sizeof(man->effect));
	memcpy(man->strength, actor->strength, sizeof(man->strength));
	memcpy(man->duration, actor->duration, sizeof(man->duration));
	man->hitMod = actor->hitMod;
	man->dodgeMod = actor->dodgeMod;
	man->armorMod = actor->armorMod;
	man->damageMod = actor->damageMod;
	man->attractMod = actor->attractMod;
	man->speedMod = actor->speedMod;
	man->enchantFlags = actor->enchantFlags;
	man->attackFlags = actor->attackFlags;
	man->form = actor->form;
	man->fadeLevel = actor->fadeLevel;
	man->fadeDir = actor->fadeDir;
	man->fadeGoal = actor->fadeGoal;
	man->fadeTimer = actor->fadeTimer;
	man->fadeDelay = actor->fadeDelay;
	man->baseAir = actor->baseAir;
	man->baseMaxAir = actor->baseMaxAir;
	man->currentAir = actor->currentAir;
	man->maxAir = actor->maxAir;
	man->breathDelay = actor->breathDelay;
	if (index < MAX_PLAYERS)
		memcpy(man->mana, pc[index].mana, sizeof(man->mana));
	else
		memcpy(man->mana, actor->mana, sizeof(man->mana));
}

void LoadNetPCToPC(PC *player, NetPC *netpc)
{
	int i;

	player->owner = netpc->owner;
	player->rosterSlot = netpc->rosterSlot;
	strcpy(player->name, netpc->name);
	player->gender = netpc->gender;
	player->clan = netpc->clan;
	player->role = netpc->role;
	memcpy(player->ability, netpc->ability, sizeof(netpc->ability));
	memcpy(player->adjustedResist, netpc->adjustedResist, sizeof(netpc->adjustedResist));
	player->count = netpc->count;
	memcpy(player->effect, netpc->effect, sizeof(netpc->effect));
	memcpy(player->strength, netpc->strength, sizeof(netpc->strength));
	memcpy(player->duration, netpc->duration, sizeof(netpc->duration));
	player->luck = netpc->luck;
	player->alignment = netpc->alignment;
	player->alignType = netpc->alignType;
	player->currentHP = netpc->currentHP;
	player->maxHP = netpc->maxHP;
	player->capacity = netpc->capacity;
	player->carryLoad = netpc->carryLoad;
	player->weight = netpc->weight;
	player->height = netpc->height;
	player->maxFatigue = netpc->maxFatigue;
	player->fatigue = netpc->fatigue;
	player->gold = netpc->gold;
	player->age = netpc->age;
	player->experience = netpc->experience;
	player->nextLevelExp = netpc->nextLevelExp;
	player->level = netpc->level;
	player->unk_011A = netpc->unk_0108;
	player->attack = netpc->attack;
	player->parry = netpc->parry;
	player->armor = netpc->armor;
	player->armorRating = netpc->armorRating;
	player->shield = netpc->shield;
	player->rampUp = netpc->rampUp;
	player->model = netpc->model;
	player->portrait = netpc->portrait;
	player->face = netpc->face;
	player->shortHair = netpc->shortHair;
	player->unk_0138 = netpc->unk_0120;
	memcpy(player->skills, netpc->skills, sizeof(netpc->skills));
	player->status = netpc->status;
	memcpy(player->affliction, netpc->affliction, sizeof(netpc->affliction));
	memcpy(player->mana, netpc->mana, sizeof(netpc->mana));
	memcpy(player->maxMana, netpc->maxMana, sizeof(netpc->maxMana));
	memcpy(player->known, netpc->known, sizeof(netpc->known));
	memcpy(player->trait, netpc->trait, sizeof(netpc->trait));
	for (i = 0; i < INVENTORY_NUMOF; i++) {
		player->inventory[i].id = netpc->inventory[i].id;
		player->inventory[i].condition = netpc->inventory[i].condition;
		player->inventory[i].quantity = netpc->inventory[i].quantity;
		player->inventory[i].flags = netpc->inventory[i].flags;
	}
	memcpy(player->equipment, netpc->equipment, sizeof(netpc->equipment));
	player->quiver = netpc->quiver;
	memcpy(player->unk_1CD6, netpc->unk_0590, sizeof(netpc->unk_0590));
	memcpy(player->questFlags, netpc->questFlags, sizeof(netpc->questFlags));
	memcpy(player->npcRating, netpc->npcRating, sizeof(netpc->npcRating));
	memcpy(player->npcFlags, netpc->npcFlags, sizeof(netpc->npcFlags));
	player->points = netpc->points;
	player->unk_274E = netpc->unk_0A62;
	player->worldHeight = netpc->worldHeight;
	player->speed = netpc->speed;
	memcpy(&player->orderOps, &netpc->orderOps, sizeof(netpc->orderOps));
	player->form = netpc->form;
	memcpy(player->kills, netpc->kills, sizeof(netpc->kills));
	player->gameReg = netpc->gameReg;
	memcpy(player->gameData, netpc->gameData, sizeof(netpc->gameData));
	player->carryLoad = CarryLoad(player);
}

void LoadPCToNetPC(NetPC *netpc, const PC *player, u32 owner)
{
	int i;

	memset(netpc, 0, sizeof(*netpc));
	netpc->owner = owner;
	netpc->rosterSlot = player->rosterSlot;
	strcpy(netpc->name, player->name);
	netpc->gender = player->gender;
	netpc->clan = player->clan;
	netpc->role = player->role;
	memcpy(netpc->ability, player->ability, sizeof(netpc->ability));
	memcpy(netpc->adjustedResist, player->adjustedResist, sizeof(netpc->adjustedResist));
	netpc->count = player->count;
	memcpy(netpc->effect, player->effect, sizeof(netpc->effect));
	memcpy(netpc->strength, player->strength, sizeof(netpc->strength));
	memcpy(netpc->duration, player->duration, sizeof(netpc->duration));
	netpc->luck = player->luck;
	netpc->alignment = player->alignment;
	netpc->alignType = player->alignType;
	netpc->currentHP = player->currentHP;
	netpc->maxHP = player->maxHP;
	netpc->capacity = player->capacity;
	netpc->carryLoad = player->carryLoad;
	netpc->weight = player->weight;
	netpc->height = player->height;
	netpc->maxFatigue = player->maxFatigue;
	netpc->fatigue = player->fatigue;
	netpc->gold = player->gold;
	netpc->age = player->age;
	netpc->experience = player->experience;
	netpc->nextLevelExp = player->nextLevelExp;
	netpc->level = player->level;
	netpc->unk_0108 = player->unk_011A;
	netpc->attack = player->attack;
	netpc->parry = player->parry;
	netpc->armor = player->armor;
	netpc->armorRating = player->armorRating;
	netpc->shield = player->shield;
	netpc->rampUp = player->rampUp;
	netpc->model = player->model;
	netpc->portrait = player->portrait;
	netpc->face = player->face;
	netpc->shortHair = player->shortHair;
	netpc->unk_0120 = player->unk_0138;
	memcpy(netpc->skills, player->skills, sizeof(netpc->skills));
	netpc->status = player->status;
	memcpy(netpc->affliction, player->affliction, sizeof(netpc->affliction));
	memcpy(netpc->mana, player->mana, sizeof(netpc->mana));
	memcpy(netpc->maxMana, player->maxMana, sizeof(netpc->maxMana));
	memcpy(netpc->known, player->known, sizeof(netpc->known));
	memcpy(netpc->trait, player->trait, sizeof(netpc->trait));
	for (i = 0; i < INVENTORY_NUMOF; i++) {
		netpc->inventory[i].id = player->inventory[i].id;
		netpc->inventory[i].condition = player->inventory[i].condition;
		netpc->inventory[i].quantity = player->inventory[i].quantity;
		netpc->inventory[i].flags = player->inventory[i].flags;
	}
	memcpy(netpc->equipment, player->equipment, sizeof(netpc->equipment));
	netpc->quiver = player->quiver;
	memcpy(netpc->unk_0590, player->unk_1CD6, sizeof(netpc->unk_0590));
	memcpy(netpc->questFlags, player->questFlags, sizeof(netpc->questFlags));
	memcpy(netpc->npcRating, player->npcRating, sizeof(netpc->npcRating));
	memcpy(netpc->npcFlags, player->npcFlags, sizeof(netpc->npcFlags));
	netpc->points = player->points;
	netpc->unk_0A62 = player->unk_274E;
	netpc->worldHeight = player->worldHeight;
	netpc->speed = player->speed;
	memcpy(&netpc->orderOps, &player->orderOps, sizeof(netpc->orderOps));
	netpc->form = player->form;
	memcpy(netpc->kills, player->kills, sizeof(netpc->kills));
	netpc->gameReg = player->gameReg;
	memcpy(netpc->gameData, player->gameData, sizeof(netpc->gameData));
}

void ProcMsgACKNO(D6MSG_ACKNO *msg)
{
	u32 status = msg->status;

	gLocalAckno = status;
	gLocalAcknoData = msg->data;
}

void NetMsg_ACKNO(u32 dest, int status, int data)
{
	D6MSG_ACKNO *msg;

	if (dest == gLocalPlayer) {
		gLocalAckno = status;
		gLocalAcknoData = data;
		return;
	}
	msg = gSendBuffer;
	msg->type = D6sys_ackno;
	msg->status = status;
	msg->data = data;
	Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgDSTACK(D6MSG_DSTACK *msg)
{
	int index = msg->index;

	VectorCopy(msg->goal, gMonster[index].goal);
	gMonster[index].path.timer = 0;
	gMonster[index].path.destNav = msg->destNav;
	gMonster[index].path.lastNav = msg->lastNav;
	gMonster[index].path.destTnav = msg->destTnav;
	gMonster[index].path.lastTnav = msg->lastTnav;
	gMonster[index].path.linkNav = 0;
	gMonster[index].path.waitNav = 0;
}

void NetMsg_DSTACK(int index)
{
	D6MSG_DSTACK *msg;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_dstack;
	msg->index = index;
	VectorCopy(gMonster[index].goal, msg->goal);
	msg->destNav = gMonster[index].path.destNav;
	msg->lastNav = gMonster[index].path.lastNav;
	msg->destTnav = gMonster[index].path.destTnav;
	msg->lastTnav = gMonster[index].path.lastTnav;
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgTALENT(D6MSG_TALENT *msg)
{
	int player = msg->player, skill = msg->skill, value = msg->value;

	pc[player].skills[skill] = value;
}

void NetMsg_TALENT(int player, int skill)
{
	D6MSG_TALENT *msg;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	if (pc[player].owner == gLocalPlayer)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_talent;
	msg->player = player;
	msg->skill = skill;
	msg->value = pc[player].skills[skill];
	Network_Send(pc[player].owner, msg, sizeof(*msg));
}

void ProcMsgAFFLI(D6MSG_AFFLI *msg)
{
	int index = msg->index;

	memcpy(gMonster[index].affliction, msg->affliction, sizeof(gMonster[index].affliction));
	if (index < MAX_PC) {
		memcpy(pc[index].affliction, gMonster[index].affliction, sizeof(pc[index].affliction));
		gNewInfoReady = 1;
	}
}

void NetMsg_AFFLI(int index)
{
	D6MSG_AFFLI *msg;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->index = index;
	msg->type = D6sys_affli;
	memcpy(msg->affliction, gMonster[index].affliction, sizeof(msg->affliction));
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgPMAN(D6MSG_PMAN *msg)
{
	LoadNetManToMan(msg->index, &msg->man);
	gNewInfoReady = 1;
}

void NetMsg_PMAN(int index)
{
	D6MSG_PMAN *msg;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	if (!gMonster[index].active) {
		D6Debug("DEEP6: ERROR - NetMsg_PMAN Monster==NULL", 1);
		return;
	}
	msg = gSendBuffer;
	msg->index = index;
	msg->type = D6sys_pman;
	LoadManToNetMan(&msg->man, index);
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgPCDATA(D6MSG_PCDATA *msg)
{
	PC *player = &pc[msg->player];

	memcpy(player->ability, msg->ability, sizeof(player->ability));
	memcpy(player->mana, msg->mana, sizeof(player->mana));
	memcpy(player->maxMana, msg->maxMana, sizeof(player->maxMana));
	memcpy(player->known, msg->known, sizeof(player->known));
	memcpy(player->trait, msg->trait, sizeof(player->trait));
	gNewInfoReady = 1;
}

void NetMsg_PCDATA(int index)
{
	D6MSG_PCDATA *msg;

	if (!gMultiPlayer)
		return;
	if (NumPlayers() < 2)
		return;
	if (!gMonster[index].active) {
		D6Debug("DEEP6: ERROR - NetMsg_PCDATA Monster==NULL", 1);
		return;
	}
	msg = gSendBuffer;
	msg->player = index;
	msg->type = D6sys_pcdata;
	memcpy(msg->ability, pc[index].ability, sizeof(msg->ability));
	memcpy(msg->mana, pc[index].mana, sizeof(msg->mana));
	memcpy(msg->maxMana, pc[index].maxMana, sizeof(msg->maxMana));
	memcpy(msg->known, pc[index].known, sizeof(msg->known));
	memcpy(msg->trait, pc[index].trait, sizeof(msg->trait));
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgDELPARTY(D6MSG_DELPARTY *msg)
{
	int slot, i;
	u32 owner = msg->owner;

	for (i = 0; i < gPartyN; i++) {
		slot = gPartyI[i];
		if ((owner == gLocalPlayer || msg->active[slot]) && gMonster[slot].active)
			PCMonsterRemove(slot);
	}
	gNewInfoReady = 1;
}

void NetMsg_DELPARTY(u32 owner)
{
	D6MSG_DELPARTY *msg;
	long i;
	int slot;

	if (!gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_delparty;
	msg->owner = owner;
	for (i = 0; i < MAX_PC; i++)
		msg->active[i] = 0;
	for (i = 0; i < gPartyN; i++) {
		slot = gPartyI[i];
		if (pc[slot].owner == owner)
			msg->active[slot] = 1;
	}
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgADDPARTY(D6MSG_ADDPARTY *msg)
{
	int i, index;

	if (!PlayerInSpoke(gLocalPlayer))
		return;
	for (i = 0; i < gPartyN; i++) {
		index = gPartyI[i];
		if (!msg->active[index])
			continue;
		PCMonsterEntry(index);
		RemOList(gMonster[index].object, gMonster[index].position);
		VectorCopy(msg->members[index].position, gMonster[index].position);
		gMonster[index].rotation[1] = msg->members[index].rotation[1];
		PCCamRotation[index][0] = msg->members[index].rotation[0];
		PCCamRotation[index][2] = msg->members[index].rotation[2];
		Monster_UpdateMatrix(&gMonster[index]);
		AddOList(gMonster[index].object, gMonster[index].position);
		GraphObj_CalcCollBase(gMonster[index].object, gMonster[index].position);
		gMonster[index].flags = msg->members[index].flags;
		gMonster[index].mount = msg->members[index].mount;
		gMonster[index].mountSlot = msg->members[index].mountSlot;
		gMonster[index].motion = msg->members[index].motion;
		gMonster[index].object->velocity = msg->members[index].velocity;
		gMonster[index].object->physFlags = msg->members[index].physFlags;
	}
	PCEntry_QuestInit();
	gNewInfoReady = 1;
}

void NetMsg_ADDPARTY(u32 owner)
{
	long i;
	int index;
	D6MSG_ADDPARTY *msg;

	if (!gController)
		return;
	if (NumPlayers() < 2)
		return;
	msg = gSendBuffer;
	msg->type = D6sys_addparty;
	msg->owner = owner;
	for (i = 0; i < MAX_PC; i++)
		msg->active[i] = 0;
	for (i = 0; i < gPartyN; i++) {
		index = gPartyI[i];
		if (!gMonster[index].active || pc[index].owner != owner)
			continue;
		msg->active[index] = 1;
		VectorCopy(gMonster[index].position, msg->members[index].position);
		msg->members[index].rotation[1] = gMonster[index].rotation[1];
		msg->members[index].rotation[0] = PCCamRotation[index][0];
		msg->members[index].rotation[2] = PCCamRotation[index][2];
		msg->members[index].flags = gMonster[index].flags;
		msg->members[index].mount = gMonster[index].mount;
		msg->members[index].mountSlot = gMonster[index].mountSlot;
		msg->members[index].motion = gMonster[index].motion;
		msg->members[index].velocity = gMonster[index].object->velocity;
		msg->members[index].physFlags = gMonster[index].object->physFlags;
	}
	Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgPEXIT(D6MSG_PEXIT *msg)
{
	u32 owner;
	int i, player, mask[MAX_PLAYERS];

	if (!gController)
		return;
	owner = msg->id;
	if (gPlayerLoc[controllerIDidx] != PLOC_SPOKE) {
		D6Debug("DEEP6: ERROR - PEXIT Controller Not In Spoke!", 1);
		NetMsg_ACKNO(owner, ACKNO_FAIL, 0);
		return;
	}
	memset(mask, 0, sizeof(mask));
	for (i = 0; i < gPartyN; i++) {
		if (pc[gPartyI[i]].owner == owner)
			mask[gPartyI[i]] = 1;
	}
	for (i = 0; i < gCreaturesN; i++) {
		if (!gMonster[i].active)
			continue;
		if (gMonster[i].target >= 0 && gMonster[i].target < MAX_PLAYERS &&
		    mask[gMonster[i].target]) {
			gMonster[i].target = -1;
			gMonster[i].inCombat = 0;
		}
	}
	for (i = 0; i < gPartyN; i++) {
		player = gPartyI[i];
		if (pc[player].owner == owner && gMonster[player].active)
			PCMonsterRemove(player);
	}
	NetMsg_DELPARTY(owner);
	NetMsg_ACKNO(owner, ACKNO_OK, 0);
	gNewInfoReady = 1;
}

void NetMsg_PEXIT(void)
{
	D6MSG_PEXIT *msg;

	if (gMultiPlayer && !gController) {
		msg = gSendBuffer;
		msg->id = gLocalPlayer;
		msg->type = D6sys_pexit;
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
	}
}

void ProcMsgPENTRY(D6MSG_PENTRY *msg)
{
	u32 requester;
	int i, slot;

	if (!gController)
		return;
	requester = msg->id;
	i = PlayerIndex(requester);
	if (i == -1) {
		D6Debug("DEEP6: ERROR - PENTRY PlayerIndex()= -1", 1);
		NetMsg_ACKNO(requester, ACKNO_FAIL, 0);
		return;
	}
	if (gPlayerLoc[controllerIDidx] != PLOC_SPOKE) {
		NetMsg_ACKNO(requester, ACKNO_FAIL, 0);
		return;
	}
	for (i = 0; i < gPartyN; i++) {
		slot = gPartyI[i];
		if (pc[slot].owner == requester)
			PCMonsterEntry(slot);
	}
	PCEntry_QuestInit();
	AssignPartyCamera(requester);
	NetMsg_ADDPARTY(requester);
	NetMsg_ACKNO(requester, ACKNO_OK, 0);
	gNewInfoReady = 1;
}

void NetMsg_PENTRY(void)
{
	D6MSG_PENTRY *msg;

	if (gMultiPlayer && !gController) {
		msg = gSendBuffer;
		msg->id = gLocalPlayer;
		msg->type = D6sys_pentry;
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
	}
}

void ProcMsgPPC(D6MSG_PPC *msg)
{
	int player;

	if (msg->pc.owner != gLocalPlayer) {
		player = msg->player;
		LoadNetPCToPC(&pc[player], &msg->pc);
		LoadPCToMonster(player);
		ReadPCPortrait(player);
	}
	gNewInfoReady = 1;
}

void NetMsg_PPC(const PC *player, int index, u32 dest)
{
	D6MSG_PPC *msg = gSendBuffer;

	msg->type = D6sys_ppc;
	msg->player = index;
	LoadPCToNetPC(&msg->pc, player, player->owner);
	if (dest || NumPlayers() > 1)
		Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgPALL(D6MSG_PALL *msg)
{
	int i;

	gPartyN = msg->partyN;
	for (i = 0; i < MAX_PC; i++) {
		gPartyI[i] = msg->partyI[i];
		gPartyS[i] = msg->partyS[i];
	}
	gNewInfoReady = 1;
}

void NetMsg_PALL(u32 dest)
{
	D6MSG_PALL *msg = gSendBuffer;
	int i;

	msg->type = D6sys_pall;
	msg->partyN = gPartyN;
	for (i = 0; i < MAX_PC; i++) {
		msg->partyI[i] = gPartyI[i];
		msg->partyS[i] = gPartyS[i];
	}
	if (dest || NumPlayers() > 1)
		Network_Send(dest, msg, sizeof(*msg));
}

void ProcMsgREQPARTY(D6MSG_RQP *msg)
{
	u32 dest = msg->id;

	NetMsg_PARTY(dest);
	NetMsg_ACKNO(dest, ACKNO_OK, 0);
}

void NetMsg_REQPARTY(void)
{
	D6MSG_RQP *msg;

	if (!gMultiPlayer || gController)
		NetMsg_ACKNO(gLocalPlayer, ACKNO_OK, 0);
	else {
		msg = gSendBuffer;
		msg->type = D6sys_rqp;
		msg->id = gLocalPlayer;
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
	}
}

void NetMsg_PARTY(u32 dest)
{
	int i;

	if (dest == gPlayerIds[controllerIDidx])
		return;
	for (i = 0; i < gPartyN; i++) {
		NetMsg_PPC(&pc[gPartyI[i]], gPartyI[i], dest);
	}
	NetMsg_PALL(dest);
}

void ProcMsgDELPC(D6MSG_DELPC *msg)
{
	int i, index;
	u32 requester;

	if (!gController)
		return;
	index = msg->player;
	requester = msg->id;
	if (index >= MAX_PLAYERS || pc[index].owner != requester)
		return;
	gPartyS[index] = 0;
	remFlag = 0;
	gPartyN--;
	for (i = 0; i < gPartyN; i++) {
		if (gPartyI[i] == index)
			remFlag = 1;
		if (remFlag)
			gPartyI[i] = gPartyI[i + 1];
	}
	NetMsg_PALL(0);
	NetMsg_ACKNO(requester, ACKNO_OK, 0);
	gNewInfoReady = 1;
}

void NetMsg_DELPC(int index)
{
	D6MSG_DELPC *msg = gSendBuffer;

	msg->type = D6sys_delpc;
	msg->id = gLocalPlayer;
	msg->player = index;
	if (!gMultiPlayer || gController)
		ProcMsgDELPC(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgADDPC(D6MSG_ADDPC *msg)
{
	int index;
	u32 requester;

	if (!gController)
		return;
	requester = msg->id;
	if (gPartyN < MAX_PLAYERS) {
		for (index = 0; index < MAX_PLAYERS && gPartyS[index]; index++)
			;
		gPartyI[gPartyN] = index;
		gPartyS[index] = 1;
		LoadNetPCToPC(&pc[index], &msg->pc);
		ReadPCPortrait(index);
		gPartyN++;
		NetMsg_PPC(&pc[index], index, 0);
		NetMsg_PALL(0);
		NetMsg_ACKNO(requester, ACKNO_OK, index);
		gNewInfoReady = 1;
	} else {
		NetMsg_ACKNO(requester, ACKNO_FAIL, 0);
	}
}

void NetMsg_ADDPC(const PC *player)
{
	D6MSG_ADDPC *msg = gSendBuffer;

	msg->type = D6sys_addpc;
	msg->id = gLocalPlayer;
	LoadPCToNetPC(&msg->pc, player, gLocalPlayer);
	if (!gMultiPlayer || gController)
		ProcMsgADDPC(msg);
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgPLOC(D6MSG_PLOC *msg)
{
	u32 id = msg->id;
	i32 location = msg->location;
	int index = PlayerIndex(id);

	if (index == -1)
		D6Debug("DEEP6: ERROR - New PLOC PlayerIndex()= -1", 1);
	else {
		gPlayerLoc[index] = location;
		gNewInfoReady = 1;
	}
}

void NetMsg_PLOC(i32 location)
{
	D6MSG_PLOC *msg = gSendBuffer;

	msg->id = gLocalPlayer;
	msg->type = D6sys_ploc;
	msg->location = location;
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgIDS(D6MSG_ID *msg)
{
	int i;

	for (i = 0; i < MAX_PLAYERS; i++) {
		if (!gPlayerIds[i])
			gPlayerLoc[i] = PLOC_TOWN;
		gPlayerIds[i] = msg->ids[i];
		strcpy(gPlayerName[i], msg->names[i]);
		gPlayerLoc[i] = msg->locations[i];
	}
	gNewInfoReady = 1;
}

void NetMsg_IDS(void)
{
	D6MSG_ID *msg = gSendBuffer;
	int i;

	msg->type = D6sys_id;
	for (i = 0; i < MAX_PLAYERS; i++) {
		msg->ids[i] = gPlayerIds[i];
		strcpy(msg->names[i], gPlayerName[i]);
		msg->locations[i] = gPlayerLoc[i];
	}
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
}

void NetMsg_STARTTOWN(u32 startTown)
{
	D6MSG_START_TOWN *msg = gSendBuffer;

	msg->id = gLocalPlayer;
	msg->type = D6sys_start_town;
	msg->value = startTown;
	if (NumPlayers() > 1 && gController)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgSTARTTOWN(D6MSG_START_TOWN *msg)
{
	g_gameOptions.startTown = msg->value;
}

void NetMsg_PKILLS(u32 playerKills)
{
	D6MSG_PKILLS *msg = gSendBuffer;

	msg->id = gLocalPlayer;
	msg->type = D6sys_pkills;
	msg->value = playerKills;
	if (NumPlayers() > 1 && gController)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgPKILLS(D6MSG_PKILLS *msg)
{
	g_gameOptions.playerKills = msg->value;
}

void NetMsg_PLAYERREADY(u32 ready)
{
	D6MSG_PLAYER_READY *msg = gSendBuffer;

	msg->id = gLocalPlayer;
	msg->type = D6sys_player_ready;
	msg->value = ready;
	if (NumPlayers() > 1)
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgPLAYERREADY(D6MSG_PLAYER_READY *msg)
{
	int index = PlayerIndex(msg->id);

	g_gameOptions.playerReady[index] = msg->value;
	NetMsg_ACKNO(msg->id, ACKNO_OK, 0);
	NetMsg_ALLPLAYERSREADY(g_gameOptions.playerReady);
}

void NetMsg_ALLPLAYERSREADY(const u32 *ready)
{
	D6MSG_ALL_PLAYERS_READY *msg = gSendBuffer;
	int i;

	msg->type = D6sys_all_players_ready;
	for (i = 0; i < MAX_PLAYERS; i++)
		msg->ready[i] = ready[i];
	if (NumPlayers() > 1 && gController)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgALLPLAYERSREADY(D6MSG_ALL_PLAYERS_READY *msg)
{
	int ready, i;

	for (i = 0; i < MAX_PLAYERS; i++) {
		ready = msg->ready[i];
		g_gameOptions.playerReady[i] = ready;
	}
}

void NetMsg_MONSTERDIFF(u32 difficulty)
{
	D6MSG_MONSTER_DIFF *msg = gSendBuffer;

	msg->id = gLocalPlayer;
	msg->type = D6sys_monster_diff;
	msg->value = difficulty;
	if (NumPlayers() > 1 && gController)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgMONSTERDIFF(D6MSG_MONSTER_DIFF *msg)
{
	g_gameOptions.monsterDifficulty = msg->value;
}

void NetMsg_ENCFREQ(u32 frequency)
{
	D6MSG_ENC_FREQ *msg = gSendBuffer;

	msg->id = gLocalPlayer;
	msg->type = D6sys_enc_freq;
	msg->value = frequency;
	if (NumPlayers() > 1 && gController)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgENCFREQ(D6MSG_ENC_FREQ *msg)
{
	g_gameOptions.encounterFrequency = msg->value;
}

void NetMsg_LEAVEPREGAME(void)
{
	D6MSG_LEAVE_PREGAME *msg = gSendBuffer;

	msg->type = D6sys_leave_pregame;
	msg->id = gLocalPlayer;
	msg->value = 1;
	if (NumPlayers() <= 1)
		return;
	if (gController)
		Network_Send(0, msg, sizeof(*msg));
	else
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void ProcMsgLEAVEPREGAME(D6MSG_LEAVE_PREGAME *msg)
{
	if (gController)
		g_gameOptions.playerReady[PlayerIndex(msg->id)] = 1;
	else {
		g_gameOptions.leavePregame = 1;
		NetMsg_LEAVEPREGAME();
	}
}

void ProcMsgREQALLGAMEOPTS(D6MSG_REQALLGAMEOPT *msg)
{
	if (gController) {
		NetMsg_ENCFREQ(g_gameOptions.encounterFrequency);
		NetMsg_STARTTOWN(g_gameOptions.startTown);
		NetMsg_ALLPLAYERSREADY(g_gameOptions.playerReady);
		NetMsg_MONSTERDIFF(g_gameOptions.monsterDifficulty);
		NetMsg_PKILLS(g_gameOptions.playerKills);
		NetMsg_ACKNO(msg->id, ACKNO_OK, 0);
	} else
		NetMsg_ACKNO(msg->id, ACKNO_FAIL, 0);
}

void NetMsg_REQALLGAMEOPTS(void)
{
	D6MSG_REQALLGAMEOPT *msg = gSendBuffer;

	msg->id = gLocalPlayer;
	msg->type = D6sys_reqallgameopt;
	if (NumPlayers() > 1)
		Network_Send(gPlayerIds[controllerIDidx], msg, sizeof(*msg));
}

void NetMsg_PREGAMEMSG(const char *text)
{
	D6MSG_PREGAME_MSG *msg = gSendBuffer;

	msg->type = D6sys_pregame_msg;
	msg->id = gLocalPlayer;
	if (strlen(text) < sizeof(msg->text))
		strcpy(msg->text, text);
	if (NumPlayers() > 1)
		Network_Send(0, msg, sizeof(*msg));
}

void ProcMsgPREGAMEMSG(D6MSG_PREGAME_MSG *msg)
{
	sprintf(g_gameOptions.pregameMessage, "%s> %s",
	    gPlayerName[PlayerIndex(msg->id)], msg->text);
}

void NetMsg_GAMEINFO(u32 dest)
{
	D6MSG_GAMEINFO msg;
	int i, j, players;

	msg.type = D6sys_gameinfo;
	for (i = 0; i < MAX_PLAYERS && gPlayerIds[i]; i++)
		;
	players = i;
	msg.info.playerCount = players;
	for (i = 0; i < players; i++)
		strcpy(msg.info.names[i], gPlayerName[i]);
	msg.info.partyCount = gPartyN;
	for (i = 0; i < gPartyN; i++) {
		strcpy(msg.info.party[i].name, pc[i].name);
		msg.info.party[i].level = pc[i].level;
		msg.info.party[i].clan = pc[i].clan;
		msg.info.party[i].role = pc[i].role;
		msg.info.party[i].gender = pc[i].gender;
		for (j = 0; j < players; j++)
			if (pc[i].owner == gPlayerIds[j])
				msg.info.party[i].player = j;
	}
	Network_Send(dest, &msg, sizeof(msg));
}

void ProcMsgGAMEINFO(D6MSG_GAMEINFO *msg)
{
	JoinInfo *info = malloc(sizeof(*info));

	memcpy(info, &msg->info, sizeof(*info));
	gGameJoinInfo = info;
}

void HostLost(void)
{
	ReturnToTown(18);
}

i32 DropFromSession(u32 id)
{
	return gDP->lpVtbl->DestroyPlayer(gDP, id);
}

void CheckForTimeouts(void)
{
	static u32 networkPlayerTimeout[MAX_PLAYERS];
	u32 now;
	int i;

	if (!gPlayerIds[0])
		HostLost();
	now = MMClockTicks();
	for (i = 0; i < MAX_PLAYERS; i++) {
		if (gPlayerIds[i] && gPlayerLoc[i] == PLOC_SPOKE) {
			if (networkPlayerTimeout[i] && MMClockTicks() - networkPlayerTimeout[i] > PLAYER_TIMEOUT) {
				if (gLastPCAOP[i] > 0 && (i32)(now - gLastPCAOP[i]) > PCAOP_TIMEOUT)
					DropFromSession(gPlayerIds[i]);
			} else
				networkPlayerTimeout[i] = MMClockTicks();
		} else
			networkPlayerTimeout[i] = 0;
	}
}

void Network_Receive(void)
{
	static u32 lastTimeoutCheck = 0;
	DPID sender, destination;
	DWORD length;
	D6MSG_GENERIC *msg;
	u16 sequence, expected, echo, last;
	char error[256];
	int slot, cursor = 0, broadcast, index, player, i, j;
	HRESULT hr;
	const char *reason;

	if (gController && (i32)(MMClockTicks() - lastTimeoutCheck) > TIMEOUT_CHECKTIME) {
		lastTimeoutCheck = MMClockTicks();
		CheckForTimeouts();
	}
	if (!gDP)
		return;
	for (;;) {
		if (!cursor) {
			length = NETMSG_SEND_BUFFERSIZE;
			hr = gDP->lpVtbl->Receive(gDP, &sender, &destination, DPRECEIVE_ALL, &gSysMsgBuffer, &length);
			gMsgBuffer = &gSysMsgBuffer;
			if (hr == DPERR_NOMESSAGES) {
				cursor = 1;
				continue;
			}
		} else {
			if (cursor >= MAX_PLAYERS)
				break;
			sequence = gRemoteGuarenteedCounter[cursor - 1][0];
			player = cursor - 1;
			i = FindMessageInBuffer(player, sequence, 0);
			if (i >= MAX_OOMESSAGES) {
				sequence = gRemoteGuarenteedCounter[cursor - 1][1];
				i = FindMessageInBuffer(player, sequence, 1);
				if (i >= MAX_OOMESSAGES) {
					cursor++;
					continue;
				}
			}
			GetMessageFromBuffer(player, i, &gSysMsgBuffer);
			hr = DP_OK;
		}
		if (hr) {
			reason = hr == DPERR_INVALIDPARAMS ? "INVALIDPARAMS" :
			         hr == DPERR_INVALIDOBJECT ? "INVALIDOBJECT" :
			         hr == DPERR_BUFFERTOOSMALL ? "BUFFERTOOSMALL" :
			         hr == DPERR_GENERIC ? "GENERIC" : "UNKNOWN ERROR";
			sprintf(error, "NETWORK RECEIVE ERROR = %s", reason);
			D6Debug(error, 1);
			break;
		}
		if (!(sender == DPID_SYSMSG)) {
			gMsgBuffer = gSysMsgBuffer.payload;
			msg = gMsgBuffer;
			length -= offsetof(SendBuffer, payload);
			if (msg->type != D6sys_id && msg->type != D6sys_gameinfo) {
				sequence = gSysMsgBuffer.sequence;
				echo = gSysMsgBuffer.echo;
				if (sequence & NETSEQ_GUARANTEED) {
					broadcast = (sequence & NETSEQ_BROADCAST) != 0;
					if (msg->type != D6sys_gameinfo) {
						player = PlayerIndex(sender);
						sequence &= NETSEQ_MASK;
						last = broadcast ? gRemoteGuarenteedCounter[player][1] :
						    gRemoteGuarenteedCounter[player][0];
						expected = last + 1;
						if (expected == 1 && broadcast)
							expected = sequence;
						if (expected & MAX_NETSEQ)
							expected = 1;
						if (sequence != expected) {
							if (sequence > expected) {
								AddMessageToBuffer(player, sender, destination, &gSysMsgBuffer, length);
								continue;
							}
							if (sequence < expected)
								D6Debug("(GMessage counter) < (last counter)!!!", 1);
						} else
							gRemoteGuarenteedCounter[player][broadcast] = expected;
					}
				} else {
					player = PlayerIndex(sender);
					if (gController)
						CalcNewPingValue(echo, player);
					else
						gLastPingCount[player] = sequence;
					if (sequence >= gRemoteStreamCounter[player])
						gRemoteStreamCounter[player] = sequence;
					else if ((gRemoteStreamCounter[player] & NETSEQ_BROADCAST) && !(sequence & 0x6000))
						gRemoteStreamCounter[player] = sequence;
					else
						continue;
				}
			}
			switch (msg->type) {
			case D6sys_gameinfo: ProcMsgGAMEINFO(gMsgBuffer); break;
			case D6sys_reqallgameopt: ProcMsgREQALLGAMEOPTS(gMsgBuffer); break;
			case D6sys_leave_pregame: ProcMsgLEAVEPREGAME(gMsgBuffer); break;
			case D6sys_pregame_msg: ProcMsgPREGAMEMSG(gMsgBuffer); break;
			case D6sys_enc_freq: ProcMsgENCFREQ(gMsgBuffer); break;
			case D6sys_monster_diff: ProcMsgMONSTERDIFF(gMsgBuffer); break;
			case D6sys_start_town: ProcMsgSTARTTOWN(gMsgBuffer); break;
			case D6sys_pkills: ProcMsgPKILLS(gMsgBuffer); break;
			case D6sys_all_players_ready: ProcMsgALLPLAYERSREADY(gMsgBuffer); break;
			case D6sys_player_ready: ProcMsgPLAYERREADY(gMsgBuffer); break;
			case D6sys_id: ProcMsgIDS(gMsgBuffer); break;
			case D6sys_pexit: ProcMsgPEXIT(gMsgBuffer); break;
			case D6sys_pentry: ProcMsgPENTRY(gMsgBuffer); break;
			case D6sys_addparty: ProcMsgADDPARTY(gMsgBuffer); break;
			case D6sys_delparty: ProcMsgDELPARTY(gMsgBuffer); break;
			case D6sys_ploc: ProcMsgPLOC(gMsgBuffer); break;
			case D6sys_addpc: ProcMsgADDPC(gMsgBuffer); break;
			case D6sys_ackno: ProcMsgACKNO(gMsgBuffer); break;
			case D6sys_ppc: ProcMsgPPC(gMsgBuffer); break;
			case D6sys_pall: ProcMsgPALL(gMsgBuffer); break;
			case D6sys_delpc: ProcMsgDELPC(gMsgBuffer); break;
			case D6sys_dstack: ProcMsgDSTACK(gMsgBuffer); break;
			case D6sys_rqp: ProcMsgREQPARTY(gMsgBuffer); break;
			case D6sys_waitcon: ProcMsgWAITCON(); break;
			case D6sys_pwait: ProcMsgPWAIT(gMsgBuffer); break;
			case D6sys_nowait: ProcMsgNOWAIT(); break;
			case D6sys_newcon: ProcMsgNEWCON(gMsgBuffer); break;
			case D6sys_reqcon: ProcMsgREQCON(gMsgBuffer); break;
			case D6sys_mdpack: ProcMsgMDPACK(gMsgBuffer); break;
			case D6sys_pcpack: ProcMsgPCPACK(gMsgBuffer); break;
			case D6sys_npcmsg: ProcMsgNPCMSG(gMsgBuffer); break;
			case D6sys_rlock: ProcMsgRLOCK(gMsgBuffer); break;
			case D6sys_reply: ProcMsgREPLY(gMsgBuffer); break;
			case D6sys_npctlk: ProcMsgNPCTLK(gMsgBuffer); break;
			case D6sys_addkey: ProcMsgADDKEY(gMsgBuffer); break;
			case D6sys_npcbye: ProcMsgNPCBYE(gMsgBuffer); break;
			case D6sys_npcadios: ProcMsgNPCADIOS(gMsgBuffer); break;
			case D6sys_combmsg: ProcMsgCOMBMSG(gMsgBuffer); break;
			case D6sys_pman: ProcMsgPMAN(gMsgBuffer); break;
			case D6sys_giveitpc: ProcMsgGIVEITEMTOPC(gMsgBuffer); break;
			case D6sys_pcitem: ProcMsgPCITEM(gMsgBuffer); break;
			case D6sys_pcinv: ProcMsgPCINV(gMsgBuffer); break;
			case D6sys_dropitem: ProcMsgDROPITEM(gMsgBuffer); break;
			case D6sys_delterro: ProcMsgDELTERROBJ(gMsgBuffer); break;
			case D6sys_reqitem: ProcMsgREQITEM(gMsgBuffer); break;
			case D6sys_reqitemack: ProcMsgREQITEMACK(gMsgBuffer); break;
			case D6sys_inspect: ProcMsgINSPECT(gMsgBuffer); break;
			case D6sys_inspectack: ProcMsgINSPECTACK(gMsgBuffer); break;
			case D6sys_hitsw: ProcMsgHITSW(gMsgBuffer); break;
			case D6sys_hitswack: ProcMsgHITSWACK(gMsgBuffer); break;
			case D6sys_useitem: ProcMsgUSEITEM(gMsgBuffer); break;
			case D6sys_useack: ProcMsgUSEACK(gMsgBuffer); break;
			case D6sys_spell: ProcMsgSPELL(gMsgBuffer); break;
			case D6sys_spellack: ProcMsgSPELLACK(gMsgBuffer); break;
			case D6sys_fight: ProcMsgFIGHT(gMsgBuffer); break;
			case D6sys_fightack: ProcMsgFIGHTACK(gMsgBuffer); break;
			case D6sys_steal: ProcMsgSTEAL(gMsgBuffer); break;
			case D6sys_stealack: ProcMsgSTEALACK(gMsgBuffer); break;
			case D6sys_mount: ProcMsgMOUNT(gMsgBuffer); break;
			case D6sys_mountack: ProcMsgMOUNTACK(gMsgBuffer); break;
			case D6sys_domount: ProcMsgDOMOUNT(gMsgBuffer); break;
			case D6sys_srqinit: ProcMsgSRQINIT(gMsgBuffer); break;
			case D6sys_srqdone: ProcMsgSRQDONE(gMsgBuffer); break;
			case D6sys_gentpack: ProcMsgGENTPACK(gMsgBuffer); break;
			case D6sys_gterpack: ProcMsgGTERPACK(gMsgBuffer); break;
			case D6sys_gmonpack: ProcMsgGMONPACK(gMsgBuffer); break;
			case D6sys_newitem: ProcMsgNEWITEM(gMsgBuffer); break;
			case D6sys_detachitem: ProcMsgDETACHITEM(gMsgBuffer); break;
			case D6sys_monclear: ProcMsgMONCLEAR(gMsgBuffer); break;
			case D6sys_newmons: ProcMsgNEWMONS(gMsgBuffer); break;
			case D6sys_awardexp: ProcMsgAWARDEXP(gMsgBuffer); break;
			case D6sys_npcinv: ProcMsgNPCINV(gMsgBuffer); break;
			case D6sys_mslattach: ProcMsgMSLATTACH(gMsgBuffer); break;
			case D6sys_mslorigin: ProcMsgMSLORIGIN(gMsgBuffer); break;
			case D6sys_mslmove: ProcMsgMSLMOVE(gMsgBuffer); break;
			case D6sys_newattach: ProcMsgNEWATTACH(gMsgBuffer); break;
			case D6sys_objanim: ProcMsgOBJANIM(gMsgBuffer); break;
			case D6sys_monxlate: ProcMsgMONXLATE(gMsgBuffer); break;
			case D6sys_movent: ProcMsgMOVENT(gMsgBuffer); break;
			case D6sys_xpolys: ProcMsgXPOLYS(gMsgBuffer); break;
			case D6sys_textmsg: ProcMsgTEXTMSG(gMsgBuffer); break;
			case D6sys_switchpack: ProcMsgSWITCHPACK(gMsgBuffer); break;
			case D6sys_sfx: ProcMsgSFX(gMsgBuffer); break;
			case D6sys_efx: ProcMsgEFX(gMsgBuffer); break;
			case D6sys_pcaop: ProcMsgPCAOP(gMsgBuffer); break;
			case D6sys_pushpack: ProcMsgPUSHPACK(gMsgBuffer); break;
			case D6sys_srqparty: ProcMsgSRQPARTY(gMsgBuffer); break;
			case D6sys_segload: ProcMsgSEGLOAD(gMsgBuffer); break;
			case D6sys_talent: ProcMsgTALENT(gMsgBuffer); break;
			case D6sys_zeroinvitem: ProcMsgZEROINVITEM(gMsgBuffer); break;
			case D6sys_review: ProcMsgREVIEW(gMsgBuffer); break;
			case D6sys_pcupdate: ProcMsgPCUPDATE(gMsgBuffer); break;
			case D6sys_hpmax: ProcMsgHPMAX(gMsgBuffer); break;
			case D6sys_addoext: ProcMsgADDOEXT(gMsgBuffer); break;
			case D6sys_deloext: ProcMsgDELOEXT(gMsgBuffer); break;
			case D6sys_goxtpack: ProcMsgGOXTPACK(gMsgBuffer); break;
			case D6sys_pctalk: ProcMsgPCTALK(gMsgBuffer); break;
			case D6sys_latchpropack: ProcMsgLATCHPROPACK(gMsgBuffer); break;
			case D6sys_latchprop: ProcMsgLATCHPROP(gMsgBuffer); break;
			case D6sys_pclatch: ProcMsgPCLATCH(gMsgBuffer); break;
			case D6sys_objtwid: ProcMsgOBJTWID(gMsgBuffer); break;
			case D6sys_monfade: ProcMsgMONFADE(gMsgBuffer); break;
			case D6sys_pcorders: ProcMsgPCORDERS(gMsgBuffer); break;
			case D6sys_giveitem: ProcMsgGIVEITEM(gMsgBuffer); break;
			case D6sys_giveack: ProcMsgGIVEACK(gMsgBuffer); break;
			case D6sys_pcgold: ProcMsgPCGOLD(gMsgBuffer); break;
			case D6sys_mountpack: ProcMsgSENDMOUNTPACK(gMsgBuffer); break;
			case D6sys_takeitpc: ProcMsgTAKEITEMFROMPC(gMsgBuffer); break;
			case D6sys_invcharges: ProcMsgINVCHARGES(gMsgBuffer); break;
			case D6sys_eqitem: ProcMsgEQITEM(gMsgBuffer); break;
			case D6sys_orderops: ProcMsgORDEROPS(gMsgBuffer); break;
			case D6sys_polymorph: ProcMsgPOLYMORPH(gMsgBuffer); break;
			case D6sys_npcmdr: ProcMsgNPCMDR(gMsgBuffer); break;
			case D6sys_npckillmsgq: ProcMsgNPCKILLMSGQ(gMsgBuffer); break;
			case D6sys_npcregs: ProcMsgNPCREGS(gMsgBuffer); break;
			case D6sys_chatmsg: ProcMsgCHATMSG(gMsgBuffer); break;
			case D6sys_polymons: ProcMsgPOLYMONS(gMsgBuffer); break;
			case D6sys_i2item: ProcMsgI2ITEM(gMsgBuffer); break;
			case D6sys_swapweap: ProcMsgSWAPWEAPONEQUIP(gMsgBuffer); break;
			case D6sys_damitem: ProcMsgDAMITEM(gMsgBuffer); break;
			case D6sys_pcgamereg: ProcMsgPCGAMEREG(gMsgBuffer); break;
			case D6sys_pcqflag: ProcMsgPCQFLAG(gMsgBuffer); break;
			case D6sys_torchlight: ProcMsgTORCHLIGHT(gMsgBuffer); break;
			case D6sys_affli: ProcMsgAFFLI(gMsgBuffer); break;
			case D6sys_vbite: ProcMsgVBITE(gMsgBuffer); break;
			case D6sys_hide: ProcMsgHIDE(gMsgBuffer); break;
			case D6sys_specop: ProcMsgSPECOP(gMsgBuffer); break;
			case D6sys_disarmtrap: ProcMsgDISARMTRAP(gMsgBuffer); break;
			case D6sys_disarmtrapack: ProcMsgDISARMTRAPACK(gMsgBuffer); break;
			case D6sys_pcdata: ProcMsgPCDATA(gMsgBuffer); break;
			case D6sys_monvanrem: ProcMsgMONVANISHREMOVE(gMsgBuffer); break;
			case D6sys_reqswapweap: ProcMsgREQSWAPWEAP(gMsgBuffer); break;
			case D6sys_requiver: ProcMsgREQUIVER(gMsgBuffer); break;
			case D6sys_equipquiver: ProcMsgEQUIPQUIVER(gMsgBuffer); break;
			case D6sys_npctrade: ProcMsgNPCTRADE(gMsgBuffer); break;
			case D6sys_npcbuysell: ProcMsgNPCBUYSELL(gMsgBuffer); break;
			case D6sys_npcbuyack: ProcMsgNPCBUYACK(gMsgBuffer); break;
			case D6sys_smash: ProcMsgSMASH(gMsgBuffer); break;
			case D6sys_smashack: ProcMsgSMASHACK(gMsgBuffer); break;
			case D6sys_newprop: ProcMsgNEWPROP(gMsgBuffer); break;
			case D6sys_fountain: ProcMsgFOUNTAIN(gMsgBuffer); break;
			case D6sys_fountainack: ProcMsgFOUNTAINACK(gMsgBuffer); break;
			case D6sys_polycet: ProcMsgPOLYCET(gMsgBuffer); break;
			case D6sys_chestspellack: ProcMsgCHESTSPELLACK(gMsgBuffer); break;
			case D6sys_chestspell: ProcMsgCHESTSPELL(gMsgBuffer); break;
			case D6sys_monswapweap: ProcMsgMONSWAPWEAPONEQUIP(gMsgBuffer); break;
			case D6sys_chestuseack: ProcMsgCHESTUSEACK(gMsgBuffer); break;
			case D6sys_chestuse: ProcMsgCHESTUSE(gMsgBuffer); break;
			case D6sys_spiriteye: ProcMsgSPIRITEYE(gMsgBuffer); break;
			case D6sys_newmissile: ProcMsgNEWMISSILE(gMsgBuffer); break;
			}
		} else {
			LPDPMSG_GENERIC lpMsg = gMsgBuffer;
			if (lpMsg->dwType == DPSYS_HOST)
				continue;
			if (gController) {
				switch (lpMsg->dwType) {
				case DPSYS_SESSIONLOST:
					gGameState = GS_MAIN;
					break;
				case DPSYS_CREATEPLAYERORGROUP: {
					LPDPMSG_CREATEPLAYERORGROUP lpCreate = (LPDPMSG_CREATEPLAYERORGROUP)lpMsg;
					DPID id = lpCreate->dpId;
					if (lpCreate->lpData && !strcmp(lpCreate->lpData, "INFO")) {
						NetMsg_GAMEINFO(id);
						DropFromSession(id);
						break;
					}
					if (lpCreate->dwPlayerType == DPPLAYERTYPE_PLAYER) {
						for (index = 0; index < MAX_PLAYERS && gPlayerIds[index]; index++)
							;
						if (index == MAX_PLAYERS) {
							D6Debug("DEEP6 (NETSYS): No ID Slot For Player", 1);
							NetMsg_ACKNO(id, ACKNO_FAIL, 0);
							break;
						}
						InitPlayerMessages(index);
						gPlayerIds[index] = id;
						strcpy(gPlayerName[index], lpCreate->dpnName.lpszShortNameA);
						gPlayerLoc[index] = PLOC_TOWN;
						NetMsg_IDS();
						NetMsg_PARTY(id);
						NetMsg_ACKNO(id, ACKNO_OK, 0);
						gNewInfoReady = 1;
						if (gWaitConFlag)
							NetMsg_WAITCON(id);
					}
					break;
				}
				case DPSYS_DESTROYPLAYERORGROUP: {
					LPDPMSG_DESTROYPLAYERORGROUP lpDestroy = (LPDPMSG_DESTROYPLAYERORGROUP)lpMsg;
					DPID id = lpDestroy->dpId;
					if (lpDestroy->lpRemoteData && !strcmp(lpDestroy->lpRemoteData, "INFO"))
						break;
					slot = PlayerIndex(id);
					if (slot != -1) {
						if (gPlayerLoc[slot] == PLOC_SPOKE) {
							D6MSG_PEXIT *exit = gSendBuffer;
							exit->type = D6sys_pexit;
							exit->id = id;
							ProcMsgPEXIT(exit);
						}
						remidx = 0;
						for (i = 0; i < gPartyN; i++) {
							if (pc[gPartyI[i]].owner == id) {
								gPlayerReview[gPartyI[i]] = 0;
								remlist[remidx++] = gPartyI[i];
							}
						}
						for (i = 0; i < remidx; i++) {
							gPartyS[remlist[i]] = 0;
							gPartyN--;
							remFlag = 0;
							for (j = 0; j < gPartyN; j++) {
								if (gPartyI[j] == remlist[i])
									remFlag = 1;
								if (remFlag)
									gPartyI[j] = gPartyI[j + 1];
							}
						}
						NetMsg_PALL(0);
						gNewInfoReady = 1;
						gPlayerIds[slot] = 0;
						gPlayerName[slot][0] = 0;
						gPlayerLoc[slot] = PLOC_TOWN;
					}
					NetMsg_IDS();
					gNewInfoReady = 1;
					break;
				}
				default:
					sprintf(zStr, "Deep6: SYSMSG - Unknown = %d", lpMsg->dwType);
					D6Debug(zStr, 1);
					break;
				}
			} else {
				switch (lpMsg->dwType) {
				case DPSYS_SESSIONLOST:
					HostLost();
					break;
				case DPSYS_DESTROYPLAYERORGROUP:
					if (((LPDPMSG_DESTROYPLAYERORGROUP)lpMsg)->dpId == controllerIDidx)
						gPlayerIds[0] = 0;
					break;
				}
			}
		}
	}
}
