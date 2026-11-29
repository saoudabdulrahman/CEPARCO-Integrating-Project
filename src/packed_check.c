#include "grayscale.h"
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif

int packed_extract_check(const char *filename)
{
    BMP bmp;
    size_t blocks = 0, tails = 0;
    int y, x, lane;
    float red[8], green[8], blue[8];

    if (!load_bmp(filename, &bmp)) return 0;
    for (y = 0; y < bmp.height; y++) {
        const unsigned char *row = bmp.data + bmp.pixel_offset +
                                   (size_t)y * bmp.row_stride;
        for (x = 0; x <= bmp.width - 8; x += 8) {
            const unsigned char *src = row + (size_t)x * 3;
            
            packed_bgr8_extract(src, red, green, blue);
            for (lane = 0; lane < 8; lane++) {
                size_t p = (size_t)lane * 3;
                if (blue[lane] != (float)src[p] ||
                    green[lane] != (float)src[p + 1] ||
                    red[lane] != (float)src[p + 2]) {
                    printf("FAIL: packed channel extraction at row %d, x=%d\n",
                           y, x + lane);
                    free(bmp.data);
                    return 0;
                }
            }
            blocks++;
        }
        
        tails += (size_t)(bmp.width - x);
    }
    printf("PASS: packed BGR extraction matches C; image=%dx%d; "
           "SIMD blocks=%zu (8 pixels each); scalar tails=%zu.\n",
           bmp.width, bmp.height, blocks, tails);
    printf("NOTE: extraction prototype only; no packed grayscale or packed benchmarks yet.\n");
    free(bmp.data);
    return 1;
}

