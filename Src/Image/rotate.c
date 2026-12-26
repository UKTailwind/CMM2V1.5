#include "rotate.h"
#include "array_utility.h"
#include "bilinear_interpolation.h"
#include <stdio.h>
#include <math.h>
extern void CheckSDCard(void);
extern void routinechecks(int all);
#define ROTATE_EDGE 0.01f                           // more than the rounding of a turn across 1920 pixels (0.0005 or so)

unsigned char*** rotate (unsigned char*** input, int M_in, int N_in, float rotation_factor)
{
    // Prompt the user.

    // Prepare the output files.
    uint8_t*** output = alloc3df(3, M_in, N_in);

    // Define the center of the image.
    float vertical_center = floorf(M_in / 2);
    float horizontal_center = floorf(N_in / 2);
    if(fabsf((float)M_in/2.0-floorf(M_in / 2))<0.2)vertical_center-=0.5;
    if(fabsf((float)N_in/2.0-floorf(N_in / 2))<0.2)horizontal_center-=0.5;
    // Loop through each pixel of the new image, select the new vertical
    // and horizontal positions, and interpolate the image to make the change.
    int i, j, k;
    float angle = rotation_factor * (float) Pi / 180;
    float cosangle=cosf(angle), sinangle=sinf(angle);
    for (i = 0; i < M_in; ++i) {
    	routinechecks(1);
        for (j = 0; j < N_in; ++j) {
            //    // Figure out how rotated we want the image.
             float vertical_position = cosangle *
            		  ((float)i - vertical_center) + sinangle *  ((float)j - horizontal_center)
                + vertical_center;
            float horizontal_position = -sinangle *
            		 ((float)i - vertical_center) + cosangle *  ((float)j - horizontal_center)
                + horizontal_center;

            // Skip a position outside the image, from its first row and
            // column to its last. One outside by a rounding error is on
            // the edge: a quarter turn lost up to two of them (issue #25).
            if (vertical_position < -ROTATE_EDGE || vertical_position > M_in - 1 + ROTATE_EDGE ||
                horizontal_position < -ROTATE_EDGE || horizontal_position > N_in - 1 + ROTATE_EDGE) continue;
            if (vertical_position < 0) vertical_position = 0;
            if (vertical_position > M_in - 1) vertical_position = M_in - 1;
            if (horizontal_position < 0) horizontal_position = 0;
            if (horizontal_position > N_in - 1) horizontal_position = N_in - 1;

            // Figure out the four locations (and then, four pixels)
            // that we must interpolate from the original image. On the
            // last row or column the next one counts for nothing: it is
            // the same one, as there is no other (they were left out).
            int top = floor(vertical_position);
            int bottom = top + 1 < M_in ? top + 1 : top;
            int left = floor(horizontal_position);
            int right = left + 1 < N_in ? left + 1 : left;

            // Interpolate the pixel according to the dimensions set above
            // and set the resulting pixel, to the nearest level (cut off,
            // a hair below a level was the level below it).
            for (k = 0; k < 3; k++) {
                float interpolated = bilinearly_interpolate(top, bottom,
                    left, right, horizontal_position, vertical_position,
                    input[k]);
                output[k][i][j] = (uint8_t)(interpolated + 0.5f);
            }
        }
    }

    return output;
}


