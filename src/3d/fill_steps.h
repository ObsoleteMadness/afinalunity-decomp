/** @file fill_steps.h
 *  @brief 3D renderer (lib3d): the carries of the fixed-point steps along the edges (trek/3d/raster.c) of a triangle; those along the rows are in spans.h. */
#ifndef FILL_STEPS_H
#define FILL_STEPS_H

/** @brief Add a 32.32 left-edge step to a table-row pointer's fraction: frac += step.lo, and the result is step.hi
 *         plus one table row (0x100) on the carry [asm: left_step_lfu]. */
int edge_carry(int *frac, Fix64 *step);
#pragma aux edge_carry = \
    "mov edx,[ecx]" \
    "mov eax,0" \
    "add [ebx],edx" \
    "adc ah,al" \
    "add eax,[ecx+4]" \
    parm [ebx] [ecx] value [eax] modify exact [eax edx];

/** @brief The texel step of the left edge: u's fraction with u.lo, v's with v.lo; the result is v.hi (u's and v's
 *         whole steps, folded), plus one texel on u's carry and one texture row (v.w) on v's [asm: left_step_lfu]. */
int uv_carry(int *frac, int ulo, TexStep *v);
#pragma aux uv_carry = \
    "mov eax,[ecx+4]" \
    "add [ebx],edx" \
    "mov edx,[ecx]" \
    "adc eax,0" \
    "add [ebx+4],edx" \
    0x73 0x03 \
    "add eax,[ecx+8]" \
    parm [ebx] [edx] [ecx] value [eax] modify exact [eax edx];

#endif
