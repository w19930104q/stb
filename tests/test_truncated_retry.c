// 内存图片解码失败后重试不复用半张画布
// Verify: truncated input → explicit fail; retry with complete buffer → clean output.
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_first_last_row(const char *label, stbi_uc *data, int w, int h, int comp)
{
   int c, cx;
   printf("  [%s] dims=%dx%d comp=%d\n", label, w, h, comp);
   printf("    row0 first 4px: ");
   for (cx = 0; cx < 4 && cx < w; cx++) {
      printf("[");
      for (c = 0; c < comp; c++) printf("%02x", data[cx*comp + c]);
      printf("]");
   }
   printf("\n    row%u first 4px: ", (unsigned)(h-1));
   for (cx = 0; cx < 4 && cx < w; cx++) {
      printf("[");
      for (c = 0; c < comp; c++) printf("%02x", data[(h-1)*w*comp + cx*comp + c]);
      printf("]");
   }
   printf("\n");
}

static unsigned char *read_file(const char *path, int *out_len)
{
   FILE *f = fopen(path, "rb");
   long len;
   unsigned char *buf;
   if (!f) return NULL;
   fseek(f, 0, SEEK_END);
   len = ftell(f);
   fseek(f, 0, SEEK_SET);
   buf = (unsigned char*)malloc(len);
   if (!buf) { fclose(f); return NULL; }
   if (fread(buf, 1, len, f) != (size_t)len) { free(buf); fclose(f); return NULL; }
   fclose(f);
   *out_len = (int)len;
   return buf;
}

int main(void)
{
   const char *img_path = "tests/pngsuite/primary/basi3p02.png";
   int full_len;
   unsigned char *full_buf;
   unsigned char *img;
   int ref_x, ref_y, ref_comp;
   unsigned char *ref;
   int ref_len;

   // Read the raw PNG file into a memory buffer
   full_buf = read_file(img_path, &full_len);
   if (!full_buf) {
      printf("SKIP: cannot read %s\n", img_path);
      return 0;
   }
   printf("Loaded raw PNG: %d bytes\n", full_len);

   // Decode reference for pixel comparison
   ref = stbi_load_from_memory(full_buf, full_len, &ref_x, &ref_y, &ref_comp, 4);
   if (!ref) {
      printf("SKIP: cannot decode reference\n");
      free(full_buf);
      return 0;
   }
   ref_len = ref_x * ref_y * 4;
   printf("Reference decode: %dx%d comp=%d  pixel_len=%d\n", ref_x, ref_y, ref_comp, ref_len);

   // ---- Round 1: truncated input must fail with no deliverable pixels ----
   printf("\n=== Round 1: truncated input ===\n");
   {
      int tx=12345, ty=12345, tc=12345;  // sentinel values
      int half_len = full_len / 2;
      unsigned char *img1;

      img1 = stbi_load_from_memory(full_buf, half_len, &tx, &ty, &tc, 4);
      if (img1 != NULL) {
         printf("FAIL R1: truncated decode returned non-NULL (%dx%d comp=%d)\n", tx, ty, tc);
         stbi_image_free(img1);
         free(ref);
         free(full_buf);
         return 1;
      }
      printf("OK   R1: truncated decode returned NULL\n");

      // After failure, dimensions must be zeroed (uncommitted state).
      if (tx != 0 || ty != 0) {
         printf("FAIL R1: x/y not zeroed after failure (x=%d y=%d)\n", tx, ty);
         free(ref);
         free(full_buf);
         return 1;
      }
      if (tc != 0) {
         printf("FAIL R1: comp not zeroed after failure (comp=%d)\n", tc);
         free(ref);
         free(full_buf);
         return 1;
      }
      printf("OK   R1: x/y/comp zeroed after failure (%d,%d,%d)\n", tx, ty, tc);
   }

   // ---- Round 2: complete buffer → clean output, no old residue ----
   printf("\n=== Round 2: complete buffer retry ===\n");
   {
      int tx=0, ty=0, tc=0;

      img = stbi_load_from_memory(full_buf, full_len, &tx, &ty, &tc, 4);
      if (!img) {
         printf("FAIL R2: complete buffer decode returned NULL\n");
         free(ref);
         free(full_buf);
         return 1;
      }
      printf("OK   R2: complete buffer decoded (%dx%d comp=%d)\n", tx, ty, tc);
      print_first_last_row("complete-retry", img, tx, ty, 4);

      // Compare with reference
      if (memcmp(img, ref, ref_len) != 0) {
         printf("FAIL R2: decoded pixels differ from reference (old residue?)\n");
         stbi_image_free(img);
         free(ref);
         free(full_buf);
         return 1;
      }
      printf("OK   R2: pixel-exact match with reference — no stale residue\n");
   }

   stbi_image_free(img);
   free(ref);
   free(full_buf);

   printf("\n=== ALL TESTS PASSED — 内存图片解码失败后重试不复用半张画布 ===\n");
   return 0;
}
