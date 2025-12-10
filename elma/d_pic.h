#pragma once

class pic8;

void blit_front(pic8* ppic);
void blit_front(pic8* ppic, int x1, int y1, int x2, int y2);
pic8* lock_backbuffer_pic();
void lock_frontbuffer_pic();
void ppixel_front(int x, int y, unsigned char index);
void unlock_backbuffer_pic();
void unlock_frontbuffer_pic();
