#include <math.h>
#include "mic_perspective.h"

#define SIN_TURN                0.6428f     // 40 degrees to the right
#define COS_TURN                0.7660f
#define SIN_TILT                0.5736f     // 35 degrees from above
#define COS_TILT                0.8192f
#define EYE_DISTANCE            70.0f
#define ZOOM                    1200.0f
#define CENTER_X                292.0f      // pixel of the origin
#define CENTER_Y                122.0f
#define Z_LENGTH                1.6f        // of a step
#define STEPS_PER_UNIT          10.0f
#define CORNERS                 4

static const tVector Right = {COS_TURN, 0, -SIN_TURN};
static const tVector Up = {-SIN_TURN * SIN_TILT, COS_TILT, -COS_TURN * SIN_TILT};
static const tVector Forward = {-SIN_TURN * COS_TILT, -SIN_TILT, -COS_TURN * COS_TILT};

static float multiply(tVector a, tVector b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

tMicPoint mic_perspective_project(tVector point)
{
    float unit = ZOOM / (EYE_DISTANCE + multiply(point, Forward));

    return (tMicPoint){CENTER_X + multiply(point, Right) * unit, CENTER_Y - multiply(point, Up) * unit, unit};
}

tVector mic_perspective_get_place(float x, float z, float behind)
{
    return (tVector){x, 0, z * Z_LENGTH + behind};
}

tVector mic_perspective_get_eye(void)
{
    return (tVector){-Forward.x * EYE_DISTANCE, -Forward.y * EYE_DISTANCE, -Forward.z * EYE_DISTANCE};
}

tVector mic_perspective_get_direction(float pixel_x, float pixel_y)
{
    float right = (pixel_x - CENTER_X) / ZOOM;
    float up = (CENTER_Y - pixel_y) / ZOOM;

    return (tVector)
    {
        Forward.x + Right.x * right + Up.x * up,
        Forward.y + Right.y * right + Up.y * up,
        Forward.z + Right.z * right + Up.z * up,
    };
}

static float limit(float value, float highest)
{
    return fminf(fmaxf(value, 0.0f), highest);
}

static float round_step(float value)
{
    return roundf(limit(value, MIC_RANGE) * STEPS_PER_UNIT) / STEPS_PER_UNIT;
}

static void find_place(float pixel_x, float pixel_y, float* x, float* z)
{
    tVector eye = mic_perspective_get_eye();
    tVector direction = mic_perspective_get_direction(pixel_x, pixel_y);
    // the whole field looks down, so this never gets 0
    float length = eye.y / fmaxf(-direction.y, 0.01f);

    *x = eye.x + direction.x * length;
    *z = (eye.z + direction.z * length) / Z_LENGTH;
}

// the point of the edge of the grid that looks nearest to the finger
static void move_to_edge(float* pixel_x, float* pixel_y)
{
    static const float Corners[CORNERS][2] = {{0, 0}, {MIC_RANGE, 0}, {MIC_RANGE, MIC_RANGE}, {0, MIC_RANGE}};
    tMicPoint nearest = {0};
    float shortest = INFINITY;

    for (int index = 0; index < CORNERS; index++)
    {
        const float* corner = Corners[index];
        const float* next = Corners[(index + 1) % CORNERS];
        tMicPoint from = mic_perspective_project(mic_perspective_get_place(corner[0], corner[1], 0));
        tMicPoint to = mic_perspective_project(mic_perspective_get_place(next[0], next[1], 0));
        float width = to.x - from.x;
        float height = to.y - from.y;
        float part = limit(((*pixel_x - from.x) * width + (*pixel_y - from.y) * height) / (width * width + height * height), 1.0f);
        tMicPoint point = {.x = from.x + part * width, .y = from.y + part * height};
        float distance = hypotf(*pixel_x - point.x, *pixel_y - point.y);

        if (distance < shortest)
        {
            shortest = distance;
            nearest = point;
        }
    }
    *pixel_x = nearest.x;
    *pixel_y = nearest.y;
}

void mic_perspective_unproject(float pixel_x, float pixel_y, float* x, float* z)
{
    find_place(pixel_x, pixel_y, x, z);
    if ((*x < 0) || (*x > MIC_RANGE) || (*z < 0) || (*z > MIC_RANGE))
    {
        move_to_edge(&pixel_x, &pixel_y);
        find_place(pixel_x, pixel_y, x, z);
    }
    *x = round_step(*x);
    *z = round_step(*z);
}
