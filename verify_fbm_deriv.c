// Verification: fBM 4-octave derivatives vs central-difference estimate
// Identifier: 分形噪声跨尺度求导时坐标和振幅使用同一层身份
#define STB_PERLIN_IMPLEMENTATION
#include "stb_perlin.h"
#include <stdio.h>
#include <math.h>

int main(void)
{
    float lacunarity = 2.0f;
    float gain       = 0.5f;
    int   octaves    = 4;
    float eps        = 0.001f;   /* h=1e-3 balances truncation vs roundoff */

    float test_pts[][3] = {
        { 0.37f,  0.52f,  0.19f},
        { 1.83f,  2.41f,  0.77f},
        { 3.14f,  1.59f,  2.65f},
        {-0.91f, -1.23f, -0.44f},
        { 5.01f,  3.33f,  1.11f},
        { 7.77f, -2.22f,  4.44f},
    };
    int npts = sizeof(test_pts) / sizeof(test_pts[0]);

    printf("=== fBM derivatives verification ===\n");
    printf("lacunarity=%.1f  gain=%.1f  octaves=%d  eps=%.6f\n\n",
           lacunarity, gain, octaves, eps);
    printf("%-6s %-10s %-10s %-10s %-10s %-10s\n",
           "pt", "dx(analyt)", "dx(central)", "diff_x",
           "dy(analyt)", "dy(central)");

    float max_err_x = 0, max_err_y = 0, max_err_z = 0;

    for (int p = 0; p < npts; p++) {
        float x = test_pts[p][0];
        float y = test_pts[p][1];
        float z = test_pts[p][2];

        float dx, dy, dz;
        float val = stb_perlin_fbm_noise3_derivatives(
            x, y, z, lacunarity, gain, octaves, &dx, &dy, &dz);

        float v_rx = stb_perlin_fbm_noise3_derivatives(
            x + eps, y, z, lacunarity, gain, octaves, 0, 0, 0);
        float v_lx = stb_perlin_fbm_noise3_derivatives(
            x - eps, y, z, lacunarity, gain, octaves, 0, 0, 0);
        float cdx = (v_rx - v_lx) / (2.0f * eps);

        float v_ry = stb_perlin_fbm_noise3_derivatives(
            x, y + eps, z, lacunarity, gain, octaves, 0, 0, 0);
        float v_ly = stb_perlin_fbm_noise3_derivatives(
            x, y - eps, z, lacunarity, gain, octaves, 0, 0, 0);
        float cdy = (v_ry - v_ly) / (2.0f * eps);

        float v_rz = stb_perlin_fbm_noise3_derivatives(
            x, y, z + eps, lacunarity, gain, octaves, 0, 0, 0);
        float v_lz = stb_perlin_fbm_noise3_derivatives(
            x, y, z - eps, lacunarity, gain, octaves, 0, 0, 0);
        float cdz = (v_rz - v_lz) / (2.0f * eps);

        float err_x = fabsf(dx - cdx);
        float err_y = fabsf(dy - cdy);
        float err_z = fabsf(dz - cdz);

        if (err_x > max_err_x) max_err_x = err_x;
        if (err_y > max_err_y) max_err_y = err_y;
        if (err_z > max_err_z) max_err_z = err_z;

        printf("[%d]  %+.6f %+.6f  %8.6f  %+.6f %+.6f\n",
               p, dx, cdx, err_x, dy, cdy);
        printf("      dz: anal=%+.6f  cent=%+.6f  err=%8.6f\n",
               dz, cdz, err_z);
        printf("      fbm_val=%.6f\n", val);
    }

    printf("\n--- max absolute errors ---\n");
    printf("  dx: %.6f\n", max_err_x);
    printf("  dy: %.6f\n", max_err_y);
    printf("  dz: %.6f\n", max_err_z);

    /* single-octave baseline invariance */
    printf("\n=== Single-octave baseline check ===\n");
    for (int p = 0; p < npts; p++) {
        float x = test_pts[p][0];
        float y = test_pts[p][1];
        float z = test_pts[p][2];
        float ref = stb_perlin_fbm_noise3(x, y, z, lacunarity, gain, 1);
        float val = stb_perlin_fbm_noise3_derivatives(
            x, y, z, lacunarity, gain, 1, 0, 0, 0);
        printf("[%d] ref=%.6f  deriv=%.6f  match=%s\n",
               p, ref, val, (fabsf(ref - val) < 1e-6f) ? "OK" : "FAIL");
    }

    /* per-octave amplitude-once check:
       octave i should contribute exactly amp_i * noise(freq_i * x)
       and amp_i * freq_i * deriv(freq_i * x).  Verify by running
       fBM with octaves=2 and comparing first two octaves individually. */
    printf("\n=== Per-octave amplitude-once check (2 octaves) ===\n");
    for (int p = 0; p < npts; p++) {
        float x = test_pts[p][0];
        float y = test_pts[p][1];
        float z = test_pts[p][2];

        /* octave 0 alone: freq=1, amp=1 */
        float o0_val, o0_dx, o0_dy, o0_dz;
        o0_val = stb__perlin_noise3_internal_deriv(x, y, z, 0, 0, 0, 0,
                    &o0_dx, &o0_dy, &o0_dz);
        /* octave 1 alone: freq=2, amp=0.5, at scaled coords */
        float o1_val, o1_dx, o1_dy, o1_dz;
        o1_val = stb__perlin_noise3_internal_deriv(2*x, 2*y, 2*z, 0, 0, 0, 1,
                    &o1_dx, &o1_dy, &o1_dz);

        /* fBM 2-octave: contributions should be o0 + 0.5*o1 */
        float f2_val, f2_dx, f2_dy, f2_dz;
        f2_val = stb_perlin_fbm_noise3_derivatives(
            x, y, z, lacunarity, gain, 2, &f2_dx, &f2_dy, &f2_dz);

        float expected_val = o0_val + 0.5f * o1_val;
        float expected_dx  = o0_dx + 0.5f * 2.0f * o1_dx;
        float expected_dy  = o0_dy + 0.5f * 2.0f * o1_dy;
        float expected_dz  = o0_dz + 0.5f * 2.0f * o1_dz;

        printf("[%d] val: fbm=%.6f expect=%.6f %s\n", p,
               f2_val, expected_val,
               fabsf(f2_val - expected_val) < 1e-6f ? "OK" : "FAIL");
        printf("    dx:  fbm=%.6f expect=%.6f %s\n", 
               f2_dx, expected_dx,
               fabsf(f2_dx - expected_dx) < 1e-6f ? "OK" : "FAIL");
        printf("    dy:  fbm=%.6f expect=%.6f %s\n",
               f2_dy, expected_dy,
               fabsf(f2_dy - expected_dy) < 1e-6f ? "OK" : "FAIL");
        printf("    dz:  fbm=%.6f expect=%.6f %s\n",
               f2_dz, expected_dz,
               fabsf(f2_dz - expected_dz) < 1e-6f ? "OK" : "FAIL");
    }

    float pass_threshold = 0.01f;
    int all_ok = (max_err_x < pass_threshold &&
                  max_err_y < pass_threshold &&
                  max_err_z < pass_threshold);
    printf("\n=== VERDICT: %s (threshold=%.4f) ===\n",
           all_ok ? "PASS" : "FAIL", pass_threshold);

    return all_ok ? 0 : 1;
}
