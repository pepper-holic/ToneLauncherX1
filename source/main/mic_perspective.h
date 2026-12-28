#ifndef _MIC_PERSPECTIVE_H
#define _MIC_PERSPECTIVE_H

// Speaker cabinet seen from the upper right. The origin is the middle of the speaker,
// x goes to the right edge, y up and z out of the speaker to the microphones. 10 is the radius of the cone
// The distance of the microphones is drawn longer than x, so that a finger can set it better
#define MIC_RANGE               10.0f       // of X and Z of the microphones, y is always 0

typedef struct
{
    float x;
    float y;
    float z;
} tVector;

typedef struct
{
    float x;                                // pixels
    float y;
    float unit;                             // pixels for a length of 1, larger if it is nearer to the viewer
} tMicPoint;

tMicPoint mic_perspective_project(tVector point);

// place of a microphone, behind: a part of it that is further away from the speaker
tVector mic_perspective_get_place(float x, float z, float behind);

// what a pixel shows: all points at eye + n * direction
tVector mic_perspective_get_eye(void);
tVector mic_perspective_get_direction(float pixel_x, float pixel_y);

// position of a microphone, limited to its range and rounded to the shown steps of 0.1
void mic_perspective_unproject(float pixel_x, float pixel_y, float* x, float* z);

#endif
