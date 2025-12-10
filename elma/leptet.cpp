#include "leptet.h"
#include "adatok.h"
#include "beallit.h"
#include "edituj.h"
#include "kozos.h"
#include "recorder.h"
#include "szakasz.h"
#include "topol.h"
#include "utkozes.h"
#include "utkozes2.h"
#include "vekt2.h"
#include "all.h"

// Bike physics engine

static void update_bike_friction_volume(motorst* pmot, vect2 wheel_displacement, vect2 wheel_relative_velocity);

static double MaxFrictionVolume = 0;

// Modulo wheel to be between 0 and 2Pi, kind of...
static void clamp_wheel_rotation(double* protation) {
    if (*protation < -Pi) {
        *protation += 2 * Pi;
    }
    if (*protation > Pi) {
        *protation -= 2 * Pi;
    }
}

// Calculate forces on the wheel
static void calculate_wheel_forces(motorst* pmot, rigidbody* prb, vect2 i1, vect2 j1, double wheel_dx, double wheel_dy,
                                   vect2* pforce_wheel, vect2* pforce_bike, double* ptorque_bike,
                                   double* wheel_torque) {

    // (1) Spring tension force
    // Calculate the wheel's neutral position based on the bike rotation
    vect2 wheel_neutral_relative_position = i1 * wheel_dx + j1 * wheel_dy;
    vect2 wheel_neutral_absolute_position = wheel_neutral_relative_position + pmot->bike.r;

    // Get the wheel relative displacement
    vect2 wheel_displacement = wheel_neutral_absolute_position - prb->r;
    // Calculate the wheel spring tension force
    double tension_force_wheel_parallel = 0;
    double tension_force_wheel_orthogonal = 0;
    if (wheel_displacement.x < -0.0001 || wheel_displacement.x > 0.0001 || wheel_displacement.y < -0.0001 ||
        wheel_displacement.y > 0.0001) {
        // Get unit vectors representing bike->wheel
        double neutral_spring_length = abs(wheel_neutral_relative_position);
        vect2 neutral_spring_unit = wheel_neutral_relative_position * (1.0 / neutral_spring_length);
        vect2 neutral_spring_unit_perp = rotate_90_degrees(neutral_spring_unit);

        // Get the parallel spring tension force and orthogonal spring tension force
        tension_force_wheel_parallel = (wheel_displacement * neutral_spring_unit) * SpringTensionCoefficient;
        tension_force_wheel_orthogonal = (wheel_displacement * neutral_spring_unit_perp) * SpringTensionCoefficient;

        // Add the two forces together to make the spring tension force
        *pforce_wheel = tension_force_wheel_parallel * neutral_spring_unit +
                        tension_force_wheel_orthogonal * neutral_spring_unit_perp;

        // Opposite force on bike
        *pforce_bike = Vect2null - *pforce_wheel;

        // Only the orthogonal spring tension force causes a torque on the bike
        *ptorque_bike = -tension_force_wheel_orthogonal * neutral_spring_length;
    } else {
        // No signficant wheel tension
        *pforce_wheel = vect2();
        *pforce_bike = vect2();
        *ptorque_bike = 0;
    }

    // (2) Spring damping force
    // Get vectors and unit vectors representing bike->wheel
    vect2 current_spring = prb->r - pmot->bike.r;
    double current_spring_length = abs(current_spring);
    double current_spring_length_reciprocal = 1.0 / current_spring_length;
    vect2 current_spring_unit = current_spring * current_spring_length_reciprocal;
    vect2 current_spring_perp = rotate_90_degrees(current_spring);
    vect2 current_spring_unit_perp = rotate_90_degrees(current_spring_unit);

    // The "neutral" wheel velocity is the bike velocity + angular velocity
    // Angular velocity in linear units is the bike's rotation times the length of the spring
    // The difference in velocity is thus bike_angualar_velocity + bike_velocity - wheel_velocity
    vect2 relative_velocity = (current_spring_perp * pmot->bike.angular_velocity + pmot->bike.v) - prb->v;

    // Split the velocity into parallel and orthogonal velocities
    double relative_velocity_parallel = relative_velocity * current_spring_unit;
    double relative_velocity_orthogonal = relative_velocity * current_spring_unit_perp;
    // Calculate the spring damping force
    vect2 damping_force_wheel_parallel =
        (relative_velocity_parallel * SpringResistanceCoefficient) * current_spring_unit;
    vect2 damping_force_wheel_orthogonal =
        (relative_velocity_orthogonal * SpringResistanceCoefficient) * current_spring_unit_perp;

    // (3) Gas/Brake force
    // Torque from gas/brake is applied to the spoke of the wheel. Assume a gear in the middle of the bike that connects
    // directly to the smoke of the wheel. The gear changes in radius when the wheel gets closer or farther from the
    // bike. The amount of force required to produce a constant torque (from gas or brake) depends on the size of the
    // gear. When the gear is small, it takes more force. When the gear is big, it takes less force. This is where bug
    // bounces come from, because it takes an infinite force to apply a torque using an infinitely small gear.
    vect2 gasbrake_force_body = current_spring_unit_perp * (*wheel_torque * current_spring_length_reciprocal);

    // Add up all the above forces
    *pforce_wheel = *pforce_wheel + damping_force_wheel_parallel + damping_force_wheel_orthogonal - gasbrake_force_body;
    *ptorque_bike += -(damping_force_wheel_orthogonal * current_spring_perp);
    *pforce_bike = *pforce_bike - damping_force_wheel_parallel - damping_force_wheel_orthogonal + gasbrake_force_body;

    // Calculate bike squeak sound
    update_bike_friction_volume(pmot, wheel_displacement, relative_velocity);
}

