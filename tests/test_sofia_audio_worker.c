#define _GNU_SOURCE
#define USE_OPENAL 1
#include <assert.h>
#include <stdarg.h>
#include <pthread.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "../code/sofia/client/snd_sofia_worker.c"

static pthread_mutex_t testMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t testCond = PTHREAD_COND_INITIALIZER;
static int traceCalls;
static int releaseFirstTrace;

int CM_GetBrushCount(void) { return 1; }
void CM_RegisterMapLifecycleHooks(void (*pre)(void), void (*post)(void)) { (void)pre; (void)post; }
void QDECL Com_Printf(const char *fmt, ...) { (void)fmt; }
void Com_SofiaProfiler_SetAudioDropCounter(uint64_t (*counter)(void)) { (void)counter; }

void CM_RayTraceReadOnly(trace_t *result, const vec3_t start, const vec3_t end,
                        int mask, int *brushCheck, int brushCount, int *patchCheck,
                        int patchCount, int *terrainCheck, int terrainCount, int checkVal)
{
    (void)start; (void)end; (void)mask; (void)brushCheck; (void)brushCount;
    (void)patchCheck; (void)patchCount; (void)terrainCheck; (void)terrainCount; (void)checkVal;
    memset(result, 0, sizeof(*result));
    result->fraction = 1.0f;
    pthread_mutex_lock(&testMutex);
    ++traceCalls;
    pthread_cond_signal(&testCond);
    while (traceCalls == 1 && !releaseFirstTrace) {
        pthread_cond_wait(&testCond, &testMutex);
    }
    pthread_mutex_unlock(&testMutex);
}

static void *shutdown_worker(void *arg)
{
    (void)arg;
    S_SofiaAcousticsWorker_Shutdown();
    return NULL;
}

int main(void)
{
    sofiaAcousticJobPacket_t job;
    pthread_t shutdownThread;
    struct timespec delay = {0, 1000000};
    int running;

    alarm(10);
    memset(&job, 0, sizeof(job));
    job.numOccJobs = 1;
    S_SofiaAcousticsWorker_Init();
    while (!S_SofiaAcousticsWorker_TrySubmit(&job)) nanosleep(&delay, NULL);
    pthread_mutex_lock(&testMutex);
    while (traceCalls == 0) {
        pthread_cond_wait(&testCond, &testMutex);
    }
    pthread_mutex_unlock(&testMutex);
    assert(S_SofiaAcousticsWorker_TrySubmit(&job));
    {
        uint64_t dropped = SofiaWorker_DroppedJobs();
        assert(S_SofiaAcousticsWorker_TrySubmit(&job));
        assert(SofiaWorker_DroppedJobs() == dropped + 1);
    }
    assert(pthread_create(&shutdownThread, NULL, shutdown_worker, NULL) == 0);
    do {
        pthread_mutex_lock(&g_workerMutex);
        running = g_running;
        pthread_mutex_unlock(&g_workerMutex);
        if (running) nanosleep(&delay, NULL);
    } while (running);
    pthread_mutex_lock(&testMutex);
    releaseFirstTrace = 1;
    pthread_cond_signal(&testCond);
    pthread_mutex_unlock(&testMutex);
    assert(pthread_join(shutdownThread, NULL) == 0);
    assert(traceCalls == 2 * SOFIA_WORKER_OCC_RAYS);
    assert(!S_SofiaAcousticsWorker_TrySubmit(&job));
    S_SofiaAcousticsWorker_Init();
    S_SofiaAcousticsWorker_Pause();
    assert(!S_SofiaAcousticsWorker_TrySubmit(&job));
    S_SofiaAcousticsWorker_Resume();
    S_SofiaAcousticsWorker_Shutdown();
    alarm(0);
    puts("test_sofia_audio_worker: all tests passed!");
    return 0;
}
