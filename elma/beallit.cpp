#include "beallit.h"
#include "adatok.h"
#include "recorder.h"
#include "szakasz.h"
#include "utkozes.h"
#include "w_high.h"
#include "all.h"

// "Adjust" - Wheel, bike and body physics

// Push the wheel out from the ground so it is standing on the anchor point
static void move_wheel_out_of_ground(rigidbody* prb, vect2* ppoint) {
    double length = abs(prb->r - *ppoint);
    vect2 n = (prb->r - *ppoint) * (1.0 / length);
    if (length < prb->radius - WheelDeformationLength) {
        prb->r = prb->r + n * (prb->radius - WheelDeformationLength - length);
    }
}

static const double MinimumMagnitudeForBump = 1.5;

// Handle collision between a wheel and one anchor point
// Return 1 if there is collision, or 0 if no collision
// Delete all of the velocity towards the point and keep velocity perpendicular to the point
static int simulate_anchor_point_collision(rigidbody* prb, vect2* pt, vect2 force) {
    // Return 0 if no collision
    double length = abs(prb->r - *pt);
    vect2 n = (prb->r - *pt) * (1.0 / length);
    if (n * prb->v > -GroundEscapeVelocity && n * force > 0) {
        return 0;
    }
    // Remove the velocity component that is parallel to the axis between wheel and point
    vect2 deleted_velocity = n * prb->v * n;
    prb->v = prb->v - deleted_velocity;
    // Make a "bump" sound effect if enough velocity deleted
    double magnitude = abs(deleted_velocity);
    if (magnitude > MinimumMagnitudeForBump) {
        magnitude = magnitude * 0.125;
        if (magnitude >= 0.99) {
            magnitude = 0.99;
        }
        add_event_buffer(WAV_BUMP, magnitude, -1);
    }
    return 1;
}

// Check to see whether the wheel is stuck
// Assuming that the wheel hits point point2
// Assuming that the wheel is rolling on point2, do the forces on the wheel push towards point1 or away?
// If the wheel is pushed towards point1, return 1 (stuck wheel)
// The reason why this causes stuck in Across is we ignore existing velocity and only consider acceleration/torque
static int valid_anchor_points_old(vect2 point1, vect2 point2, rigidbody* prb, vect2 force, double torque) {
    // Get the unit vectors
    double length = abs(prb->r - point2);
    vect2 n = (prb->r - point2) * (1.0 / length);
    vect2 n90 = rotate_90_degrees(n);
    // Convert linear force into torque and get the net torque (gas/brake torque + linear force torque)
    double torque_total = torque + length * n90 * force;
    // Check if torque is in same direction as point1 or not
    if ((point1 - point2) * n90 * torque_total < 0) {
        return 0;
    } else {
        return 1;
    }
}

// Check to see whether the wheel is stuck, Elma-exclusive
// Assuming that the wheel hits point point2
// Assuming that the wheel is rolling on point2, does the wheel slide towards point1 or away?
// If the wheel slides towards point1, return 1 (stuck wheel)
static int valid_anchor_points_new(vect2 point1, vect2 point2, rigidbody* prb) {
    // Get the unit vectors
    double length = abs(prb->r - point2);
    vect2 n = (prb->r - point2) * (1.0 / length);
    vect2 n90 = rotate_90_degrees(n);

    // Get the velocity orthogonal to the point of collision + angular velocity
    // The units here don't really match (m/s + rad/s) so it's kind of flawed
    double speed_direction = (length * n90) * prb->v + prb->angular_velocity;
    // Check if the velocity is in the same direction as point1
    if ((point1 - point2) * n90 * speed_direction < 0) {
        return 0;
    } else {
        return 1;
    }
}

