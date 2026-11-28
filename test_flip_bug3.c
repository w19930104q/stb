#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    int w = 64, h = 32, comp = 4;
    int stride_extra = 8;
    int row_bytes = w * comp;
    int stride = row_bytes + stride_extra;
    unsigned char *img = (unsigned char *)calloc(stride, h);

    // Gradient: R=row_index
    for (int r = 0; r < h; r++) {
        unsigned char *row = img + r * stride;
        for (int c = 0; c < w; c++) {
            row[c*comp + 0] = (unsigned char)r;
            row[c*comp + 1] = 128;
            row[c*comp + 2] = 128;
            row[c*comp + 3] = 255;
        }
    }

    stbi_flip_vertically_on_write(1);

    // Write PNG with stride
    stbi_write_png("test_a.png", w, h, comp, img, stride);

    // Write JPEG WITHOUT stride (non-strided function)
    stbi_write_jpg("test_b_nostride.jpg", w, h, comp, img, 95);

    // Write JPEG WITH stride (strided function)
    stbi_write_jpg_strided("test_c_strided.jpg", w, h, comp, img, stride, 95);

    // Read back all three
    int pw, ph, pc;
    unsigned char *png = stbi_load("test_a.png", &pw, &ph, &pc, 0);
    unsigned char *jpg_ns = stbi_load("test_b_nostride.jpg", &pw, &ph, &pc, 0);
    unsigned char *jpg_s = stbi_load("test_c_strided.jpg", &pw, &ph, &pc, 0);

    printf("=== Top row (should be source bottom row R=%d) ===\n", h-1);
    printf("PNG (with stride):      R=%d\n", png[0]);
    printf("JPEG (no stride):       R=%d\n", jpg_ns[0]);
    printf("JPEG (strided, stride): R=%d\n", jpg_s[0]);

    printf("\n=== Bottom row (should be source top row R=0) ===\n");
    printf("PNG (with stride):      R=%d\n", png[(ph-1)*pw*pc]);
    printf("JPEG (no stride):       R=%d\n", jpg_ns[(ph-1)*pw*pc]);
    printf("JPEG (strided, stride): R=%d\n", jpg_s[(ph-1)*pw*pc]);

    stbi_image_free(png);
    stbi_image_free(jpg_ns);
    stbi_image_free(jpg_s);
    free(img);
    return 0;
}
