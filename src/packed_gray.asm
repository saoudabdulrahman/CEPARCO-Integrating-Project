; Direct packed-BGR -> packed grayscale, eight 24-bit pixels per iteration.
; Windows x64: RCX = source row pointer, RDX = output row pointer,
; R8 = number of pixels (must be a multiple of eight).
; All SIMD temporaries use volatile XMM/YMM0-5; no callee-saved registers.
; Each iteration reads exactly 24 bytes and writes exactly 24 bytes.

bits 64
default rel

section .rdata align=16
align 16
b_first: db 0,3,6,9,12,15,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80
align 16
b_last:  db 0x80,0x80,0x80,0x80,0x80,0x80,2,5,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80
align 16
g_first: db 1,4,7,10,13,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80
align 16
g_last:  db 0x80,0x80,0x80,0x80,0x80,0,3,6,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80
align 16
r_first: db 2,5,8,11,14,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80
align 16
r_last:  db 0x80,0x80,0x80,0x80,0x80,1,4,7,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80

; Replicate grayscale bytes 0..7 into 24 interleaved BGR destination bytes.
align 16
out_first: db 0,0,0,1,1,1,2,2,2,3,3,3,4,4,4,5
align 16
out_last:  db 5,5,6,6,6,7,7,7,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80
red_weight:   dd 0.299
green_weight: dd 0.587
blue_weight:  dd 0.114
max_gray:     dd 255.0

section .text
    global packed_gray_kernel
packed_gray_kernel:
    ; Each whole block has eight pixels; the C caller handles scalar tails.
    shr r8, 3
    jz .done

    vbroadcastss ymm3, [red_weight]
    vbroadcastss ymm4, [green_weight]
    vbroadcastss ymm5, [blue_weight]

.loop:
    ; Red: each channel reads the same bounded 16B + 8B input block.
    vmovdqu xmm0, [rcx]
    vmovq   xmm1, [rcx + 16]
    vpshufb xmm0, xmm0, [r_first]
    vpshufb xmm1, xmm1, [r_last]
    vpor xmm0, xmm0, xmm1
    vpmovzxbd ymm0, xmm0
    vcvtdq2ps ymm0, ymm0
    vmulps ymm2, ymm0, ymm3

    ; Green: accumulate (red*0.299f + green*0.587f).
    vmovdqu xmm0, [rcx]
    vmovq   xmm1, [rcx + 16]
    vpshufb xmm0, xmm0, [g_first]
    vpshufb xmm1, xmm1, [g_last]
    vpor xmm0, xmm0, xmm1
    vpmovzxbd ymm0, xmm0
    vcvtdq2ps ymm0, ymm0
    vmulps ymm0, ymm0, ymm4
    vaddps ymm2, ymm2, ymm0

    ; Blue: finish ((red*0.299f + green*0.587f) + blue*0.114f).
    vmovdqu xmm0, [rcx]
    vmovq   xmm1, [rcx + 16]
    vpshufb xmm0, xmm0, [b_first]
    vpshufb xmm1, xmm1, [b_last]
    vpor xmm0, xmm0, xmm1
    vpmovzxbd ymm0, xmm0
    vcvtdq2ps ymm0, ymm0
    vmulps ymm0, ymm0, ymm5
    vaddps ymm2, ymm2, ymm0

    ; Clamp, ties-to-even rounding, float-to-int, saturating byte packing.
    vxorps ymm0, ymm0, ymm0
    vmaxps ymm2, ymm2, ymm0
    vbroadcastss ymm0, [max_gray]
    vminps ymm2, ymm2, ymm0
    vroundps ymm2, ymm2, 8
    vcvttps2dq ymm2, ymm2
    vextracti128 xmm0, ymm2, 1
    vpackssdw xmm2, xmm2, xmm0
    vpackuswb xmm2, xmm2, xmm2

    ; Output: exactly 16B + 8B, each gray value replicated as B=G=R.
    vpshufb xmm0, xmm2, [out_first]
    vmovdqu [rdx], xmm0
    vpshufb xmm0, xmm2, [out_last]
    vmovq [rdx + 16], xmm0

    add rcx, 24
    add rdx, 24
    dec r8
    jnz .loop
.done:
    vzeroupper
    ret
