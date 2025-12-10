#pragma once

#include "vekt2.h"

struct rigidbody;
struct motorst;

void simulate_rigidbody(rigidbody* prb, vect2 force, double torque, double dt, bool do_collision);
void simulate_body(motorst* pmot, vect2 gravity, vect2 i, vect2 j, double dt);
