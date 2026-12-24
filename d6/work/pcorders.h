#ifndef WW_PCORDERS_H
#define WW_PCORDERS_H

#include "d6types.h"
#include "monster.h"

extern Order gPCOrders[6];

void ClearPCOrders(int n);
void PCOrdersGET(int n, unsigned target);
void PCOrdersHITSW(int n, unsigned target);
void PCOrdersSMASH(int n, unsigned target);
void PCOrdersFOUNTAIN(int n, unsigned target);
void PCOrdersTCHEST(int n, unsigned target);
void PCOrdersMOUNT(int n, int target);
void PCOrdersLATCHPROP(int n, unsigned target);
void PCOrdersLATCHBODY(int n, unsigned target);
void PCOrdersGIVE(int n, unsigned target, int slot);
void ExecutePCOrders(int n);
void FollowPCOrders(int member);

#endif
