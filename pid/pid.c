#include "pid.h"

//I term
#define DT 0.01f
#define I_MAX 40.0f  // clamp on I
#define KI 8.0f
static float integral = 0;

//D term
#define KD     0.1f
#define ALPHA  0.2f  // filter strength
static float prevError    = 0;   // last tick's error, for the rate
static float rateFiltered = 0;   // smoothed rate, for the D term

// P term
#define KP 5.0f

static uint8_t firstTick = 1; // global, set back to 1 by pidReset()

int16_t pidUpdate(float error) {

    // at the top of pidUpdate():
    if (firstTick) {
        prevError = error; // pretend the last reading equalled this one
        firstTick = 0;
    }

    // 1. I part: same as piUpdate (integral, clamp)
    float I = 0;
    integral += error * DT;
    if (integral >= I_MAX/KI){integral = I_MAX/KI;}
    if (integral <= -I_MAX/KI){integral = -I_MAX/KI;}

    // 2. rate = (error - prevError) / DT
    float D = 0;
    float rate = (error - prevError) / DT;

    // 3. rateFiltered = rateFiltered + ALPHA * (rate - rateFiltered)
    rateFiltered = rateFiltered + (ALPHA * (rate - rateFiltered));

    // 4. prevError = error   ← save it for the next tick
    float P = 0;
    prevError = error;

    // 5. P = KP * error, I = KI * integral, D = KD * rateFiltered
    P = KP * error;
    I = integral * KI;
    D = KD * rateFiltered;

    // 6. return P + I + D
    return P + I + D;
}

void pidReset(void) {
    // integral = 0, rateFiltered = 0, prevError = ?
    integral = 0;
    rateFiltered = 0;
    firstTick = 1;
}
