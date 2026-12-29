#include <assert.h>
#include <stdio.h>
#include "sofia/qcommon/fs_sofia_pk3cache_math.h"
#include "sofia/qcommon/com_sofia_profiler_math.h"

int main(void)
{
    const char *sample = "main/Pak0.pk3";
    uint32_t h1 = SofiaPK3_Fnv1aUpdate(SofiaPK3_Fnv1aInit(), sample, 13);
    uint32_t h2 = SofiaPK3_Fnv1aUpdate(SofiaPK3_Fnv1aInit(), sample, 13);
    uint32_t h3 = SofiaPK3_Fnv1aUpdate(SofiaPK3_Fnv1aInit(), "main/Pak1.pk3", 13);

    assert(h1 == h2);
    assert(h1 != h3);
    assert(SofiaPK3_Fnv1aUpdate(h1, NULL, 10) == h1);

    printf("test_sofia_pk3cache_and_profiler: all tests passed!\n");
    return 0;
}