static double VoltAngularVelocity = 12.0;
static double CountervoltAngularVelocity = 3.0;

void reset_motor_forces(motorst* pmot) {
    pmot->prev_brake = 0;
    pmot->right_wheel_brake_rotation = 0.0;
    pmot->left_wheel_brake_rotation = 0.0;
    pmot->is_volting_left = 0;
    pmot->is_volting_right = 0;
    pmot->left_volt_time = -1.0;
    pmot->right_volt_time = -1.0;
    pmot->angular_velocity_pre_left_volt = -1.0;
    pmot->angular_velocity_pre_right_volt = -1.0;
}

// Set head position relative to body
void set_head_position(motorst* pmot) {
    vect2 i(cos(pmot->bike.rotation), sin(pmot->bike.rotation));
    vect2 j = rotate_90_degrees(i);
    if (pmot->flipped_bike) {
        pmot->head_r = pmot->body_r + i * 0.090 + j * 0.630;
    } else {
        pmot->head_r = pmot->body_r - i * 0.090 + j * 0.630;
    }
}

// Main bike physics function
void simulate_bike_physics(motorst* pmot, double time, double dt, bool gas, bool brake, bool right_volt,
                           bool left_volt) {
    // Friction bike squeak sound initialized to 0
    MaxFrictionVolume = 0;

    // Get vectors for bike rotation: i1 is right of the bike, j1 is top of the bike
    vect2 i1(cos(pmot->bike.rotation), sin(pmot->bike.rotation));
    vect2 j1 = rotate_90_degrees(i1);

    // If you just pressed brake, save the wheel rotation so we can stretch the rotation
    if (!pmot->prev_brake && brake) {
        pmot->left_wheel_brake_rotation = pmot->left_wheel.rotation - pmot->bike.rotation;
        pmot->right_wheel_brake_rotation = pmot->right_wheel.rotation - pmot->bike.rotation;
    }
    pmot->prev_brake = brake;

    // Create torque from pressing gas, up to a max rotation
    double left_wheel_torque = 0;
    double right_wheel_torque = 0;
    if (gas) {
        static const double MaxAngularVelocity = 110.0;
        static const double GasTorqueForce = 600.0;
        if (pmot->flipped_bike) {
            if (pmot->left_wheel.angular_velocity > -MaxAngularVelocity) {
                left_wheel_torque = -GasTorqueForce;
            }
        } else {
            if (pmot->right_wheel.angular_velocity < MaxAngularVelocity) {
                right_wheel_torque = GasTorqueForce;
            }
        }
    }
    if (brake) {
        // If we are braking, create torque from two sources
        // 1) Position - Wheel rotation tension (e.g. hang stretch)
        // 2) Velocity - Brake friction (damping)
        static const double AngularSpringTensionCoefficient = 1000.0;
        static const double AngularSpringResistanceCoefficient = 100.0;

        // Get the rotational difference between the wheel now and when brake was applied
        double relative_rotation = pmot->left_wheel.rotation - (pmot->bike.rotation + pmot->left_wheel_brake_rotation);
        // Get the wheel rotational velocity (relative to bike)
        double relative_angular_velocity = pmot->left_wheel.angular_velocity - pmot->bike.angular_velocity;
        // Put the two sources of torque together
        left_wheel_torque = -AngularSpringTensionCoefficient * relative_rotation -
                            AngularSpringResistanceCoefficient * relative_angular_velocity;

        // Do the same for the other wheel
        relative_rotation = pmot->right_wheel.rotation - (pmot->bike.rotation + pmot->right_wheel_brake_rotation);
        relative_angular_velocity = pmot->right_wheel.angular_velocity - pmot->bike.angular_velocity;
        right_wheel_torque = -AngularSpringTensionCoefficient * relative_rotation -
                             AngularSpringResistanceCoefficient * relative_angular_velocity;
    } else {
        // If we aren't braking, we can bound the wheel rotations between 0-2Pi
        clamp_wheel_rotation(&pmot->left_wheel.rotation);
        clamp_wheel_rotation(&pmot->right_wheel.rotation);
    }

    // Calculate the forces related to one wheel
    vect2 left_wheel_force;
    vect2 body_force_from_left_wheel;
    double body_torque_from_left_wheel;
    calculate_wheel_forces(pmot, &pmot->left_wheel, i1, j1, LeftWheelDX, LeftWheelDY, &left_wheel_force,
                           &body_force_from_left_wheel, &body_torque_from_left_wheel, &left_wheel_torque);

    vect2 right_wheel_force;
    vect2 body_force_from_right_wheel;
    double body_torque_from_right_wheel;
    calculate_wheel_forces(pmot, &pmot->right_wheel, i1, j1, RightWheelDX, RightWheelDY, &right_wheel_force,
                           &body_force_from_right_wheel, &body_torque_from_right_wheel, &right_wheel_torque);

    double prevolt_angular_velocity;
    if (right_volt || left_volt) {
        prevolt_angular_velocity = pmot->bike.angular_velocity;
    }
    // End a Right Volt if we are right-volting and 25% of the volt delay has passed
    // (or if somehow we managed to send a new volt request by dying and respawning in flagtag)
    if (pmot->is_volting_right && (right_volt || left_volt || time > pmot->right_volt_time + VoltDelay * 0.25)) {
        // Remove the rotation obtained at the beginning of the volt
        pmot->bike.angular_velocity += VoltAngularVelocity;
        // We need to be spinning at least as fast as before the start of the volt!
        // If we've slowed down, magically increase the spin speed to match the prevolt speed!
        // This is basically a mechanism where you can "spend" the momentum you got at the
        // start of a volt and convert it into wheel motion or linear bike motion
        // and you lose all the unspent momentum at the end of the volt
        // You can slow down infinitely though, so technically you can generate an unlimited
        // amount of free momentum here.
        // Alovolt bug: Since the bike didn't get its rotational velocity during the volt,
        // we generally generate "VoltAngularVelocity" free angular velocity in the this conditional
        if (pmot->bike.angular_velocity > pmot->angular_velocity_pre_right_volt) {
            pmot->bike.angular_velocity = pmot->angular_velocity_pre_right_volt;
        }
        // If we are volting against the current rotation of the bike, then give a small
        // bonus to the angular velocity in the form of free momentum, capped to an
        // amount that will neutralize the rotation
        if (pmot->bike.angular_velocity > 0.0) {
            pmot->bike.angular_velocity -= CountervoltAngularVelocity;
            if (pmot->bike.angular_velocity < 0.0) {
                pmot->bike.angular_velocity = 0.0;
            }
        }
        // Reset vars
        pmot->is_volting_right = 0;
        pmot->angular_velocity_pre_right_volt = -1.0;
        pmot->right_volt_time = -1.0;
    }
    // End a left volt (same as above with different alovolt implications)
    if (pmot->is_volting_left && (right_volt || left_volt || time > pmot->left_volt_time + VoltDelay * 0.25)) {
        pmot->bike.angular_velocity -= VoltAngularVelocity;
        // Alovolt penalty: You can't speed up during the alovolt because the
        // extra speed will be removed by this check
        // e.g. your left wheel is bumped upwards and you gain spin speed
        if (pmot->bike.angular_velocity < pmot->angular_velocity_pre_left_volt) {
            pmot->bike.angular_velocity = pmot->angular_velocity_pre_left_volt;
        }
        // Alovolt penalty: lose 3 rotation velocity if the bike is already
        // spinning clockwise
        if (pmot->bike.angular_velocity < 0.0) {
            pmot->bike.angular_velocity += CountervoltAngularVelocity;
            if (pmot->bike.angular_velocity > 0.0) {
                pmot->bike.angular_velocity = 0.0;
            }
        }
        pmot->is_volting_left = 0;
        pmot->angular_velocity_pre_left_volt = -1.0;
        pmot->left_volt_time = -1.0;
    }

    // Start a new Right Volt
    // Also rotate the wheel by the strong volt amount
    if (right_volt) {
        pmot->is_volting_right = 1;
        pmot->angular_velocity_pre_right_volt = pmot->bike.angular_velocity;
        pmot->right_volt_time = time;
        pmot->bike.angular_velocity -= VoltAngularVelocity;
    }
    // Start a new Left Volt
    if (left_volt) {
        pmot->is_volting_left = 1;
        pmot->angular_velocity_pre_left_volt = pmot->bike.angular_velocity;
        pmot->left_volt_time = time;
        pmot->bike.angular_velocity += VoltAngularVelocity;
    }

    // Based on the direction of the volt, apply a horizontal velocity to the body
    // in the direction of the volt, scaling with the body's height
    if (right_volt || left_volt) {
        double bike_relative_angular_velocity = pmot->bike.angular_velocity - prevolt_angular_velocity;
        vect2 body_spring_perp = rotate_90_degrees(pmot->body_r - pmot->bike.r);
        pmot->body_v = pmot->body_v + body_spring_perp * bike_relative_angular_velocity;
    }

    // We didn't really need to split it up into 4 cases but I guess it works
    switch (pmot->gravity_direction) {
    case 1:
        // Update the body position
        simulate_body(pmot, vect2(0.0, -1.0), i1, j1, dt);
        // Update the bike and wheel positions
        simulate_rigidbody(&pmot->bike,
                           body_force_from_left_wheel + body_force_from_right_wheel - (Vect2j * pmot->bike.mass) * Grav,
                           body_torque_from_left_wheel + body_torque_from_right_wheel, dt, false);
        simulate_rigidbody(&pmot->left_wheel, left_wheel_force - Vect2j * pmot->left_wheel.mass * Grav,
                           left_wheel_torque, dt, true);
        simulate_rigidbody(&pmot->right_wheel, right_wheel_force - Vect2j * pmot->right_wheel.mass * Grav,
                           right_wheel_torque, dt, true);
        break;
    case 0:
        simulate_body(pmot, vect2(0.0, 1.0), i1, j1, dt);
        simulate_rigidbody(&pmot->bike,
                           body_force_from_left_wheel + body_force_from_right_wheel + (Vect2j * pmot->bike.mass) * Grav,
                           body_torque_from_left_wheel + body_torque_from_right_wheel, dt, false);
        simulate_rigidbody(&pmot->left_wheel, left_wheel_force + Vect2j * pmot->left_wheel.mass * Grav,
                           left_wheel_torque, dt, true);
        simulate_rigidbody(&pmot->right_wheel, right_wheel_force + Vect2j * pmot->right_wheel.mass * Grav,
                           right_wheel_torque, dt, true);
        break;
    case 2:
        simulate_body(pmot, vect2(-1.0, 0.0), i1, j1, dt);
        simulate_rigidbody(&pmot->bike,
                           body_force_from_left_wheel + body_force_from_right_wheel - (Vect2i * pmot->bike.mass) * Grav,
                           body_torque_from_left_wheel + body_torque_from_right_wheel, dt, false);
        simulate_rigidbody(&pmot->left_wheel, left_wheel_force - Vect2i * pmot->left_wheel.mass * Grav,
                           left_wheel_torque, dt, true);
        simulate_rigidbody(&pmot->right_wheel, right_wheel_force - Vect2i * pmot->right_wheel.mass * Grav,
                           right_wheel_torque, dt, true);
        break;
    case 3:
        simulate_body(pmot, vect2(1.0, 0.0), i1, j1, dt);
        simulate_rigidbody(&pmot->bike,
                           body_force_from_left_wheel + body_force_from_right_wheel + (Vect2i * pmot->bike.mass) * Grav,
                           body_torque_from_left_wheel + body_torque_from_right_wheel, dt, false);
        simulate_rigidbody(&pmot->left_wheel, left_wheel_force + Vect2i * pmot->left_wheel.mass * Grav,
                           left_wheel_torque, dt, true);
        simulate_rigidbody(&pmot->right_wheel, right_wheel_force + Vect2i * pmot->right_wheel.mass * Grav,
                           right_wheel_torque, dt, true);
        break;
    }
    // Calculate the head position
    set_head_position(pmot);
}

