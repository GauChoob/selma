#pragma once

#include "w_di.h"
#include <cstdio>

#define MAX_TIMES 10
#define MAX_PLAYERCOUNT 50
#define MAX_PLAYERNAME_LENGTH 14
#define MAX_LEVEL_COUNT 90
#define TOTAL_LEVEL_COUNT 55

struct player {
    char name[MAX_PLAYERNAME_LENGTH + 2];
    char skipped[((MAX_LEVEL_COUNT / 4) + 1) * 4];
    int levels_completed;
    int selected_level; // -1 if selected external files
};

struct topten {
    int timecount;                                     // Number of times 0-10
    int times[MAX_TIMES];                              // Times in hundredths of a second
    char names1[MAX_TIMES][MAX_PLAYERNAME_LENGTH + 1]; // Player A names
    char names2[MAX_TIMES][MAX_PLAYERNAME_LENGTH + 1]; // Player B names
};

struct topten_set {
    topten single; // Singleplayer
    topten multi;  // Multiplayer
};

struct player_keys {
    DIK_Code gas;               // Gas
    DIK_Code brake;             // Brake
    DIK_Code right_volt;        // Volt Right
    DIK_Code left_volt;         // Volt Left
    DIK_Code turn;              // Change Direction
    DIK_Code toggle_minimap;    // Toggle Minimap
    DIK_Code toggle_time;       // Toggle Time
    DIK_Code toggle_visibility; // Toggle Player
};

int getstatesoundon();
int get_player_index(const char* playername);
void write_stats_topten(FILE* h, topten* ptopten, bool single);

class state {
  public:
    topten_set toptens[MAX_LEVEL_COUNT];
    player players[MAX_PLAYERCOUNT];
    int playercount;
    char player1[MAX_PLAYERNAME_LENGTH + 1];
    char player2[MAX_PLAYERNAME_LENGTH + 1];
    int soundon;
    int secondarybuffer; // TODO will be deprecated with SDL
    int single;
    int flag_tag;
    int aplayerabike;
    int highquality;
    int animatedobjects;
    int animatedmenus;
    player_keys keys1;
    player_keys keys2;
    DIK_Code key_increase_screen_size;
    DIK_Code key_decrease_screen_size;
    DIK_Code key_snapshot;
    char editor_filename[20];
    char external_filename[20];
    state(const char* filename = nullptr);
    void save();
    void resetcontrols();
    void reload_toptens();
    void write_stats();

  private:
    void write_stats_anonymous_total_time(FILE* h, bool single, const char* text1, const char* text2,
                                          const char* text3);
    void write_stats_player_total_time(FILE* h, const char* playername, bool single);
};

extern const int TotalLevelCount;
extern state* State;