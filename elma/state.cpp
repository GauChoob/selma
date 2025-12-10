#include "state.h"
#include "besttime.h"
#include "topol.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

#define STATE_VERSION 200

const int TotalLevelCount = TOTAL_LEVEL_COUNT;

static const int StateMagicNumberShareware = 123432112;
static const int StateMagicNumberRegistered = 123432221;

static const char StateFilename[] = "state.dat";

state* State = nullptr;

int getstatesoundon() { return State->soundon; }

// Decrypt state
static void read_encrypted(void* buffer, int length, FILE* h, const char* error_filename) {
    if (fread(buffer, 1, length, h) != (unsigned int)length) {
        external_error("Corrupt file, please delete it!", error_filename);
    }
    unsigned char* pc = (unsigned char*)buffer;
    short a = 23, b = 9782, c = 3391;

    for (int i = 0; i < length; i++) {
        pc[i] ^= a;
        a %= c;
        b += a * c;
        a = 31 * b + c;
    }
}

// Encrypt state
static void write_encrypted(void* buffer, int length, FILE* h) {
    unsigned char* pc = (unsigned char*)buffer;
    short a = 23, b = 9782, c = 3391;
    int i;
    for (i = 0; i < length; i++) {
        pc[i] ^= a;
        a %= c;
        b += a * c;
        a = 31 * b + c;
    }
    if (fwrite(buffer, 1, length, h) != (unsigned int)length) {
        internal_error("Unable to write to state.dat file!");
    }
    a = 23;
    b = 9782;
    c = 3391;

    for (i = 0; i < length; i++) {
        pc[i] ^= a;
        a %= c;
        b += a * c;
        a = 31 * b + c;
    }
}

state::state(const char* filename) {
    memset(toptens, 0, sizeof(toptens));
    memset(players, 0, sizeof(players));
    playercount = 0;
    player1[0] = 0;
    player2[0] = 0;
    soundon = 1;
    secondarybuffer = 0;
    single = 1;
    flag_tag = 0;
    aplayerabike = 1;
    highquality = 1;
    animatedobjects = 1;
    animatedmenus = 1;
    editor_filename[0] = 0;
    external_filename[0] = 0;
    resetcontrols();

    if (!filename) {
        filename = StateFilename;
    }

    // Recreate state.dat if it doesn't exist (or cannot access...?)
    if (access(filename, 0) != 0) {
        save();
        return;
    }
    FILE* h = fopen(filename, "rb");
    if (!h) {
        internal_error("Cannot open state file!: ", filename);
    }

    int version = 0;
    read_encrypted(&version, sizeof(version), h, filename);
    if (version != STATE_VERSION) {
        external_error("File version is incorrect!", "Please rename it!", filename);
    }
    read_encrypted(toptens, sizeof(toptens), h, filename);
    read_encrypted(players, sizeof(players), h, filename);
    read_encrypted(&playercount, sizeof(playercount), h, filename);
    read_encrypted(&player1, sizeof(player1), h, filename);
    read_encrypted(&player2, sizeof(player2), h, filename);
    read_encrypted(&soundon, sizeof(soundon), h, filename);
    read_encrypted(&secondarybuffer, sizeof(secondarybuffer), h, filename);
    read_encrypted(&single, sizeof(single), h, filename);
    read_encrypted(&flag_tag, sizeof(flag_tag), h, filename);
    read_encrypted(&aplayerabike, sizeof(aplayerabike), h, filename);
    read_encrypted(&highquality, sizeof(highquality), h, filename);
    read_encrypted(&animatedobjects, sizeof(animatedobjects), h, filename);
    read_encrypted(&animatedmenus, sizeof(animatedmenus), h, filename);
    read_encrypted(&keys1, sizeof(keys1), h, filename);
    read_encrypted(&keys2, sizeof(keys2), h, filename);
    read_encrypted(&key_increase_screen_size, sizeof(key_increase_screen_size), h, filename);
    read_encrypted(&key_decrease_screen_size, sizeof(key_decrease_screen_size), h, filename);
    read_encrypted(&key_snapshot, sizeof(key_snapshot), h, filename);
    read_encrypted(&editor_filename, sizeof(editor_filename), h, filename);
    read_encrypted(&external_filename, sizeof(external_filename), h, filename);

    int magicnumber = 0;
    if (fread(&magicnumber, 1, sizeof(magicnumber), h) != sizeof(magicnumber)) {
        external_error("Corrupt file, please rename it!", filename);
    }
    if (magicnumber != StateMagicNumberShareware && magicnumber != StateMagicNumberRegistered) {
        external_error("Corrupt file, please rename it!", filename);
    }
    fclose(h);
}

