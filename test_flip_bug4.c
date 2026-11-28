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

    printf("Source stride=%d, row_bytes=%d\n", stride, row_bytes);
    printf("Source row 0 R=%d, row %d R=%d\n", img[0], h-1, img[(h-1)*stride]);

    stbi_flip_vertically_on_write(1);

    // Write PNG with stride
    stbi_write_png("test_a.png", w, h, comp, img, stride);

    // Write JPEG WITHOUT stride
    stbi_write_jpg("test_b.jpg", w, h, comp, img, 95);

    // Write JPEG WITH stride
    stbi_write_jpg_strided("test_c.jpg", w, h, comp, img, stride, 95);

    // Read back with per-file dimensions
    int pw1, ph1, pc1, pw2, ph2, pc2, pw3, ph3, pc3;
    unsigned char *png = stbi_load("test_a.png", &pw1, &ph1, &pc1, 0);
    unsigned char *jpg_ns = stbi_load("test_b.jpg", &pw2, &ph2, &pc2, 0);
    unsigned char *jpg_s = stbi_load("test_c.jpg", &pw3, &ph3, &pc3, 0);

    int png_rs = pw1 * pc1;
    int jpg_ns_rs = pw2 * pc2;
    int jpg_s_rs = pw3 * pc3;

    printf("\nPNG: %dx%d comp=%d\n", pw1, ph1, pc1);
    printf("JPEG(nostride): %dx%d comp=%d\n", pw2, ph2, pc2);
    printf("JPEG(strided):  %dx%d comp=%d\n", pw3, ph3, pc3);

    printf("\n=== Top row (expect R=%d from source bottom) ===\n", h-1);
    printf("PNG (stride=%-3d):    R=%-3d\n", stride, png[0]);
    printf("JPEG (stride=%-3d):   R=%-3d\n", row_bytes, jpg_ns[0]);
    printf("JPEG (stride=%-3d):   R=%-3d\n", stride, jpg_s[0]);

    printf("\n=== Bottom row (expect R=0 from source top) ===\n");
    printf("PNG (stride=%-3d):    R=%-3d\n", stride, png[(ph1-1)*png_rs]);
    printf("JPEG (stride=%-3d):   R=%-3d\n", row_bytes, jpg_ns[(ph2-1)*jpg_ns_rs]);
    printf("JPEG (stride=%-3d):   R=%-3d\n", stride, jpg_s[(ph3-1)*jpg_s_rs]);

    stbi_image_free(png);
    stbi_image_free(jpg_ns);
    stbi_image_free(jpg_s);
    free(img);
    return 0;
}
