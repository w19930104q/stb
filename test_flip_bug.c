#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

int main(void)
{
    int w = 64, h = 32, comp = 4; // RGBA
    int stride_extra = 8; // extra bytes per row
    int row_bytes = w * comp;
    int stride = row_bytes + stride_extra;
    unsigned char *img = (unsigned char *)calloc(stride, h);

    // Fill with a vertical gradient: row r gets value r in R channel
    for (int r = 0; r < h; r++) {
        unsigned char *row = img + r * stride;
        for (int c = 0; c < w; c++) {
            row[c*comp + 0] = (unsigned char)r;       // R = row index
            row[c*comp + 1] = (unsigned char)(255-r);  // G = inverse
            row[c*comp + 2] = 128;                     // B
            row[c*comp + 3] = 255;                     // A
        }
    }

    printf("Source image: %dx%d, comp=%d, stride=%d (row_bytes=%d)\n", w, h, comp, stride, row_bytes);
    printf("Source row 0: R=%d G=%d\n", img[0], img[1]);
    printf("Source row %d: R=%d G=%d\n", h-1, img[(h-1)*stride], img[(h-1)*stride+1]);

    // Enable vertical flip
    stbi_flip_vertically_on_write(1);

    // Write PNG first
    if (!stbi_write_png("test_flip_bug.png", w, h, comp, img, stride)) {
        fprintf(stderr, "Failed to write PNG\n");
        return 1;
    }
    printf("PNG written.\n");

    // Then write JPEG
    if (!stbi_write_jpg("test_flip_bug.jpg", w, h, comp, img, 95)) {
        fprintf(stderr, "Failed to write JPEG\n");
        return 1;
    }
    printf("JPEG written.\n");

    // Read back both
    int pw, ph, pcomp;
    unsigned char *png_data = stbi_load("test_flip_bug.png", &pw, &ph, &pcomp, 0);
    if (!png_data) { fprintf(stderr, "Failed to read PNG\n"); return 1; }
    printf("\nPNG read back: %dx%d comp=%d\n", pw, ph, pcomp);

    int jw, jh, jcomp;
    unsigned char *jpg_data = stbi_load("test_flip_bug.jpg", &jw, &jh, &jcomp, 0);
    if (!jpg_data) { fprintf(stderr, "Failed to read JPEG\n"); return 1; }
    printf("JPEG read back: %dx%d comp=%d\n", jw, jh, jcomp);

    // Compare first and last rows
    int png_row_bytes = pw * pcomp;
    int jpg_row_bytes = jw * jcomp;

    printf("\n--- First row (top) ---\n");
    printf("PNG:  R=%d G=%d B=%d\n", png_data[0], png_data[1], png_data[2]);
    printf("JPEG: R=%d G=%d B=%d\n", jpg_data[0], jpg_data[1], jpg_data[2]);

    printf("\n--- Last row (bottom) ---\n");
    printf("PNG:  R=%d G=%d B=%d\n",
        png_data[(ph-1)*png_row_bytes], png_data[(ph-1)*png_row_bytes+1], png_data[(ph-1)*png_row_bytes+2]);
    printf("JPEG: R=%d G=%d B=%d\n",
        jpg_data[(jh-1)*jpg_row_bytes], jpg_data[(jh-1)*jpg_row_bytes+1], jpg_data[(jh-1)*jpg_row_bytes+2]);

    // Direction check:
    // With flip=ON, the top row of output should be the BOTTOM row of source (row h-1)
    // Source row h-1 has R=h-1=31, G=255-31=224
    printf("\n--- Direction check ---\n");
    printf("Expected top row (flipped): R=%d G=%d\n", h-1, 255-(h-1));
    printf("PNG top row:  R=%d G=%d\n", png_data[0], png_data[1]);
    printf("JPEG top row: R=%d G=%d\n", jpg_data[0], jpg_data[1]);

    int png_ok = (png_data[0] == h-1);
    int jpg_ok = (jpg_data[0] == h-1);

    printf("\nPNG direction: %s\n", png_ok ? "CORRECT (flipped)" : "WRONG");
    printf("JPEG direction: %s\n", jpg_ok ? "CORRECT (flipped)" : "WRONG");

    if (png_ok != jpg_ok) {
        printf("\n*** BUG: PNG and JPEG have DIFFERENT orientations! ***\n");
    } else if (png_ok && jpg_ok) {
        printf("\nBoth match (both flipped correctly).\n");
    }

    // Cleanup
    stbi_image_free(png_data);
    stbi_image_free(jpg_data);
    free(img);

    return (png_ok == jpg_ok) ? 0 : 1;
}
