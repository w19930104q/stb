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

    // Each group of 8 rows gets a distinct R value: 0, 40, 80, 120, 160, 200, 240
    // 8 groups of 8 rows = 64 rows total
    for (int r = 0; r < h; r++) {
        unsigned char *row = img + r * stride;
        unsigned char r_val = (unsigned char)((r / 8) * 36); // 0, 36, 72, 108, 144, 180, 216, 252
        for (int c = 0; c < w; c++) {
            row[c*comp + 0] = r_val;
            row[c*comp + 1] = 0;
            row[c*comp + 2] = 128;
            row[c*comp + 3] = 255;
        }
    }

    printf("Source: stride=%d, row_bytes=%d\n", stride, row_bytes);
    printf("Source rows: 0..7=R=0, 8..15=R=36, ..., 56..63=R=252\n");

    stbi_flip_vertically_on_write(1);

    // Write PNG then JPEG - both with correct stride
    stbi_write_png("test_verify.png", w, h, comp, img, stride);
    stbi_write_jpg("test_verify.jpg", w, h, comp, img, stride, 95);

    int pw1, ph1, pc1, pw2, ph2, pc2;
    unsigned char *png = stbi_load("test_verify.png", &pw1, &ph1, &pc1, 0);
    unsigned char *jpg = stbi_load("test_verify.jpg", &pw2, &ph2, &pc2, 0);

    printf("\nPNG: %dx%d comp=%d\n", pw1, ph1, pc1);
    printf("JPEG: %dx%d comp=%d\n", pw2, ph2, pc2);

    // Check representative rows
    int check_rows[] = {0, 4, 8, 12, 31, 32, 56, 60, 63};
    int all_match = 1;
    printf("\nRow  SrcRow  Exp_R  PNG_R  JPEG_R  Match?\n");
    for (int i = 0; i < 9; i++) {
        int cr = check_rows[i];
        int src_row = 63 - cr;  // flipped
        int expected = (src_row / 8) * 36;
        int png_r = png[cr * pw1 * pc1];
        int jpg_r = jpg[cr * pw2 * pc2];
        int match = (png_r == expected) && (abs(jpg_r - expected) <= 2); // allow JPEG lossy tolerance
        if (!match) all_match = 0;
        printf("%-3d   %-3d     %-3d    %-3d     %-3d      %s\n",
            cr, src_row, expected, png_r, jpg_r, match ? "YES" : "NO");
    }

    printf("\n=== RESULT: %s ===\n", all_match ? "PASS - PNG and JPEG orientations MATCH" : "FAIL - MISMATCH");

    stbi_image_free(png);
    stbi_image_free(jpg);
    free(img);
    return all_match ? 0 : 1;
}