#ifdef _WIN32
/* Detect reads past the end of an eight-pixel block. */
int packed_extract_guard_test(void)
{
    SYSTEM_INFO info;
    unsigned char *area, *end_block;
    DWORD old_protect;
    size_t p;
    float r[8], g[8], b[8];
    int i, ok = 1;
    GetSystemInfo(&info);
    p = (size_t)info.dwPageSize;
    area = (unsigned char *)VirtualAlloc(NULL, p * 2,
                    MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!area) { printf("FAIL: VirtualAlloc.\n"); return 0; }
    if (!VirtualProtect(area + p, p, PAGE_NOACCESS, &old_protect)) {
        printf("FAIL: VirtualProtect.\n");
        VirtualFree(area, 0, MEM_RELEASE);
        return 0;
    }
    end_block = area + p - 24;
    for (i = 0; i < 24; i++) end_block[i] = (unsigned char)((i * 37 + 11) & 255);
    packed_bgr8_extract(end_block, r, g, b);
    for (i = 0; i < 8; i++) {
        if (b[i] != (float)end_block[3*i] ||
            g[i] != (float)end_block[3*i+1] ||
            r[i] != (float)end_block[3*i+2]) {
            ok = 0;
            break;
        }
    }
    VirtualFree(area, 0, MEM_RELEASE);
    if (!ok) { printf("FAIL: guard-boundary channel mismatch.\n"); return 0; }
    printf("PASS: packed 24-byte load at a guarded page boundary.\n");
    return 1;
}
#else
/* Same boundary test for non-Windows builds. */
int packed_extract_guard_test(void)
{
    long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *area, *end_block;
    size_t p;
    float r[8], g[8], b[8];
    int i, ok = 1;
    if (page_size < 24) return 0;
    p = (size_t)page_size;
    area = (unsigned char *)mmap(NULL, p * 2, PROT_READ | PROT_WRITE,
                                 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (area == MAP_FAILED) return 0;
    if (mprotect(area + p, p, PROT_NONE) != 0) {
        munmap(area, p * 2);
        return 0;
    }
    end_block = area + p - 24;
    for (i = 0; i < 24; i++) end_block[i] = (unsigned char)((i * 37 + 11) & 255);
    packed_bgr8_extract(end_block, r, g, b);
    for (i = 0; i < 8; i++) {
        if (b[i] != (float)end_block[3*i] ||
            g[i] != (float)end_block[3*i+1] ||
            r[i] != (float)end_block[3*i+2]) {
            ok = 0;
            break;
        }
    }
    munmap(area, p * 2);
    if (!ok) return 0;
    printf("PASS: packed 24-byte load at a guarded page boundary.\n");
    return 1;
}
#endif

static int verify_packed_guard_block(unsigned char *src_end, unsigned char *dst_end,
                                     size_t pixels)
{
    size_t i, bytes = pixels * 3;
    dst_end[-2] = 0xA5;
    dst_end[-1] = 0x5A;
    for (i = 0; i < bytes; i++) {
        src_end[i] = (unsigned char)((i * 37 + 11) & 255);
        dst_end[i] = 0xCC;
    }
    packed_gray_kernel(src_end, dst_end, pixels);
    if (dst_end[-2] != 0xA5 || dst_end[-1] != 0x5A)
        return 0;
    for (i = 0; i < pixels; i++) {
        size_t p = i * 3;
        float blue = (float)src_end[p];
        float green = (float)src_end[p + 1];
        float red = (float)src_end[p + 2];
        unsigned char expected = grayscale_byte((0.299f * red + 0.587f * green) + 0.114f * blue);
        if (dst_end[p] != expected || dst_end[p + 1] != expected || dst_end[p + 2] != expected)
            return 0;
    }
    return 1;
}

#ifdef _WIN32
/* Detect reads or writes past the end of 8-pixel (24B) and 16-pixel (48B) blocks. */
int packed_gray_guard_test(void)
{
    SYSTEM_INFO info;
    unsigned char *src_area, *dst_area;
    DWORD old_protect;
    size_t p;
    int ok = 1;

    GetSystemInfo(&info);
    p = (size_t)info.dwPageSize;
    if (p < 50) return 0;

    src_area = (unsigned char *)VirtualAlloc(NULL, p * 2,
                    MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    dst_area = (unsigned char *)VirtualAlloc(NULL, p * 2,
                    MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!src_area || !dst_area) {
        printf("FAIL: VirtualAlloc.\n");
        if (src_area) VirtualFree(src_area, 0, MEM_RELEASE);
        if (dst_area) VirtualFree(dst_area, 0, MEM_RELEASE);
        return 0;
    }
    if (!VirtualProtect(src_area + p, p, PAGE_NOACCESS, &old_protect) ||
        !VirtualProtect(dst_area + p, p, PAGE_NOACCESS, &old_protect)) {
        printf("FAIL: VirtualProtect.\n");
        VirtualFree(src_area, 0, MEM_RELEASE);
        VirtualFree(dst_area, 0, MEM_RELEASE);
        return 0;
    }

    ok = verify_packed_guard_block(src_area + p - 24, dst_area + p - 24, 8) &&
         verify_packed_guard_block(src_area + p - 48, dst_area + p - 48, 16);

    VirtualFree(src_area, 0, MEM_RELEASE);
    VirtualFree(dst_area, 0, MEM_RELEASE);
    if (!ok) {
        printf("FAIL: packed grayscale guard-boundary mismatch.\n");
        return 0;
    }
    printf("PASS: packed 24-byte load and store at guarded page boundaries.\n");
    return 1;
}
#else
/* Same read/write boundary test for non-Windows builds. */
int packed_gray_guard_test(void)
{
    long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *src_area, *dst_area;
    size_t p;
    int ok = 1;

    if (page_size < 50) return 0;
    p = (size_t)page_size;

    src_area = (unsigned char *)mmap(NULL, p * 2, PROT_READ | PROT_WRITE,
                                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    dst_area = (unsigned char *)mmap(NULL, p * 2, PROT_READ | PROT_WRITE,
                                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (src_area == MAP_FAILED || dst_area == MAP_FAILED) {
        if (src_area != MAP_FAILED) munmap(src_area, p * 2);
        if (dst_area != MAP_FAILED) munmap(dst_area, p * 2);
        return 0;
    }
    if (mprotect(src_area + p, p, PROT_NONE) != 0 ||
        mprotect(dst_area + p, p, PROT_NONE) != 0) {
        munmap(src_area, p * 2);
        munmap(dst_area, p * 2);
        return 0;
    }

    ok = verify_packed_guard_block(src_area + p - 24, dst_area + p - 24, 8) &&
         verify_packed_guard_block(src_area + p - 48, dst_area + p - 48, 16);

    munmap(src_area, p * 2);
    munmap(dst_area, p * 2);
    if (!ok) return 0;
    printf("PASS: packed 24-byte load and store at guarded page boundaries.\n");
    return 1;
}
#endif
