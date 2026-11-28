#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int test_orientation(int flip, int use_stride, const char *label)
{
    int w = 64, h = 40, comp = 3; // RGB
    int stride_extra = use_stride ? 13 : 0;
    int row_bytes = w * comp;
    int stride = row_bytes + stride_extra;
    unsigned char *img = (unsigned char *)calloc(stride, h);

    // Top half (rows 0..h/2-1): RED (255,0,0)
    // Bottom half (rows h/2..h-1): BLUE (0,0,255)
    for (int r = 0; r < h; r++) {
        unsigned char *row = img + r * stride;
        unsigned char r_val = (r < h/2) ? 255 : 0;
        unsigned char b_val = (r < h/2) ? 0 : 255;
        for (int c = 0; c < w; c++) {
            row[c*comp + 0] = r_val;
            row[c*comp + 1] = 0;
            row[c*comp + 2] = b_val;
        }
    }

    stbi_flip_vertically_on_write(flip);

    char png_name[256], jpg_name[256];
    snprintf(png_name, sizeof(png_name), "test_%s.png", label);
    snprintf(jpg_name, sizeof(jpg_name), "test_%s.jpg", label);

    // Write PNG first, then JPEG
    if (!stbi_write_png(png_name, w, h, comp, img, stride)) {
        fprintf(stderr, "Failed to write PNG (%s)\n", label);
        free(img); return -1;
    }
    if (!stbi_write_jpg(jpg_name, w, h, comp, img, 95)) {
        fprintf(stderr, "Failed to write JPEG (%s)\n", label);
        free(img); return -1;
    }

    // Read back
    int pw, ph, pc, jw, jh, jc;
    unsigned char *png = stbi_load(png_name, &pw, &ph, &pc, 0);
    unsigned char *jpg = stbi_load(jpg_name, &jw, &jh, &jc, 0);

    if (!png || !jpg) { fprintf(stderr, "Failed to read back (%s)\n", label); free(img); return -1; }

    int prs = pw * pc, jrs = jw * jc;

    // Check top row: what color dominates?
    int png_top_r = png[0], png_top_b = png[2];
    int jpg_top_r = jpg[0], jpg_top_b = jpg[2];
    int png_bot_r = png[(ph-1)*prs], png_bot_b = png[(ph-1)*prs+2];
    int jpg_bot_r = jpg[(jh-1)*jrs], jpg_bot_b = jpg[(jh-1)*jrs+2];

    const char *png_top = (png_top_r > 200) ? "RED" : (png_top_b > 200) ? "BLUE" : "MIXED";
    const char *jpg_top = (jpg_top_r > 200) ? "RED" : (jpg_top_b > 200) ? "BLUE" : "MIXED";
    const char *png_bot = (png_bot_r > 200) ? "RED" : (png_bot_b > 200) ? "BLUE" : "MIXED";
    const char *jpg_bot = (jpg_bot_r > 200) ? "RED" : (jpg_bot_b > 200) ? "BLUE" : "MIXED";

    printf("\n=== %s (flip=%d, stride_extra=%d) ===\n", label, flip, stride_extra);
    printf("PNG  top=%s(R=%d,B=%d) bot=%s(R=%d,B=%d)\n", png_top, png_top_r, png_top_b, png_bot, png_bot_r, png_bot_b);
    printf("JPEG top=%s(R=%d,B=%d) bot=%s(R=%d,B=%d)\n", jpg_top, jpg_top_r, jpg_top_b, jpg_bot, jpg_bot_r, jpg_bot_b);

    // With flip=ON: source top half is RED (rows 0-19), bottom half BLUE (rows 20-39)
    // Output top should be BLUE (source bottom), output bottom should be RED (source top)
    const char *expected_top = flip ? "BLUE" : "RED";
    const char *expected_bot = flip ? "RED" : "BLUE";

    int png_ok = (strcmp(png_top, expected_top) == 0) && (strcmp(png_bot, expected_bot) == 0);
    int jpg_ok = (strcmp(jpg_top, expected_top) == 0) && (strcmp(jpg_bot, expected_bot) == 0);

    printf("PNG  orientation: %s\n", png_ok ? "CORRECT" : "WRONG");
    printf("JPEG orientation: %s\n", jpg_ok ? "CORRECT" : "WRONG");

    if (png_ok && jpg_ok)
        printf("Result: MATCH\n");
    else if (png_ok && !jpg_ok)
        printf("Result: BUG - JPEG differs from PNG\n");
    else if (!png_ok && jpg_ok)
        printf("Result: BUG - PNG differs from JPEG\n");
    else
        printf("Result: BOTH WRONG (unexpected)\n");

    stbi_image_free(png);
    stbi_image_free(jpg);
    free(img);
    return (png_ok == jpg_ok) ? 0 : 1;
}

int main(void)
{
    int failures = 0;

    // Test 1: flip=ON, stride=EXTRA (the bug scenario)
    failures += test_orientation(1, 1, "flip_on_stride");

    // Test 2: flip=OFF, stride=EXTRA
    failures += test_orientation(0, 1, "noflip_stride");

    // Test 3: flip=ON, stride=normal
    failures += test_orientation(1, 0, "flip_on_nostride");

    // Test 4: flip=OFF, stride=normal
    failures += test_orientation(0, 0, "noflip_nostride");

    printf("\n=== SUMMARY: %d failures ===\n", failures);
    return failures;
}
