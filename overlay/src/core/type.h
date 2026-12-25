#pragma once
#include "core/gfx.h"
namespace type {
void draw(gfx::Canvas&,float x,float y,const char*,float size,uint32_t color,float tracking=0,int weight=0,int maxWidth=222, float glow=0);
int width(const char*,float size,float tracking=0,int weight=0);
}
