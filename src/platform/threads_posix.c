/* Pool de threads do PC: cada thread desenha uma faixa da tela. */
#include "engine/engine.h"
#include <pthread.h>
static pthread_mutex_t mx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t go = PTHREAD_COND_INITIALIZER, fim = PTHREAD_COND_INITIALIZER;
static RenderJob job; static unsigned gen; static int left;
static void *worker(void *p) {
    int k = (int)(long)p; unsigned seen = 0;
    for (;;) {
        pthread_mutex_lock(&mx);
        while (gen == seen) pthread_cond_wait(&go, &mx);
        seen = gen; RenderJob j = job; pthread_mutex_unlock(&mx);
        j(k);
        pthread_mutex_lock(&mx); if (!--left) pthread_cond_signal(&fim); pthread_mutex_unlock(&mx);
    }
    return 0;
}
static void run(RenderJob j) {
    pthread_mutex_lock(&mx); job = j; left = RENDER_STRIPES-1; gen++; pthread_cond_broadcast(&go); pthread_mutex_unlock(&mx);
    j(0);
    pthread_mutex_lock(&mx); while (left) pthread_cond_wait(&fim, &mx); pthread_mutex_unlock(&mx);
}
void threads_start(void) {
    for (long k = 1; k < RENDER_STRIPES; k++) { pthread_t t; if (pthread_create(&t, 0, worker, (void*)k)) return; pthread_detach(t); }
    renderer_parallel = run;
}
