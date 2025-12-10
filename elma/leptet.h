#pragma once

#include "lejatszo.h"

struct motorst;

void reset_motor_forces(motorst* pmot);
void set_head_position(motorst* pmot);
void simulate_bike_physics(motorst* pmot, double time, double dt, bool gas, bool brake, bool right_volt,
                           bool left_volt);
BikeState collect_all_objects_and_check_head_death(motorst* pmot);
double get_bike_friction_volume();