#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "../stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../stb_image_write.h"

static int errors = 0;

#define CHECK(cond, msg) do { \
   if (!(cond)) { fprintf(stderr, "FAIL: %s\n", msg); errors++; } \
   else { printf("  ok: %s\n", msg); } \
} while(0)

int main(void)
{
   int x, y, comp;
   unsigned char *pixels, *png;
   int png_len;
   unsigned char *first_row, *last_row;
   int row_bytes;

   /* 1. Create a small test PNG with known pixel values */
   {
      int w = 16, h = 16;
      unsigned char *img = (unsigned char *)malloc(w * h * 3);
      int r, c;
      for (r = 0; r < h; r++) {
         for (c = 0; c < w; c++) {
            img[(r * w + c) * 3 + 0] = (unsigned char)((r * 16) & 0xff);
            img[(r * w + c) * 3 + 1] = (unsigned char)((c * 16) & 0xff);
            img[(r * w + c) * 3 + 2] = 128;
         }
      }
      png = stbi_write_png_to_mem(img, w * 3, w, h, 3, &png_len);
      free(img);
      CHECK(png != NULL, "wrote PNG to memory");
   }

   /* Record first and last row from a clean complete decode */
   {
      pixels = stbi_load_from_memory(png, png_len, &x, &y, &comp, 3);
      CHECK(pixels != NULL, "complete decode succeeds");
      CHECK(x == 16 && y == 16, "complete decode dimensions 16x16");
      CHECK(comp == 3, "complete decode 3 channels");

      row_bytes = x * comp;
      first_row = (unsigned char *)malloc(row_bytes);
      last_row  = (unsigned char *)malloc(row_bytes);
      memcpy(first_row, pixels, row_bytes);
      memcpy(last_row, pixels + (y - 1) * row_bytes, row_bytes);

      printf("  first row[0..5] = %02x %02x %02x %02x %02x %02x\n",
             first_row[0], first_row[1], first_row[2],
             first_row[3], first_row[4], first_row[5]);
      printf("  last  row[0..5] = %02x %02x %02x %02x %02x %02x\n",
             last_row[0], last_row[1], last_row[2],
             last_row[3], last_row[4], last_row[5]);

      STBI_FREE(pixels);
   }

   /* 2. Truncated input: must fail and zero out x/y/comp */
   {
      int half = png_len / 3;

      x = 99; y = 99; comp = 99;
      pixels = stbi_load_from_memory(png, half, &x, &y, &comp, 3);
      CHECK(pixels == NULL, "truncated decode returns NULL");
      CHECK(x == 0 && y == 0 && comp == 0,
            "truncated decode zeros out x/y/comp");

      if (pixels) STBI_FREE(pixels);
   }

   /* 3. Retry with complete data: must produce clean image */
   {
      x = 0; y = 0; comp = 0;
      pixels = stbi_load_from_memory(png, png_len, &x, &y, &comp, 3);
      CHECK(pixels != NULL, "retry complete decode succeeds");
      CHECK(x == 16 && y == 16, "retry decode dimensions 16x16");
      CHECK(comp == 3, "retry decode 3 channels");

      CHECK(memcmp(pixels, first_row, row_bytes) == 0,
            "retry decode first row matches original");

      CHECK(memcmp(pixels + (y - 1) * row_bytes, last_row, row_bytes) == 0,
            "retry decode last row matches original");

      printf("  retry first row[0..5] = %02x %02x %02x %02x %02x %02x\n",
             pixels[0], pixels[1], pixels[2],
             pixels[3], pixels[4], pixels[5]);
      printf("  retry last  row[0..5] = %02x %02x %02x %02x %02x %02x\n",
             pixels[(y-1)*row_bytes+0], pixels[(y-1)*row_bytes+1],
             pixels[(y-1)*row_bytes+2], pixels[(y-1)*row_bytes+3],
             pixels[(y-1)*row_bytes+4], pixels[(y-1)*row_bytes+5]);

      STBI_FREE(pixels);
   }

   /* 4. Second round with different cut point */
   {
      int cut = png_len * 2 / 3;

      x = 99; y = 99; comp = 99;
      pixels = stbi_load_from_memory(png, cut, &x, &y, &comp, 3);
      CHECK(pixels == NULL, "round2 truncated decode returns NULL");
      CHECK(x == 0 && y == 0 && comp == 0,
            "round2 truncated decode zeros x/y/comp");
      if (pixels) STBI_FREE(pixels);

      x = 0; y = 0; comp = 0;
      pixels = stbi_load_from_memory(png, png_len, &x, &y, &comp, 3);
      CHECK(pixels != NULL, "round2 retry decode succeeds");
      CHECK(x == 16 && y == 16, "round2 retry dimensions 16x16");
      CHECK(memcmp(pixels, first_row, row_bytes) == 0,
            "round2 retry first row matches");
      CHECK(memcmp(pixels + (y-1)*row_bytes, last_row, row_bytes) == 0,
            "round2 retry last row matches");
      STBI_FREE(pixels);
   }

   STBI_FREE(png);
   free(first_row);
   free(last_row);

   if (errors) {
      fprintf(stderr, "\n%d test(s) FAILED\n", errors);
      return 1;
   }
   printf("\nAll tests passed.\n");
   return 0;
}
