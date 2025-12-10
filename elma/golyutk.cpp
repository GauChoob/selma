#include "golyutk.h"
#include "golyok.h"
#include "w_v.h"
#include "all.h"

// Ball Collision

bool WallsDisabled = false;

static int WallRight = SCREEN_WIDTH;
static int WallLeft = 0;
static int WallBottom = SCREEN_HEIGHT;
static int WallTop = 0;

// Update ball keyframe time to current time
static void update_keyframe(ball* pb, double keyframe_time) {
    pb->keyframe_r = pb->keyframe_r + (keyframe_time - pb->keyframe_time) * pb->v;
    pb->keyframe_rotation += (keyframe_time - pb->keyframe_time) * pb->angular_velocity;
    pb->keyframe_time = keyframe_time;
}

// Make sure pb1 and pb2 are synchronized time-wise, or else advance time for one of the balls to catch up to the other
// ball
static void synchronize_keyframes(ball* pb1, ball* pb2) {
    if (pb1->keyframe_time < pb2->keyframe_time) {
        // pb1 behind in time, so simulate time until caught up with pb2
        pb1->keyframe_r = pb1->keyframe_r + (pb2->keyframe_time - pb1->keyframe_time) * pb1->v;
        pb1->keyframe_rotation += (pb2->keyframe_time - pb1->keyframe_time) * pb1->angular_velocity;
        pb1->keyframe_time = pb2->keyframe_time;
    } else {
        // pb2 behind in time, so simulate time until caught up with pb1
        pb2->keyframe_r = pb2->keyframe_r + (pb1->keyframe_time - pb2->keyframe_time) * pb2->v;
        pb2->keyframe_rotation += (pb1->keyframe_time - pb2->keyframe_time) * pb2->angular_velocity;
        pb2->keyframe_time = pb1->keyframe_time;
    }
}

// Get collision time between two balls
double get_ball_ball_collision_time(ball* pb1, ball* pb2) {
    vect2 dr;
    vect2 dv;

    synchronize_keyframes(pb1, pb2);

    // Get the collision time between two balls:
    // scalar(pb1.position + pb1.velocity*time - pb2.position - pb2.velocity*time) = pb1.radius + pb2.radius
    // scalar(pb1.keyframe_r + pb1.v*t - pb2.keyframe_r - pb2.v*t) = (pb1.radius + pb2.radius)
    // scalar((pb1.keyframe_r - pb2.keyframe_r) + t*(pb1.v - pb2.v)) = (pb1.radius + pb2.radius)
    // scalar(dr + t*dv) = radius
    // (dr + t*dv)^2 = radius^2
    // dv^2*t^2 + dr*dv*t + dr^2 - radius^2 = 0
    // Then we solve the quadratic equation
    // (-b +- sqrt(b^2 - 4ac))/2a

    dv = pb1->v - pb2->v;
    dr = pb2->keyframe_r - pb1->keyframe_r;

    double a = dv.x * dv.x + dv.y * dv.y;
    if (a == 0.0) {
        // No relative movement, so no collision
        return NoCollisionTime;
    }

    double b = -2.0 * (dr.x * dv.x + dr.y * dv.y);
    if (b >= 0.0) {
        // Balls moving away from each other, so no collision
        return NoCollisionTime;
    }

    double radius = pb1->radius + pb2->radius;
    double c = (dr.x * dr.x + dr.y * dr.y) - radius * radius;

    double discriminant = b * b - 4.0 * a * c;
    if (discriminant <= 0.0) {
        // Balls will miss each other and not collide
        return NoCollisionTime;
    }

    double t = (-b - square_root(discriminant)) / (2.0 * a);
    return t + pb1->keyframe_time;
}

