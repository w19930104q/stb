#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int w = 32, h = 16, comp = 3;
    unsigned char *img = (unsigned char *)calloc(w * comp, h);

    // Top half RED, bottom half BLUE
    for (int r = 0; r < h; r++) {
        unsigned char *row = img + r * w * comp;
        for (int c = 0; c < w; c++) {
            row[c*comp + 0] = (r < h/2) ? 255 : 0;
            row[c*comp + 1] = 0;
            row[c*comp + 2] = (r < h/2) ? 0 : 255;
        }
    }

    // Test 1: stride=0 (old API equivalent, should use comp*width)
    stbi_flip_vertically_on_write(0);
    stbi_write_jpg("test_bw1.jpg", w, h, comp, img, 0, 95);

    // Test 2: stride=comp*width (explicit, should match test 1)
    stbi_write_jpg("test_bw2.jpg", w, h, comp, img, w*comp, 95);

    int pw1, ph1, pc1, pw2, ph2, pc2;
    unsigned char *jpg1 = stbi_load("test_bw1.jpg", &pw1, &ph1, &pc1, 0);
    unsigned char *jpg2 = stbi_load("test_bw2.jpg", &pw2, &ph2, &pc2, 0);

    printf("Test 1 (stride=0):    top R=%d B=%d\n", jpg1[0], jpg1[2]);
    printf("Test 2 (stride=w*c):  top R=%d B=%d\n", jpg2[0], jpg2[2]);

    int match = (abs(jpg1[0] - jpg2[0]) <= 2) && (abs(jpg1[2] - jpg2[2]) <= 2);
    printf("Stride=0 vs stride=comp*width: %s\n", match ? "MATCH" : "MISMATCH");

    // Test 3: flip=ON with stride=0
    stbi_flip_vertically_on_write(1);
    stbi_write_jpg("test_bw3_flip.jpg", w, h, comp, img, 0, 95);

    unsigned char *jpg3 = stbi_load("test_bw3_flip.jpg", &pw1, &ph1, &pc1, 0);
    printf("\nFlip=ON, stride=0:   top R=%d B=%d (expect BLUE=bottom)\n", jpg3[0], jpg3[2]);
    int flip_ok = (jpg3[2] > 200); // blue at top = source bottom
    printf("Flip direction: %s\n", flip_ok ? "CORRECT" : "WRONG");

    stbi_image_free(jpg1);
    stbi_image_free(jpg2);
    stbi_image_free(jpg3);
    free(img);

    return (match && flip_ok) ? 0 : 1;
}
