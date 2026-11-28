#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    int w = 64, h = 64, comp = 4;
    int stride_extra = 8;
    int row_bytes = w * comp;
    int stride = row_bytes + stride_extra;
    unsigned char *img = (unsigned char *)calloc(stride, h);

    // Each group of 8 rows gets a distinct R value (0, 10, 20, ...)
    // This avoids JPEG DCT bleeding across block boundaries
    for (int r = 0; r < h; r++) {
        unsigned char *row = img + r * stride;
        unsigned char r_val = (unsigned char)((r / 8) * 40);  // 0, 40, 80, 120, 160, 200, 240, 255
        for (int c = 0; c < w; c++) {
            row[c*comp + 0] = r_val;
            row[c*comp + 1] = 0;
            row[c*comp + 2] = 0;
            row[c*comp + 3] = 255;
        }
    }

    printf("Source: stride=%d, row_bytes=%d\n", stride, row_bytes);
    printf("Source rows: 0..7=R=0, 8..15=R=40, ..., 56..63=R=255\n");
    printf("Source first byte: R=%d\n", img[0]);
    printf("Source last row first byte: R=%d\n", img[(h-1)*stride]);

    stbi_flip_vertically_on_write(1);

    // Write PNG with stride, then JPEG without stride
    stbi_write_png("test_trace.png", w, h, comp, img, stride);
    stbi_write_jpg("test_trace.jpg", w, h, comp, img, 95);

    int pw1, ph1, pc1, pw2, ph2, pc2;
    unsigned char *png = stbi_load("test_trace.png", &pw1, &ph1, &pc1, 0);
    unsigned char *jpg = stbi_load("test_trace.jpg", &pw2, &ph2, &pc2, 0);

    printf("\nPNG: %dx%d comp=%d\n", pw1, ph1, pc1);
    printf("JPEG: %dx%d comp=%d\n", pw2, ph2, pc2);

    // Check rows 0, 7, 8, 15, 56, 63
    int check_rows[] = {0, 7, 8, 15, 56, 63};
    printf("\nRow   Expected_R   PNG_R   JPEG_R\n");
    for (int i = 0; i < 6; i++) {
        int cr = check_rows[i];
        // With flip=ON, output row cr corresponds to source row (63-cr)
        int src_row = 63 - cr;
        int expected = (src_row / 8) * 40;
        int png_r = png[cr * pw1 * pc1];
        int jpg_r = jpg[cr * pw2 * pc2];
        printf("%-3d    %-3d          %-3d      %-3d   %s\n",
            cr, expected, png_r, jpg_r,
            (png_r == jpg_r) ? "" : " <-- MISMATCH");
    }

    stbi_image_free(png);
    stbi_image_free(jpg);
    free(img);
    return 0;
}