// Handle wheel/bike physics
// do_collision = true if solid object (i.e. wheels and not bike)
void simulate_rigidbody(rigidbody* prb, vect2 force, double torque, double dt, bool do_collision) {
    int anchor_point_count = 0;
    vect2 point1, point2;
    line* pline1 = nullptr;
    line* pline2 = nullptr;

    // Get up to two points of collision between wheel and polygons
    if (do_collision) {
        anchor_point_count = get_two_anchor_points(prb->r, prb->radius, &point1, &point2, &pline1, &pline2);
    }

    // Move the wheel out of the ground
    if (anchor_point_count > 0) {
        move_wheel_out_of_ground(prb, &point1);
    }
    if (anchor_point_count > 1) {
        move_wheel_out_of_ground(prb, &point2);
    }

    // If we have two points of collision, check whether the wheel is stuck in the corner
    // When the wheel is moving fast, try to discard one of the collision points if you are moving away from it
    if (anchor_point_count == 2) {
        if (abs(prb->v) > 1.0) {
            // Elma-exclusive bike-stuck fixes:
            if (!valid_anchor_points_new(point1, point2, prb)) {
                anchor_point_count = 1;
                point1 = point2;
            } else {
                if (!valid_anchor_points_new(point2, point1, prb)) {
                    anchor_point_count = 1;
                }
            }
        }
    }
    // When the wheel is moving slow, try to discard one of the collision points if the force pushes away from it
    if (anchor_point_count == 2) {
        if (abs(prb->v) < 1.0) {
            // Original across bike-stuck (previously always checked, regardless of velocity)
            if (!valid_anchor_points_old(point1, point2, prb, force, torque)) {
                anchor_point_count = 1;
                point1 = point2;
            } else {
                if (!valid_anchor_points_old(point2, point1, prb, force, torque)) {
                    anchor_point_count = 1;
                }
            }
        }
    }

    // Assuming we have only one point of collision, check to see if we actually collide with that point!
    // Discard the point if there's no collision
    if (anchor_point_count == 2) {
        if (!simulate_anchor_point_collision(prb, &point2, force)) {
            anchor_point_count = 1;
        }
    }
    if (anchor_point_count >= 1) {
        if (!simulate_anchor_point_collision(prb, &point1, force)) {
            if (anchor_point_count == 2) {
                anchor_point_count = 1;
                point1 = point2;
            } else {
                anchor_point_count = 0;
            }
        }
    }

    // No collision, do normal physics
    if (anchor_point_count == 0) {
        // Angular position, velocity and acceleration
        double angular_acceleration = torque / prb->inertia;
        prb->angular_velocity += angular_acceleration * dt;
        prb->rotation += prb->angular_velocity * dt;
        // Linear position, velocity and acceleration
        vect2 a = force * (1.0 / prb->mass);
        prb->v = prb->v + a * dt;
        prb->r = prb->r + prb->v * dt;
        return;
    }
    // We collide with two points, so we are stuck
    if (anchor_point_count == 2) {
        prb->v = Vect2null;
        prb->angular_velocity = 0;
        return;
    }
    // We collide with one point, so roll the wheel on the ground
    // We need to roll perpendicular to the point of contact, so get the corresponding unit vector
    double length = abs(prb->r - point1);
    vect2 n = (prb->r - point1) * (1.0 / length);
    vect2 n90 = rotate_90_degrees(n);
    // Take our linear velocity - since we are rolling, convert it into equivalent angular velocity
    prb->angular_velocity = prb->v * n90 * (1.0 / prb->radius);
    // Convert our linear force into torque and add the torque from gas/brake to the torque from linear force
    torque += force * n90 * prb->radius;
    // Calculate the moment of inertia for rolling the wheel on the ground (as opposed to rolling wheel from the center
    // spoke)
    // https://en.wikipedia.org/wiki/Parallel_axis_theorem
    // Moment(radius) = Moment(0) + mass*distance*distance
    double inertia_edge = prb->inertia + prb->mass * length * length;
    // Calculate our angular acceleration
    double angular_acceleration = torque / inertia_edge;

    // Calculate angular velocity and position
    prb->angular_velocity += angular_acceleration * dt;
    prb->rotation += prb->angular_velocity * dt;
    // Calculate linear velocity and position based on a rolling wheel
    prb->v = prb->angular_velocity * prb->radius * n90;
    prb->r = prb->r + prb->v * dt;
    return;
}

