#ifndef WW_PCCREATE_H
#define WW_PCCREATE_H

#include "d6types.h"
#include "bitmap.h"
#include "camera.h"
#include "d6pc.h"
#include "item.h"

extern i16 ACBodyPart[ARMORTYPE_NUMOF];
int UpdatePcstBookFields(void);
int SetPcstBookFields(int field, int selected, int draw);
int GetMaxAirSupply(int index, int base);
int ChangeAirSupply(int index, int base);
void UseAirSupply(int index, int amount);
void RefreshAirSupply(int index);
char *InvName(ItemSlot *inv);
Bmp16 *LoadPCPortrait(int id);
extern int gBookButtI;
extern int gBookButtN;
extern int roleok[ROLE_NUMOF];
extern int gBookPress[6];
Bmp16 *FreePCPortrait(Bmp16 *bitmap);
void InitWVCamera(int slot);
void UpdateWVWindow(void);
void ShowWorldView(int refresh);
void LoadPC(int slot, PC *dest);
void SavePC(int slot, const PC *src, int status);
void RecordPC(const PC *p, int status);
void PartyToTempleGraveyard(void);
void PartyResetToInn(void);
void PartyToInn(void);
int CarryLoad(const PC *p);
void ReEquip(PC *p);
void PCCRWait(int remaining);
void DrawPCButt(Bmp16 *base, Bmp16 *icon, int slot, int down);
void PressPCButt(Bmp16 *base, Bmp16 *icon, int slot);
void RoleQualify(const PC *p, int status[], int deficit[][ABILITY_NUMOF]);
int ABILButtReq(PC *p, int count, int creating);
int HasSpell(const PC *p, int id);
void LearnSpell(PC *p, int id);
void ForgetSpell(PC *p, int id);
void GetPCName(PC *p, const char *prompt);
extern Bmp16 *roleIcon[ROLE_NUMOF];
extern int XAbil[ROLE_NUMOF][ABILITY_NUMOF];
int DeletePC(PC *p, int local);
int ClassExpLevel(const PC *p, int role);
int GetPCClanTrait(const PC *p);
int GetPCRoleTrait(const PC *p);
void InitPCStatusHeader(PC *p);
void DonePCStatusHeader(PC *p);
void DrawPCStatusHeader(PC *p);
void DrawOvlydrop(int index);
void DoneOvlydrop(void);
void DrawSpellbookHead(int index);
void DoneSpellHead(void);
void LoadRoleIcons(void);
void FreeRoleIcons(void);
void ResetPCCharacters(void);
void Deep6TownInn(void);
int RequiredSkillForLevel(const PC *p, int level);
int XSkillLevel(const PC *p, int skill);
int SkillLevel(const PC *p, int skill);
int SkillAtLevel(const PC *p, int skill, int level);
void PCAbilSet(PC *p);
int CurrentPCLevel(PC *p, int stop_at_current);
int SpellLevelTest(const PC *p, int school);
void PCLevelUp(PC *p, int slot);
extern Bmp16 *gOvlydrop;
extern Camera WVCamera;

#endif