// Simulate collision between two balls
// OBJDIFF: major - lots of small differences in this complicated function
void simulate_ball_ball_collision(ball* pb1, ball* pb2, double time) {
    // Synchronize the two balls
    update_keyframe(pb1, time);
    update_keyframe(pb2, time);

    // Inertial calculations
    // Simulate as 2D disks (moment of inertia = 1/2 * m * r^2)
    double mass1 = pb1->radius * pb1->radius;
    double mass2 = pb2->radius * pb2->radius;
    double I1 = 0.5 * mass1 * pb1->radius * pb1->radius; // rotational inertia factors
    double I2 = 0.5 * mass2 * pb2->radius * pb2->radius; // rotational inertia factors

    // Center of mass frame's velocity before collision
    double mass = mass1 + mass2;
    vect2 center_of_mass_velocity = (mass1 / mass) * pb1->v + (mass2 / mass) * pb2->v;

    // Energy = AngularEnergy + KineticEnergy
    // AngularEnergy = 0.5*I*angular_velocity^2
    // KineticEnergy = 0.5*m*v^2
    double initial_energy = pb2->angular_velocity * pb2->angular_velocity * I2 +
                            pb1->angular_velocity * pb1->angular_velocity * I1 + mass1 * pb1->v * pb1->v +
                            mass2 * pb2->v * pb2->v;

    // Collision direction (from pb2 to pb1) as a normal vector
    vect2 dr = pb1->keyframe_r - pb2->keyframe_r;
    vect2 dr_normal = (1.0 / (pb2->radius + pb1->radius)) * dr;

    // Velocity component towards collision
    vect2 vcol1_doubled = (2 * (dr_normal * (pb1->v - center_of_mass_velocity))) * dr_normal;
    vect2 vcol2_doubled = (2 * (dr_normal * (pb2->v - center_of_mass_velocity))) * dr_normal;

    // Plane of reflection as a normal vector
    vect2 dr2 = pb2->keyframe_r - pb1->keyframe_r;
    dr2.normalize();
    vect2 dr_normal_mer = rotate_90_degrees(dr2);

    // Velocity component perpendicular to collision
    double vmer1 = dr_normal_mer * pb1->v;
    double vmer2 = dr_normal_mer * pb2->v;

    // Frictional / tangential impulse factor
    double effective_mass_I1 = pb1->radius * pb1->radius / I1;
    // double effective_mass_I2 = pb2->radius * pb2->radius / I2;
    //  TODO bug - We use momentum from first ball twice instead of each ball once:
    double effective_mass = 1.0 / mass1 + 1.0 / mass2 + effective_mass_I1 + effective_mass_I1;
    double tangential_impulse =
        (((vmer2 - vmer1) - pb1->angular_velocity * pb1->radius - pb2->angular_velocity * pb2->radius) /
         effective_mass) /
        2;

    // Update angular velocities
    pb1->angular_velocity += (tangential_impulse * pb1->radius) / I1;
    pb2->angular_velocity += (tangential_impulse * pb2->radius) / I2;

    // Brute-force new velocity values to conserve energy
    vect2 v1_new = pb1->v;
    vect2 v2_new = pb2->v;
    int iteration = 0;
    double step = 1.0;
    double adjust = 0.5;
    int first_pass = 1;
    double new_energy;
    // Iteratively adjust to ensure energy conservation
    while (true) {
        // On the first pass, keep increasing velocity until the new total energy exceeds the old total energy
        iteration++;
        v1_new = pb1->v + (tangential_impulse / mass1) * dr_normal_mer - vcol1_doubled * step;
        v2_new = pb2->v - (tangential_impulse / mass2) * dr_normal_mer - vcol2_doubled * step;

        // Energy = AngularEnergy + KineticEnergy
        // AngularEnergy = 0.5*I*angular_velocity^2
        // KineticEnergy = 0.5*m*v^2
        new_energy = pb1->angular_velocity * pb1->angular_velocity * I1 +
                     pb2->angular_velocity * pb2->angular_velocity * I2 + mass1 * v1_new * v1_new +
                     mass2 * v2_new * v2_new;

        // Keep increasing velocities until new total energy exceeds old energy
        if (first_pass) {
            if (new_energy > initial_energy) {
                first_pass = 0;
            } else {
                step += step;
                adjust += adjust;
            }
            continue;
        }
        // After we've approximated the right amount of energy for the first time, we now adjust velocity up/down in
        // increasingly smaller steps
        if (iteration == 30) {
            break;
        }
        if (new_energy > initial_energy) {
            step -= adjust;
        } else {
            step += adjust;
        }
        adjust *= 0.5001;
    }

    pb1->v = v1_new;
    pb2->v = v2_new;
    if (fabs(new_energy - initial_energy) > 0.001) {
        internal_error("fabs( new_energy - initial_energy ) > 0.001!");
    }
}

// Get collision time between ball and wall
double get_ball_wall_collision_time(ball* pb, wall_id wall) {
    if (WallsDisabled) {
        return NoCollisionTime;
    }
    switch (wall) {
    case WALL_TOP:
        if (pb->v.y < 0.0 && WallTop + pb->radius < pb->keyframe_r.y) {
            return pb->keyframe_time - (pb->keyframe_r.y - WallTop - pb->radius) / pb->v.y;
        }
        break;
    case WALL_BOTTOM: {
        if (pb->v.y > 0.0 && WallBottom - pb->radius > pb->keyframe_r.y) {
            return pb->keyframe_time + (WallBottom - pb->radius - pb->keyframe_r.y) / pb->v.y;
        }
        break;
    }
    case WALL_RIGHT: {
        if (pb->v.x > 0.0 && WallRight - pb->radius > pb->keyframe_r.x) {
            return pb->keyframe_time + ((WallRight - pb->radius) - pb->keyframe_r.x) / pb->v.x;
        }
        break;
    }
    case WALL_LEFT:
        if (pb->v.x < 0.0 && WallLeft + pb->radius < pb->keyframe_r.x) {
            return pb->keyframe_time - (pb->keyframe_r.x - WallLeft - pb->radius) / pb->v.x;
        }
        break;
    }
    return NoCollisionTime;
}

// Simulate collision between ball and wall
void simulate_ball_wall_collision(ball* pb, wall_id wall, double time) {
    if (WallsDisabled) {
        return;
    }
    update_keyframe(pb, time);
    switch (wall) {
    case WALL_TOP:
    case WALL_BOTTOM:
        pb->v.y = -pb->v.y;
        break;
    case WALL_RIGHT:
    case WALL_LEFT:
        pb->v.x = -pb->v.x;
        break;
    }
}