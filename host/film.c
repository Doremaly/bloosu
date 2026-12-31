#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/mem.h>
#include <libswscale/swscale.h>

#ifdef __APPLE__
typedef pthread_mutex_t Lock;
typedef pthread_cond_t Signal;
typedef pthread_t Worker;
typedef void *Outcome;
#define WORK
#define READY(lock, a, b) (pthread_mutex_init(&(lock), NULL), pthread_cond_init(&(a), NULL), pthread_cond_init(&(b), NULL))
#define HOLD(lock) pthread_mutex_lock(&(lock))
#define FREE(lock) pthread_mutex_unlock(&(lock))
#define TELL(signal) pthread_cond_signal(&(signal))
#define AWAIT(signal, lock) pthread_cond_wait(&(signal), &(lock))
#define START(worker, work) (pthread_create(&(worker), NULL, work, NULL) == 0)
#define JOIN(worker) pthread_join(worker, NULL)
#else
typedef SDL_Mutex *Lock;
typedef SDL_Condition *Signal;
typedef SDL_Thread *Worker;
typedef int Outcome;
#define WORK SDLCALL
#define READY(lock, a, b) (lock = SDL_CreateMutex(), a = SDL_CreateCondition(), b = SDL_CreateCondition())
#define HOLD(lock) SDL_LockMutex(lock)
#define FREE(lock) SDL_UnlockMutex(lock)
#define TELL(signal) SDL_SignalCondition(signal)
#define AWAIT(signal, lock) SDL_WaitCondition(signal, lock)
#define START(worker, work) ((worker = SDL_CreateThread(work, "film", NULL)) != NULL)
#define JOIN(worker) SDL_WaitThread(worker, NULL)
#endif

enum { STILLS = 4, WIDEST = 1920 };

static const double FADE = 500.0, LEAP = 1000.0, STEP_BACK = 100.0, MPEG_GROUP = 1000.0;

typedef struct { uint8_t *bits; double at; } Still;

static struct {
    Lock lock;
    Signal room, news;
    Worker worker;
    bool alive, stop, leap, done, broken;
    char *path;
    int w, h;
    double want, length;
    Still stills[STILLS];
    uint64_t head, tail, hung;
} f;

typedef struct {
    AVFormatContext *file;
    AVCodecContext *codec;
    struct SwsContext *scale;
    AVFrame *frame;
    AVPacket *packet;
    AVStream *stream;
    int64_t next;
    int w, h, format;
} Reel;

static bool reel_open(Reel *r) {
    const AVCodec *kind = NULL;
    if (avformat_open_input(&r->file, f.path, NULL, NULL) < 0 || avformat_find_stream_info(r->file, NULL) < 0) return false;
    int i = av_find_best_stream(r->file, AVMEDIA_TYPE_VIDEO, -1, -1, &kind, 0);
    if (i < 0) return false;
    r->stream = r->file->streams[i];
    r->codec = avcodec_alloc_context3(kind);
    r->frame = av_frame_alloc();
    r->packet = av_packet_alloc();
    if (avcodec_parameters_to_context(r->codec, r->stream->codecpar) < 0) return false;
    r->codec->thread_count = 4;
    if (avcodec_open2(r->codec, kind, NULL) < 0 || r->codec->width <= 0 || r->codec->height <= 0) return false;
    for (unsigned k = 0; k < r->file->nb_streams; k++) if ((int)k != i) r->file->streams[k]->discard = AVDISCARD_ALL;
    double small = (double)WIDEST / MAX(r->codec->width, WIDEST);
    int w = MAX(2, (int)(r->codec->width * small)), h = MAX(2, (int)(r->codec->height * small));
    for (int k = 0; k < STILLS; k++) if (!(f.stills[k].bits = av_malloc((size_t)w * h * 4 + 64))) return false;
    double length = r->stream->duration > 0 ? r->stream->duration * av_q2d(r->stream->time_base) * 1e3 : r->file->duration > 0 ? r->file->duration / 1e3 : INFINITY;
    HOLD(f.lock);
    f.w = w;
    f.h = h;
    f.length = length;
    FREE(f.lock);
    return true;
}

static void reel_close(Reel *r) {
    sws_freeContext(r->scale);
    av_packet_free(&r->packet);
    av_frame_free(&r->frame);
    avcodec_free_context(&r->codec);
    avformat_close_input(&r->file);
}

static bool reel_next(Reel *r, double *at) {
    for (;;) {
        int told = avcodec_receive_frame(r->codec, r->frame);
        if (told == 0) {
            int64_t start = r->stream->start_time == AV_NOPTS_VALUE ? 0 : r->stream->start_time;
            int64_t stamp = r->frame->best_effort_timestamp == AV_NOPTS_VALUE ? r->next : r->frame->best_effort_timestamp;
            r->next = stamp + r->frame->duration;
            *at = (stamp - start) * av_q2d(r->stream->time_base) * 1e3;
            return true;
        }
        if (told == AVERROR_EOF) return false;
        while ((told = av_read_frame(r->file, r->packet)) >= 0 && r->packet->stream_index != r->stream->index) av_packet_unref(r->packet);
        avcodec_send_packet(r->codec, told < 0 ? NULL : r->packet);
        av_packet_unref(r->packet);
    }
}

