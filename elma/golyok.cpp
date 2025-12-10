#include "golyok.h"
#include "golykisz.h"
#include "kozos.h"
#include "w_v.h"
#include "all.h"

// Background Balls

int BallCount;                        // Number of balls
ball* Balls;                          // Array of balls
static bool BallsInitialized = false; // Initialized
double** CollisionTimeLookup;         // Next collision time 2D array
static double ElaspedTimeSinceKeyframe = 0.0;
static double FirstTimeDelay = 0.0;                       // Create a slight lag upon first start
const double NoCollisionTime = 500000000.0;               // Magic number if no collision
static double NextCollisionTime = UNKNOWN_COLLISION_TIME; // Time to next collision

// Initialize the balls
static void create_golyok() {
    BallCount = BALL_COLUMNS * BALL_ROWS;
    Balls = new ball[BALL_COLUMNS * BALL_ROWS];
    for (int j = 0; j < BALL_COLUMNS; j++) {
        for (int i = 0; i < BALL_ROWS; i++) {
            int offset = j + i * 3;
            if (j == 0) {
                Balls[offset].radius = 24.0;
            } else if (j == 1) {
                Balls[offset].radius = 30.0;
            } else if (j == 2) {
                Balls[offset].radius = 50.0;
            }
            Balls[offset].keyframe_time = 0;
            Balls[offset].v.x = 0.0;
            Balls[offset].v.y = 0.0;
            Balls[offset].keyframe_r.x = (double)(200 * (SCREEN_WIDTH / 640) + 120 * (SCREEN_WIDTH / 640) * j);
            Balls[offset].keyframe_r.y = (double)(120 * (SCREEN_HEIGHT / 480) * (i + 1));
            Balls[offset].keyframe_rotation = 0.0;
            Balls[offset].current_rotation = 0.0;
            Balls[offset].angular_velocity = 0.0;
        }
    }
    // Choose a random starting angle for the top-left ball
    srand((unsigned int)time(0));
    double angle = random_range(1000) * HalfPi / 1000.0;
    Balls[0].v.x = -sin(angle * 0.999 + 0.0005);
    Balls[0].v.y = -cos(angle * 0.999 + 0.0005);
    return;
}

// Initialize the balls and collision system
void balls_init() {
    // Create balls
    create_golyok();

    // Create collision grid
    NextCollisionTime = UNKNOWN_COLLISION_TIME;
    ElaspedTimeSinceKeyframe = 0.0;
    if (BallsInitialized) {
        internal_error("balls_init already initialized!");
    }
    // Allocate a 2D grid of width and height Ngolyo+4
    // The last 4 elements represent the 4 walls
    int enough_memory = 1;
    CollisionTimeLookup = new double*[BallCount + WALL_COUNT];
    if (CollisionTimeLookup) {
        for (int i = 0; i < BallCount + WALL_COUNT; i++) {
            CollisionTimeLookup[i] = nullptr;
        }
        for (int i = 0; i < BallCount + WALL_COUNT; i++) {
            if (!enough_memory) {
                break;
            }
            CollisionTimeLookup[i] = new double[BallCount + WALL_COUNT];
            if (CollisionTimeLookup[i]) {
                for (int j = 0; j < BallCount + WALL_COUNT; j++) {
                    CollisionTimeLookup[i][j] = UNKNOWN_COLLISION_TIME;
                }
            }
            if (!CollisionTimeLookup[i]) {
                enough_memory = 0;
            }
        }
    } else {
        enough_memory = 0;
    }
    if (!enough_memory) {
        if (CollisionTimeLookup) {
            for (int i = 0; i < BallCount + WALL_COUNT; i++) {
                if (CollisionTimeLookup[i]) {
                    delete[] CollisionTimeLookup[i];
                }
            }
            delete[] CollisionTimeLookup;
            CollisionTimeLookup = nullptr;
        }
        internal_error("Out of memory!");
    }
    BallsInitialized = true;
    return;
}

// Update ball positions
void balls_simulate(double dt) {
    // Possibly the first frame is laggy or we want to delay the start of the ball animation so we see it in time
    if (FirstTimeDelay < 1.0) {
        FirstTimeDelay += dt;
        dt = 0.00000000001;
    }
    if (!BallsInitialized) {
        internal_error("balls_simulate not initialized");
        return;
    }
    // Check if a collision will occur before the new time
    double current_time = ElaspedTimeSinceKeyframe + dt;
    if (NextCollisionTime <= -1.0 || NextCollisionTime <= current_time) {
        // Handle all the collisions
        while (true) {
            // Get the next collision time as well as the pair of entities that collide
            int item1, item2;
            double collision_time = get_next_collision_time(&item1, &item2);
            NextCollisionTime = collision_time;

            // Stop if next collision has not yet occurred
            if (collision_time > current_time) {
                break;
            }

            // Handle collision
            collide_two_objects(item1, item2);
        }

        // Update keyframe position of all the balls to the current time
        for (int i = 0; i < BallCount; i++) {
            Balls[i].keyframe_r = Balls[i].keyframe_r + (current_time - Balls[i].keyframe_time) * Balls[i].v;
            Balls[i].current_r = Balls[i].keyframe_r;

            Balls[i].keyframe_rotation += (current_time - Balls[i].keyframe_time) * Balls[i].angular_velocity;
            Balls[i].current_rotation = Balls[i].keyframe_rotation;

            Balls[i].keyframe_time = 0.0;
        }

        // Update collision time to be relative to current time, skipping unused parts of the array
        for (int i = 0; i < BallCount; i++) {
            for (int j = i + 1; j < BallCount + WALL_COUNT; j++) {
                CollisionTimeLookup[i][j] -= current_time;
            }
        }

        // Reset keyframe time to current time
        NextCollisionTime -= current_time;
        ElaspedTimeSinceKeyframe = 0.0;
        return;
    }
    // No collisions - just update position
    ElaspedTimeSinceKeyframe = current_time;
    for (int i = 0; i < BallCount; ++i) {
        Balls[i].current_r = Balls[i].keyframe_r + (ElaspedTimeSinceKeyframe * Balls[i].v);
        Balls[i].current_rotation = Balls[i].keyframe_rotation + (ElaspedTimeSinceKeyframe * Balls[i].angular_velocity);
    }
}