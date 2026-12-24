#ifndef WW_ENCHANTS_H
#define WW_ENCHANTS_H

#include "d6types.h"

void RemoveEnchant(int actor, int slot);
void AddEnchant(int actor, int effect, int power, unsigned duration);
void RemoveAllEnchantments(int actor);
void CheckEnchants(int actor, int elapsed);

#endif