// Reload top-ten data from top ten. I'm not entirely sure why it is necessary
void state::reload_toptens() {
    FILE* h = fopen(StateFilename, "rb");
    while (!h) {
        h = fopen(StateFilename, "rb");
    }

    int version = 0;
    read_encrypted(&version, 4, h, StateFilename);
    if (version != STATE_VERSION) {
        external_error("File version is incorrect!", "Please rename it!", StateFilename);
    }

    read_encrypted(toptens, sizeof(toptens), h, StateFilename);

    fclose(h);
}

// Save state.dat
void state::save() {
    FILE* h = fopen(StateFilename, "wb");
    if (!h) {
        external_error("Could not open for write file!: ", StateFilename);
    }
    int version = 200;
    write_encrypted(&version, sizeof(version), h);
    write_encrypted(toptens, sizeof(toptens), h);
    write_encrypted(players, sizeof(players), h);
    write_encrypted(&playercount, sizeof(playercount), h);
    write_encrypted(&player1, sizeof(player1), h);
    write_encrypted(&player2, sizeof(player2), h);
    write_encrypted(&soundon, sizeof(soundon), h);
    write_encrypted(&secondarybuffer, sizeof(secondarybuffer), h);
    write_encrypted(&single, sizeof(single), h);
    write_encrypted(&flag_tag, sizeof(flag_tag), h);
    write_encrypted(&aplayerabike, sizeof(aplayerabike), h);
    write_encrypted(&highquality, sizeof(highquality), h);
    write_encrypted(&animatedobjects, sizeof(animatedobjects), h);
    write_encrypted(&animatedmenus, sizeof(animatedmenus), h);
    write_encrypted(&keys1, sizeof(keys1), h);
    write_encrypted(&keys2, sizeof(keys2), h);
    write_encrypted(&key_increase_screen_size, sizeof(key_increase_screen_size), h);
    write_encrypted(&key_decrease_screen_size, sizeof(key_decrease_screen_size), h);
    write_encrypted(&key_snapshot, sizeof(key_snapshot), h);
    write_encrypted(&editor_filename, sizeof(editor_filename), h);
    write_encrypted(&external_filename, sizeof(external_filename), h);

    int magicnumber = StateMagicNumberRegistered;
    if (fwrite(&magicnumber, 1, sizeof(int), h) != sizeof(int)) {
        internal_error("Cannot write to state file: ", StateFilename);
    }

    fclose(h);
}

// Print total time of all players combined
void state::write_stats_anonymous_total_time(FILE* h, bool single, const char* text1, const char* text2,
                                             const char* text3) {
    int total_time = 0;
    for (int i = 0; i < TotalLevelCount - 1; i++) {
        int best_time = 100000000;
        // Both single and multi can take the single best time
        if (toptens[i].single.timecount > 0) {
            best_time = toptens[i].single.times[0];
        }
        // Only multi can take the multi best time
        if (!single && toptens[i].multi.timecount > 0) {
            if (best_time > toptens[i].multi.times[0]) {
                best_time = toptens[i].multi.times[0];
            }
        }
        // Add time (worst case 10 minutes)
        if (best_time >= 60000) {
            total_time += 60000;
        } else {
            total_time += best_time;
        }
    }
    fprintf(h, "%s\n%s\n%s\n", text1, text2, text3);
    char tmp[40];
    centiseconds_to_string(total_time, tmp, true);
    fprintf(h, tmp);
    fprintf(h, "\n\n");
}

// Print total time of one player
void state::write_stats_player_total_time(FILE* h, const char* playername, bool single) {
    int total_time = 0;
    for (int i = 0; i < TotalLevelCount - 1; i++) {
        int best_time = 100000000;

        // Both single and multi can take the single time
        // Loop through all singleplayer times and find the first one by the target player
        topten* ptopten = &toptens[i].single;
        for (int j = 0; j < ptopten->timecount; j++) {
            if (strcmp(playername, ptopten->names1[j]) == 0) {
                best_time = ptopten->times[j];
                break;
            }
        }
        // Only multi can take the multi best time
        ptopten = &toptens[i].multi;
        if (!single) {
            for (int j = 0; j < ptopten->timecount; j++) {
                if (strcmp(playername, ptopten->names1[j]) == 0 || strcmp(playername, ptopten->names2[j]) == 0) {
                    if (best_time > ptopten->times[j]) {
                        best_time = ptopten->times[j];
                    }
                    break;
                }
            }
        }
        // Add time (worst case 10 minutes)
        if (best_time >= 60000) {
            total_time += 60000;
        } else {
            total_time += best_time;
        }
    }
    // Print time
    char tmp[40];
    centiseconds_to_string(total_time, tmp, true);
    fprintf(h, tmp);
    // Alignment
    int alignment_length = 0;
    while ((unsigned int)alignment_length < 12 - strlen(tmp)) {
        fprintf(h, " ");
        alignment_length++;
    }
    // Print player name
    fprintf(h, "%s\n", playername);
}

