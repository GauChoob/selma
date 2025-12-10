#pragma once

void ddfinish();
void ddinit();
unsigned char** lock_backbuffer();
void unlock_backbuffer();
unsigned char** lock_frontbuffer();
void unlock_frontbuffer();

class ddpal {
  public:
    // LPDIRECTDRAWPALETTE pddpal;
    void* pddpal; // actually LPDIRECTDRAWPALETTE pddpal but LPDIRECTDRAWPALETTE only exists on windows

    ddpal(unsigned char* tomb);
    ~ddpal();
    void set();
};