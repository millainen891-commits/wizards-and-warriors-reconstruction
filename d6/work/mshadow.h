#ifndef WW_MSHADOW_H
#define WW_MSHADOW_H

#include "d6types.h"

void Init_ShadowTexture(void);
void Set_ShadowTexture(int index);
void Free_ShadowTextures(void);
void Shadow_Draw(GraphObj *object, Camera *camera, float width, float height);

#endif