static void reel_leap(Reel *r, double to) {
    int64_t start = r->stream->start_time == AV_NOPTS_VALUE ? 0 : r->stream->start_time;
    bool loose = strncmp(r->file->iformat->name, "mpeg", 4) == 0;
    if (loose) to -= MPEG_GROUP;
    int64_t mark = start + (int64_t)(MAX(0.0, to) / 1e3 / av_q2d(r->stream->time_base));
    if (loose && to < 0.0) av_seek_frame(r->file, -1, 0, AVSEEK_FLAG_BYTE);
    else if (av_seek_frame(r->file, r->stream->index, mark, AVSEEK_FLAG_BACKWARD) < 0) av_seek_frame(r->file, r->stream->index, start, AVSEEK_FLAG_BACKWARD | AVSEEK_FLAG_ANY);
    avcodec_flush_buffers(r->codec);
}

static bool reel_paint(Reel *r, uint8_t *bits) {
    const AVFrame *s = r->frame;
    if (!r->scale || r->w != s->width || r->h != s->height || r->format != s->format) {
        sws_freeContext(r->scale);
        r->scale = sws_getContext(s->width, s->height, s->format, f.w, f.h, AV_PIX_FMT_BGRA, SWS_BILINEAR, NULL, NULL, NULL);
        if (!r->scale) return false;
        r->w = s->width;
        r->h = s->height;
        r->format = s->format;
        bool modern = s->colorspace == AVCOL_SPC_BT709 || (s->colorspace == AVCOL_SPC_UNSPECIFIED && s->height > 576);
        sws_setColorspaceDetails(r->scale, sws_getCoefficients(modern ? SWS_CS_ITU709 : SWS_CS_ITU601), s->color_range == AVCOL_RANGE_JPEG, sws_getCoefficients(SWS_CS_DEFAULT), 1, 0, 1 << 16, 1 << 16);
    }
    sws_scale(r->scale, (const uint8_t *const *)s->data, s->linesize, 0, s->height, (uint8_t *[]){ bits }, (int[]){ f.w * 4 });
    return true;
}

static Outcome WORK film_work(void *ctx) {
    (void)ctx;
    Reel r = { 0 };
    bool ok = reel_open(&r);
    HOLD(f.lock);
    f.broken = !ok;
    TELL(f.news);
    while (ok && !f.stop) {
        if (!f.leap && (f.done || f.head - f.tail == STILLS)) {
            AWAIT(f.room, f.lock);
            continue;
        }
        double want = f.want, at = 0.0;
        bool leap = f.leap;
        f.leap = false;
        if (leap) f.tail = f.head;
        FREE(f.lock);
        if (leap) reel_leap(&r, want);
        bool got = reel_next(&r, &at);
        double span = got && r.frame->duration > 0 ? r.frame->duration * av_q2d(r.stream->time_base) * 1e3 : 40.0;
        Still *s = &f.stills[f.head % STILLS];
        bool fit = got && at + span >= want && reel_paint(&r, s->bits);
        HOLD(f.lock);
        if (f.leap) continue;
        f.done = !got;
        if (fit) {
            s->at = at;
            f.head++;
        }
        TELL(f.news);
    }
    FREE(f.lock);
    reel_close(&r);
    return 0;
}

static void film_close(void) {
    if (!f.alive) return;
    HOLD(f.lock);
    f.stop = true;
    TELL(f.room);
    FREE(f.lock);
    JOIN(f.worker);
    for (int i = 0; i < STILLS; i++) av_freep(&f.stills[i].bits);
    free(f.path);
    f.path = NULL;
    f.alive = f.stop = f.leap = f.done = f.broken = false;
    f.head = f.tail = f.hung = 0;
    f.w = f.h = 0;
}

static void film_open(char *path) {
    if (f.alive && strcmp(path, f.path) == 0) {
        free(path);
        return;
    }
    film_close();
    if (!*path) {
        free(path);
        return;
    }
    static bool ready;
    if (!ready) READY(f.lock, f.room, f.news);
    ready = true;
    av_log_set_level(AV_LOG_QUIET);
    f.path = path;
    f.want = -LEAP;
    f.length = INFINITY;
    f.alive = START(f.worker, film_work);
}

static float film_at(double ms, bool patient, void (*hang)(const uint8_t *bits, int w, int h)) {
    if (!f.alive) return 0.0f;
    HOLD(f.lock);
    if (ms < f.want - STEP_BACK || ms > f.want + LEAP) {
        f.leap = true;
        f.done = false;
    }
    f.want = ms;
    for (;;) {
        while (!f.leap && f.head - f.tail > 1 && f.stills[(f.tail + 1) % STILLS].at <= ms) f.tail++;
        TELL(f.room);
        bool ahead = !f.leap && f.head != f.tail && f.stills[(f.head - 1) % STILLS].at > ms;
        if (!patient || ms < 0.0 || f.done || f.broken || ahead) break;
        AWAIT(f.news, f.lock);
    }
    bool shown = !f.leap && f.head != f.tail && f.stills[f.tail % STILLS].at <= ms + STEP_BACK;
    uint64_t now = f.tail;
    double length = f.length;
    FREE(f.lock);
    if (!shown) return 0.0f;
    if (now + 1 != f.hung) hang(f.stills[now % STILLS].bits, f.w, f.h);
    f.hung = now + 1;
    return (float)MAX(0.0, MIN(1.0, MIN(ms, length - ms) / FADE));
}