// Write stats.txt
void state::write_stats() {
    FILE* h = fopen("stats.txt", "wt");
    if (!h) {
        external_error("Could not open STATS.TXT for writing!");
    }
    fprintf(h, "This text file is generated automatically each time you quit the\n");
    fprintf(h, "ELMA.EXE program. If you modify this file, you will loose the\n");
    fprintf(h, "changes next time you run the game. This is only an output file, the\n");
    fprintf(h, "best times are stored in the STATE.DAT binary file.\n");
    fprintf(h, "Registered version " VERSION_STRING "\n");
    fprintf(h, "\n");
    fprintf(h, "Single player times:\n");
    fprintf(h, "\n");
    int i;
    for (i = 0; i < TotalLevelCount - 1; i++) {
        char* level_name = get_internal_levelname(i);
        int level_id = i + 1; // OBJDIFF: minor - small asm differences
        fprintf(h, "Level %d, %s:\n", level_id, level_name);
        write_stats_topten(h, &toptens[i].single, true);
        fprintf(h, "\n");
    }
    fprintf(h, "\n");
    fprintf(h, "Multiplayer times:\n");
    fprintf(h, "\n");
    for (i = 0; i < TotalLevelCount - 1; i++) {
        int level_id = i + 1; // OBJDIFF: minor - small asm differences
        char* level_name = get_internal_levelname(i);
        fprintf(h, "Level %d, %s:\n", level_id, level_name);
        write_stats_topten(h, &toptens[i].multi, false);
        fprintf(h, "\n");
    }
    fprintf(h, "The following are the single player total times for individual players.\n");
    fprintf(h, "If a player doesn't have a time in the top ten for a level, this\n");
    fprintf(h, "will add ten minutes to the total time.\n");
    for (i = 0; i < playercount; i++) {
        // OBJDIFF: minor - small asm differences
        write_stats_player_total_time(h, State->players[i].name, true);
    }
    fprintf(h, "\n");
    fprintf(h, "The following are the combined total times for individual players. For each\n");
    fprintf(h, "level the best time is choosen of either the player's single player best\n");
    fprintf(h, "time, or the best multiplayer time where the player was one of the two\n");
    fprintf(h, "players.\n");
    fprintf(h, "If a player doesn't have such a time for a level, this will add ten\n");
    fprintf(h, "minutes to the total time.\n");
    for (i = 0; i < playercount; i++) {
        // OBJDIFF: minor - small asm differences
        write_stats_player_total_time(h, State->players[i].name, false);
    }
    fprintf(h, "\n");
    write_stats_anonymous_total_time(h, true, "The following is the anonymous total time of the best single player",
                                     "times. If there is no single player time for a level, this will",
                                     "add ten minutes to the total time.");
    write_stats_anonymous_total_time(h, false, "The following is the anonymous combined total time of the best",
                                     "single or multiplayer times. If there is no single or multiplayer",
                                     "time for a level, this will add ten minutes to the total time.");
    fclose(h);
}

// Print out the top ten of a level
void write_stats_topten(FILE* h, topten* ptopten, bool single) {
    for (int i = 0; i < ptopten->timecount; i++) {
        char tmp[40];
        centiseconds_to_string(ptopten->times[i], tmp, true);
        fprintf(h, "    ");
        fprintf(h, tmp);

        int alignment_length = 0;
        while ((unsigned int)alignment_length < 12 - strlen(tmp)) {
            fprintf(h, " ");
            alignment_length++;
        }
        fprintf(h, ptopten->names1[i]);
        if (!single) {
            fprintf(h, ", %s", ptopten->names2[i]);
        }
        fprintf(h, "\n");
    }
}

// Reset all controls to default
void state::resetcontrols() { default_controls(this); }

// Get the index of a player
int get_player_index(const char* playername) {
    for (int i = 0; i < MAX_PLAYERCOUNT; ++i) {
        player* player = &State->players[i];

        if (strcmp(player->name, playername) == 0) {
            return i;
        }
    }
    internal_error("get_player_index cannot find name!");
    return 0;
}