#include "surf_math.h"



#if defined( __arm__ )
#if defined( __ANDROID__ )
#include "cpu-features.h"
#if defined(__ARM_ARCH__) && (__ARM_ARCH__ >= 7)
//#define SURF_USE_NEON
#endif
#else
#include <arm/arch.h>
#if defined( _ARM_ARCH_7 )
#define SURF_USE_NEON
#endif
#endif
#else
//#error ARM NEED
#endif
NAMESPACE_SURF


#ifdef SURF_USE_NEON

#if defined( __thumb__ ) && 0
/// Enter ARM mode
#define ENTER_ARM_MODE \
    /*"adr    r3,1f\n"*/ \
    /*"bx     r3\n"*/ \
    ".align 2\n" \
    ".arm\n" \
    ".code 32\n" \
    /*"1:\n"*/

// Enter Thumb mode
#define LEAVE_ARM_MODE \
   /* "adr    r3,2f + 1\n"*/ \
   /* "bx     r3\n" */\
    ".thumb\n" \
    ".code 16\n" \
   /* "2:\n" */
#else
#define ENTER_ARM_MODE
#define LEAVE_ARM_MODE
#endif


void FAST_Matrix4Mul_NEON(const float* b, const float* a, float* output)
{
#if defined(__clang__) || defined(__ANDROID__)
    asm volatile
#else
    _asm volatile
#endif
    (
     ENTER_ARM_MODE
     // Store A & B leaving room for q4-q7, which should be preserved
     "vldmia %1, { q0-q3 } \n\t"
     "vldmia %2, { q8-q11 }\n\t"

     // result = first column of B x first row of A
     "vmul.f32 q12, q8, d0[0]\n\t"
     "vmul.f32 q13, q8, d2[0]\n\t"
     "vmul.f32 q14, q8, d4[0]\n\t"
     "vmul.f32 q15, q8, d6[0]\n\t"

     // result += second column of B x second row of A
     "vmla.f32 q12, q9, d0[1]\n\t"
     "vmla.f32 q13, q9, d2[1]\n\t"
     "vmla.f32 q14, q9, d4[1]\n\t"
     "vmla.f32 q15, q9, d6[1]\n\t"

     // result += third column of B x third row of A
     "vmla.f32 q12, q10, d1[0]\n\t"
     "vmla.f32 q13, q10, d3[0]\n\t"
     "vmla.f32 q14, q10, d5[0]\n\t"
     "vmla.f32 q15, q10, d7[0]\n\t"

     // result += last column of B x last row of A
     "vmla.f32 q12, q11, d1[1]\n\t"
     "vmla.f32 q13, q11, d3[1]\n\t"
     "vmla.f32 q14, q11, d5[1]\n\t"
     "vmla.f32 q15, q11, d7[1]\n\t"

     // output = result registers
     "vstmia %0, { q12-q15 }\n\t"

    LEAVE_ARM_MODE

     : // no output
     : "r" (output), "r" (a), "r" (b)       // input - note *value* of pointer doesn't change
     : "memory", "q0", "q1", "q2", "q3", "q8", "q9", "q10", "q11", "q12", "q13", "q14", "q15", "r3" //clobber
     );
}


void FAST_Matrix4MulVector4_NEON(const float* m, const float* v, float* output)
{
#if defined(__clang__) || defined(__ANDROID__)
    asm volatile
#else
    _asm volatile
#endif
    (

     ENTER_ARM_MODE

     // Store m & v - avoiding q4-q7 which need to be preserved - q0 = result
     "vldmia %1, { q8-q11 } \n\t"   // q8-q11 = m
     "vldmia %2, { q1 } \n\t"       // q1     = v

     // result = first column of A x V.x
     "vmul.f32 q0, q8, d2[0]\n\t"

     // result += second column of A x V.y
     "vmla.f32 q0, q9, d2[1]\n\t"

     // result += third column of A x V.z
     "vmla.f32 q0, q10, d3[0]\n\t"

     // result += last column of A x V.w
     "vmla.f32 q0, q11, d3[1]\n\t"

     // output = result registers
     "vstmia %0, { q0 }\n\t"

    LEAVE_ARM_MODE

     : // no output
     : "r" (output), "r" (m), "r" (v)       // input - note *value* of pointer doesn't change
     : "memory", "q0", "q1", "q8", "q9", "q10", "q11", "r3" //clobber
     );
}



surf_vector3 FAST_Matrix4TransformVector3_NEON(const float* m, const surf_vector3& v)
{
    const float input[4] = { v.x, v.y, v.z, 1.0f };

    float output[4];
#if defined(__clang__) || defined(__ANDROID__)
    asm volatile
#else
    _asm volatile
#endif
    (
     
     ENTER_ARM_MODE
     
     // Store m & v - avoiding q4-q7 which need to be preserved - q0 = result
     "vldmia %1, { q8-q11 } \n\t"   // q8-q11 = m
     "vldmia %2, { q1 } \n\t"       // q1     = v
     
     // result = first column of A x V.x
     "vmul.f32 q0, q8, d2[0]\n\t"
     
     // result += second column of A x V.y
     "vmla.f32 q0, q9, d2[1]\n\t"
     
     // result += third column of A x V.z
     "vmla.f32 q0, q10, d3[0]\n\t"
     
     // result += last column of A x V.w
     "vmla.f32 q0, q11, d3[1]\n\t"
     
     "vrecpe.f32 d3, d1\n\t"
     "vrecps.f32 d2, d3, d1\n\t"
     "vmul.f32 d2, d2, d3\n\t"
     "vrecps.f32 d2, d3, d1\n\t"
     "vmul.f32 d2, d2, d3\n\t"
     
     "vmul.f32 q0, q0, d2[1]\n\t"
     
     // output = result registers
     "vstmia %0, { q0 }\n\t"
     
     LEAVE_ARM_MODE
     
     : // no output
     : "r" (output), "r" (m), "r" (input)       // input - note *value* of pointer doesn't change
     : "memory", "q0", "q1", "q8", "q9", "q10", "q11", "r3" //clobber
     );
    return surf_vector3(output[0],output[1],output[2]);
}


#else


#endif


END_NAMESPACE_SURF