// Teleport the body to be within the specified boundaries
// See the image file in schematics
static void body_boundaries(motorst* pmot, vect2 i, vect2 j) {
    // Flip the body temporarily if the bike is turned
    double xoffset;
    double yoffset;
    if (pmot->flipped_bike) {
        xoffset = i * (pmot->bike.r - pmot->body_r);
        yoffset = j * (pmot->body_r - pmot->bike.r);
    } else {
        xoffset = i * (pmot->body_r - pmot->bike.r);
        yoffset = j * (pmot->body_r - pmot->bike.r);
    }
    vect2 body_offset(xoffset, yoffset);

    // Restrict bottom with a diagonal line
    static const vect2 LinePoint(-0.35, 0.13);
    static const vect2 LineSlope(0.49, 0.23 - 2E-17); // TODO off by one bit, fixed but ugly
    static const vect2 LineSlopeOrtho(-LineSlope.y, LineSlope.x);
    static const vect2 LineSlopeOrthoUnit = get_unit_vector(LineSlopeOrtho);
    if ((body_offset - LinePoint) * LineSlopeOrtho < 0.0) {
        double distance = (body_offset - LinePoint) * LineSlopeOrtho;
        body_offset = body_offset - LineSlopeOrthoUnit * distance;
    }

    // Restrict top
    static const double EllipseHeight = 0.48;
    if (body_offset.y > EllipseHeight) {
        body_offset.y = EllipseHeight;
    }
    // Restrict front
    double X1 = -0.5;
    if (body_offset.x < X1) {
        body_offset.x = X1;
    }
    // Restrict back
    static const double EllipseWidth = 0.26;
    if (body_offset.x > EllipseWidth) {
        body_offset.x = EllipseWidth;
    }

    // Restrict back-top corner with a curved line (ellipse)
    // Ellipse equation
    // (x/0.26)^2 + (y/0.48)^2 = 1.0
    // or alternatively:
    // (x*0.48/0.26)^2 + y^2 = 0.48^2
    static double EllipseR2 = EllipseHeight * EllipseHeight;
    static double EllipseR = sqrt(EllipseR2);
    if (body_offset.x > 0.0 && body_offset.y > 0.0) {
        static double EllipseA2 = (EllipseHeight / EllipseWidth) * (EllipseHeight / EllipseWidth);
        double distance = body_offset.x * body_offset.x * EllipseA2 + body_offset.y * body_offset.y;
        if (distance > EllipseR2) {
            body_offset.x *= EllipseR / sqrt(distance);
            body_offset.y *= EllipseR / sqrt(distance);
        }
    }

    // Unflip body if we flipped it at the start
    if (pmot->flipped_bike) {
        pmot->body_r = (j * body_offset.y - i * body_offset.x) + pmot->bike.r;
    } else {
        pmot->body_r = (i * body_offset.x + j * body_offset.y) + pmot->bike.r;
    }
}

// Adjust the body position
void simulate_body(motorst* pmot, vect2 gravity, vect2 i, vect2 j, double dt) {
    // Teleport the body to be within acceptable bounds
    body_boundaries(pmot, i, j);

    // Calculate the relative body offset compared to neutral position
    vect2 neutral_body_position = pmot->bike.r + j * BodyDY;
    vect2 delta_body_position = neutral_body_position - pmot->body_r;
    double spring_length = abs(delta_body_position);
    if (spring_length < 0.0000001) {
        spring_length = 0.0000001;
    }

    // Acting as if the body is a spring, calculate the spring force
    // Force = Stretch*Tension
    // where Tension is 5x the tension of the wheel spring
    double fbody_spring_scalar = SpringTensionCoefficient * spring_length * 5.0;
    vect2 fbody_spring_unitvector = delta_body_position * (1.0 / spring_length);
    vect2 fbody_spring = fbody_spring_unitvector * fbody_spring_scalar;

    // Acting as if the body is a spring, calculate the dampening force
    // Dampening force is proportional to veocity
    // Force = Velocity*Resistance
    // Where Resistance is 3x the resistance of the wheel resistance
    // It's a bit more complicated to calculate the relative velocity of the body
    // RelativeVelocity = BodyVel - BikeVel
    // However, the bike velocity has linear motion as well as angular motion
    // BikeVelocity = AngularVel(body_length) - LinearVel
    // AngularVel = radius(m)*rotational_velocity(rad/s)
    vect2 body_length = rotate_90_degrees(pmot->body_r - pmot->bike.r);
    vect2 neutral_vel = (body_length * pmot->bike.angular_velocity + pmot->bike.v);
    vect2 relative_vel = pmot->body_v - neutral_vel;
    vect2 fbody_damp = relative_vel * SpringResistanceCoefficient * 3.0;

    // Calculate gravity
    // We use the bike's mass - it doesn't really matter as long as we scale
    // the forces appropriately
    // Net force
    vect2 fbody = fbody_spring - fbody_damp + (gravity * pmot->bike.mass) * Grav;

    // Update velocity and position
    vect2 dv = (fbody * (1.0 / pmot->bike.mass));
    pmot->body_v = pmot->body_v + dv * dt;
    pmot->body_r = pmot->body_r + pmot->body_v * dt;
}