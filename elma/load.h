#pragma once

#define DEFAULT_LEVEL_NAME "_uj_topol_"

extern bool LevelSaved;

void invalidate_ptop();
bool load_level_play(const char* levelname);
bool load_level_editor(const char* levelname, bool force_reload);
void dialog_warn_lgr_assets_discarded();