// Check head death and object interactions
BikeState collect_all_objects_and_check_head_death(motorst* pmot) {
    // If head touches any line, we are dead
    vect2 point1, point2;
    line *pline1, *pline2;
    if (get_two_anchor_points(pmot->head_r, HeadRadius, &point1, &point2, &pline1, &pline2)) {
        return BIKE_DEAD;
    }

    // Collect all the object event interactions (but don't parse them now)
    bool collected_food = true;
    while (collected_food) {
        collected_food = false;
        int collected_array[3];
        collected_array[0] = collect_object(pmot->left_wheel.r, pmot->left_wheel.radius);
        collected_array[1] = collect_object(pmot->right_wheel.r, pmot->right_wheel.radius);
        collected_array[2] = collect_object(pmot->head_r, HeadRadius);
        for (int i = 0; i < 3; i++) {
            if (collected_array[i] >= 0) {
                add_event_buffer(WAV_NULL, 0.0, collected_array[i]);
                object* pobj = Ptop->get_object(collected_array[i]);
                if (pobj->type == TYPE_FOOD) {
                    pobj->active = 0;
                    collected_food = true;
                }
            }
        }
    }
    return BIKE_NORMAL;
}

static double FrictionVolumeCoefficient = 1.0 / 1.0;

// Calculate bike squeak sound. Save the loudest squeak sound (since we have 4 wheels)
static void update_bike_friction_volume(motorst* pmot, vect2 wheel_displacement, vect2 wheel_relative_velocity) {
    // Calculate the wheel position based on the bike rotation, to see how much the wheel is displaced upwards
    vect2 upwards_unit_vector(cos(pmot->bike.rotation - HalfPi), sin(pmot->bike.rotation - HalfPi));
    double upwards_displacement = upwards_unit_vector * wheel_displacement;
    // Calculate the upwards velocity
    double upwards_velocity = upwards_unit_vector * wheel_relative_velocity;
    if (upwards_displacement <= 0 || upwards_velocity <= 0) {
        return;
    }
    // Only make sound if the wheel is displaced upwards and the wheel velocity is upwards
    double friction_volume = upwards_displacement * upwards_velocity * FrictionVolumeCoefficient;
    if (friction_volume > MaxFrictionVolume) {
        MaxFrictionVolume = friction_volume;
    }
}

// Get the bike squeak volume
double get_bike_friction_volume() { return MaxFrictionVolume; }
