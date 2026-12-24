#ifndef WW_TOWNTMPL_H
#define WW_TOWNTMPL_H

#include "d6types.h"

void GetTrainFlags(int pc, int guild);
int GUILDTrain(int pc, int option, int bit);
void GUILDTrainText(int pc, int option, int guild, int update);
int GetGUILDRolePrice(int pc, int role);
void GuildTrainRole(int pc, int role);
void GUILDRoleText(int pc, int role, int update);
void Deep6Temple(void);

#endif
