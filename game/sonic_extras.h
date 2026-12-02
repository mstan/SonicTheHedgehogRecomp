/* Sonic 1 frame packer and game-owned debug commands. */
#pragma once
#include "sonic/frame_data.h"

void s1_fill_frame_record(uint8_t game_data[256]);
void handle_sonic_state(int id);
void handle_object_table(int id, const char *json);
