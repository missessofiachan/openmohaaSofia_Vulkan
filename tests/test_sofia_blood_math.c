#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "sofia/cgame/cg_sofia_blood_math.h"

int main(void)
{
    assert(fabsf(CG_SofiaBlood_ClampScale(0.0f) - 1.0f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ClampScale(-2.0f) - 1.0f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ClampScale(0.1f) - 0.25f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ClampScale(1.5f) - 1.5f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ClampScale(5.0f) - 3.0f) < 1e-6f);

    assert(fabsf(CG_SofiaBlood_ComputeMistRadius(5.0f, 15.0f, 0.0f) - 5.0f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ComputeMistRadius(5.0f, 15.0f, 0.5f) - 10.0f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ComputeMistRadius(5.0f, 15.0f, 1.0f) - 15.0f) < 1e-6f);

    assert(CG_SofiaBlood_ComputeMistAlphaByte(0.72f, 0.0f) > 180);
    assert(CG_SofiaBlood_ComputeMistAlphaByte(0.72f, 1.0f) == 0);
    assert(CG_SofiaBlood_ComputeMistAlphaByte(0.72f, 0.5f) < CG_SofiaBlood_ComputeMistAlphaByte(0.72f, 0.0f));

    assert(CG_SofiaBlood_ComputeGravityDrop(0.0f) == 0.0f);
    assert(fabsf(CG_SofiaBlood_ComputeGravityDrop(1.0f) - 45.0f) < 1e-5f);

    printf("test_sofia_blood_math: all tests passed!\n");
    return 0;
}
