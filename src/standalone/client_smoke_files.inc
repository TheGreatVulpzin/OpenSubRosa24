/* The badfiles scenario: give the file readers of the client files that a hostile server could send.
 * Each bad file must be refused and must change nothing. The valid files must load. The guard build
 * must report no write past a data object. */
#include <direct.h>
#include "image/load.h"
#include "image/load_limited.h"
#include "textures/model_files.h"
#include "audio/wav.h"
/* Game functions of other files. */
void loadblock(const char *name);
void building_load(const char *name, int header_only);
void leveleditor_load(void);
int sr_name_ok(const char *name);

enum { BAD_MODEL_SLOT = 1000, BAD_MAX_BODY = 8192 };

typedef enum { BAD_PLAIN, BAD_NAN, BAD_INDEX, BAD_INFINITY } BadMode;

static int bad_failed;

static void bad_check(const char *name, int expected, int got)
{
    int ok = expected == got;

    fprintf(stderr, "SMOKE ASSERT %s %s\n", name, ok ? "PASS" : "FAIL");
    if (!ok)
        bad_failed++;
}

static int bad_write(const char *name, const void *data, size_t size)
{
    char path[128];
    FILE *file;

    snprintf(path, sizeof path, "model/%s", name);
    file = fopen(path, "wb");
    if (!file)
        return 0;
    if (size)
        fwrite(data, 1, size, file);
    fclose(file);
    return 1;
}

/* A model file whose header says header_verts and header_tris and whose body holds body_verts and
 * body_tris entries. Plain values are a valid model. */
static void bad_model(const char *name, const char *magic, uint32_t version, uint32_t header_verts,
                      uint32_t header_tris, uint32_t body_verts, uint32_t body_tris, BadMode mode)
{
    static unsigned char file[20 + 36 * 2 * 8193];
    unsigned char *at = file;
    uint32_t i, floats = 8;
    float value;

    memcpy(at, magic, 4);
    memcpy(at + 4, &version, 4);
    memcpy(at + 8, &header_verts, 4);
    memcpy(at + 12, &floats, 4);
    memcpy(at + 16, &header_tris, 4);
    at += 20;
    for (i = 0; i < body_verts * 9; i++) {
        value = (i % 9) < 3 ? (float)(i % 7) * 0.25f : ((i % 9) == 5 ? 1.0f : 0.0f);
        if (mode == BAD_NAN && i == 4)
            memset(&value, 0xff, sizeof value);
        if (mode == BAD_INFINITY && i == body_verts * 6)
            { uint32_t bits = 0x7f800000u; memcpy(&value, &bits, 4); }
        memcpy(at + i * 4, &value, 4);
    }
    at += body_verts * 36;
    for (i = 0; i < body_tris * 3; i++) {
        uint32_t index = body_verts ? i % body_verts : 0;

        if (mode == BAD_INDEX && i == 1)
            index = body_verts;
        memcpy(at + i * 4, &index, 4);
    }
    at += body_tris * 12;
    memset(at, 0, body_tris * 12);
    memset(at + body_tris * 12, 0xff, body_tris * 12);
    at += body_tris * 24;
    bad_write(name, file, (size_t)(at - file));
}

static void bad_load(const char *name, int expected)
{
    char label[96];
    int before = cl_data_modeltemp.num_verts;
    int got = loadmodelcsm(BAD_MODEL_SLOT, name);

    snprintf(label, sizeof label, "csm-%s", name);
    bad_check(label, expected, got);
    if (!expected) {
        snprintf(label, sizeof label, "csm-%s-unchanged", name);
        bad_check(label, before, cl_data_modeltemp.num_verts);
    }
}

/* Load a buffer with load_png_limited and check if it gave pixels. */
static void bad_png(const char *name, const unsigned char *data, size_t size, int expect_pixels,
                    uint32_t max_side, uint32_t max_bytes)
{
    char label[64];
    int x = 0, y = 0, comp = 0;
    uint8_t *pixels = load_png_limited(data, size, max_side, max_bytes, &x, &y, &comp, 4);

    snprintf(label, sizeof label, "png-%s", name);
    bad_check(label, expect_pixels, pixels != NULL);
    if (pixels)
        stbi_image_free(pixels);
}

static void bad_put32(unsigned char *data, size_t offset, uint32_t value)
{
    data[offset] = (unsigned char)(value >> 24);
    data[offset + 1] = (unsigned char)(value >> 16);
    data[offset + 2] = (unsigned char)(value >> 8);
    data[offset + 3] = (unsigned char)value;
}

/* The PNG cases: a real image of the game and changed copies of it. */
static void bad_images(void)
{
    enum { SIDE = 4096, BYTES = 16 << 20 };
    static const unsigned char jpeg[64] = {0xff, 0xd8, 0xff, 0xe0};
    FILE *file = fopen("texture/mouse01.png", "rb");
    unsigned char *real, *work;
    size_t size, got;
    uint32_t width;

    if (!file) {
        fprintf(stderr, "SMOKE ASSERT png-source FAIL\n");
        bad_failed++;
        return;
    }
    fseek(file, 0, SEEK_END);
    size = (size_t)ftell(file);
    fseek(file, 0, SEEK_SET);
    real = malloc(size);
    work = malloc(size);
    got = (real && work) ? fread(real, 1, size, file) : 0;
    fclose(file);
    if (got != size || size < 200) {
        fprintf(stderr, "SMOKE ASSERT png-source FAIL\n");
        bad_failed++;
        free(real);
        free(work);
        return;
    }
    width = ((uint32_t)real[16] << 24) | ((uint32_t)real[17] << 16) | ((uint32_t)real[18] << 8) | real[19];

    bad_png("valid", real, size, 1, SIDE, BYTES);
    bad_png("side-limit", real, size, 0, 1, BYTES);
    bad_png("byte-limit", real, size, 0, SIDE, 16);
    bad_png("empty", real, 0, 0, SIDE, BYTES);
    bad_png("null", NULL, size, 0, SIDE, BYTES);
    bad_png("truncated-20", real, 20, 0, SIDE, BYTES);
    bad_png("truncated-100", real, 100, 0, SIDE, BYTES);
    bad_png("truncated-half", real, size / 2, 0, SIDE, BYTES);
    bad_png("jpeg", jpeg, sizeof jpeg, 0, SIDE, BYTES);
    memcpy(work, real, size);
    work[0] ^= 0xff;
    bad_png("signature", work, size, 0, SIDE, BYTES);
    memcpy(work, real, size);
    bad_put32(work, 8, 14);
    bad_png("ihdr-length", work, size, 0, SIDE, BYTES);
    memcpy(work, real, size);
    work[12] = 'X';
    bad_png("ihdr-type", work, size, 0, SIDE, BYTES);
    memcpy(work, real, size);
    bad_put32(work, 16, 65536);
    bad_png("width-65536", work, size, 0, SIDE, BYTES);
    memcpy(work, real, size);
    bad_put32(work, 16, 0xffffffffu);
    bad_png("width-max", work, size, 0, SIDE, BYTES);
    memcpy(work, real, size);
    bad_put32(work, 20, 0);
    bad_png("height-zero", work, size, 0, SIDE, BYTES);
    memcpy(work, real, size);
    bad_put32(work, 16, 4096);
    bad_put32(work, 20, 4096);
    bad_png("bytes-too-large", work, size, 0, SIDE, BYTES);
    memcpy(work, real, size);
    work[24] = 16;
    bad_png("depth-16", work, size, 0, SIDE, BYTES);
    memcpy(work, real, size);
    bad_put32(work, 16, width + 1);
    bad_png("wrong-width", work, size, 0, SIDE, BYTES);
    {
        /* The chunk after the header starts at byte 33. A chunk length is hostile input. */
        size_t at;

        for (at = 12; at + 8 < size; at++)
            if (memcmp(real + at, "IDAT", 4) == 0)
                break;
        memcpy(work, real, size);
        bad_put32(work, 33, 0xffffffffu);
        bad_png("chunk-length-max", work, size, 0, SIDE, BYTES);
        memcpy(work, real, size);
        bad_put32(work, 33, 0x80000000u);
        bad_png("chunk-length-2gb", work, size, 0, SIDE, BYTES);
        memcpy(work, real, size);
        bad_put32(work, 33, (uint32_t)size);
        bad_png("chunk-past-end", work, size, 0, SIDE, BYTES);
        if (at + 8 < size) {
            memcpy(work, real, size);
            bad_put32(work, at - 4, 0xfffffff0u);
            bad_png("idat-length-wrap", work, size, 0, SIDE, BYTES);
            memcpy(work, real, size);
            bad_put32(work, at - 4, (uint32_t)(size - at + 100000));
            bad_png("idat-past-end", work, size, 0, SIDE, BYTES);
        }
    }
    free(real);
    free(work);
}

/* The fuzzfiles scenario: change the bytes of real files at random and give the result to the
 * readers. The run stops after SR_SMOKE_FUZZ_SECONDS (60 if not set). A crash leaves the last case in
* the folder: model/fz_<seed>.csm. The same seed gives the same cases. SR_SMOKE_FUZZ_SKIP replays. */
enum { FZ_CAP = 1 << 21, FZ_CORPUS = 8, FZ_BATCH = 64 };

static uint32_t fz_state = 2463534242u;

static uint32_t fz_next(void)
{
    fz_state ^= fz_state << 13;
    fz_state ^= fz_state >> 17;
    fz_state ^= fz_state << 5;
    return fz_state;
}

static uint32_t fz_below(uint32_t limit)
{
    return limit ? fz_next() % limit : 0;
}

static const uint32_t fz_values[] = {0, 1, 2, 3, 13, 33, 4096, 4097, 8191, 8192, 8193, 0xffff, 0x10000, 0x20000000u,
                                     0x7fffffffu, 0x80000000u, 0xffffffffu, 0x3f800000u, 0x7f800000u,
                                     0xff800000u, 0x7fc00000u};

/* Change the bytes of data at random, one to four times. The size may change up to cap. */
static size_t fz_mutate(unsigned char *data, size_t size, size_t cap)
{
    uint32_t times = 1 + fz_below(4);

    while (times--) {
        uint32_t at, length, how = fz_below(7);

        switch (how) {
        case 0:
            if (size) data[fz_below((uint32_t)size)] ^= (unsigned char)(1u << fz_below(8));
            break;
        case 1:
            if (size) data[fz_below((uint32_t)size)] = (unsigned char)fz_next();
            break;
        case 2:
            if (size >= 4) {
                uint32_t value = fz_values[fz_below(sizeof fz_values / sizeof fz_values[0])];

                if (fz_below(2))
                    value = (value >> 24) | ((value >> 8) & 0xff00u) | ((value << 8) & 0xff0000u) | (value << 24);
                memcpy(data + fz_below((uint32_t)size - 3), &value, 4);
            }
            break;
        case 3:
            size = fz_below((uint32_t)size + 1);
            break;
        case 4:
            length = 1 + fz_below(16);
            if (size + length <= cap) {
                while (length--) data[size++] = (unsigned char)fz_next();
            }
            break;
        case 5:
            if (size > 16) {
                length = 1 + fz_below(16);
                at = fz_below((uint32_t)size - length);
                memmove(data + fz_below((uint32_t)size - length), data + at, length);
            }
            break;
        default:
            if (size > 16) {
                length = 1 + fz_below(16);
                memset(data + fz_below((uint32_t)size - length), (int)fz_below(256), length);
            }
            break;
        }
    }
    return size;
}

static unsigned char *fz_read(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    unsigned char *data;

    *size = 0;
    if (!file)
        return NULL;
    data = malloc(FZ_CAP);
    if (data)
        *size = fread(data, 1, FZ_CAP, file);
    fclose(file);
    if (data && (*size == 0 || *size >= FZ_CAP)) {
        free(data);
        data = NULL;
        *size = 0;
    }
    return data;
}

/* Game and system functions of other files. */
void * __cdecl SDL_RWFromMem(void *memory, int size);
void * __cdecl SDL_LoadWAV_RW(void *source, int free_source, void *spec, unsigned char **data, unsigned *length);
void __cdecl SDL_FreeWAV(unsigned char *data);
void building_setupbuild(void);
void leveleditor_load(void);
void addbeziersurface(const float *points, const float *uvs, int steps_u, int degree_u, int steps_v,
                      int degree_v, int flags);

typedef struct FzWavSpec {
    int frequency;
    uint16_t format;
    uint8_t channels;
    uint8_t rest[25];
} FzWavSpec;

/* Write a mutated file and load it as a block file. A block that loads goes through the surface
 * builder, as the level builder does. Return 1 when the block loads. */
static int fz_block(const unsigned char *data, size_t size)
{
    int j;
    FILE *file = fopen("data/block/zzfz.sbl", "wb");

    if (!file)
        return 0;
    fwrite(data, 1, size, file);
    fclose(file);
    sr_data_blocktemp.num_surfaces = -1;
    loadblock("zzfz");
    if (sr_data_blocktemp.num_surfaces < 0)
        return 0;
    sr_data_tempmesh.num_verts = 0;
    sr_data_tempmesh.num_quads = 0;
    sr_data_tempmesh.num_tris = 0;
    for (j = 0; j < sr_data_blocktemp.num_surfaces && j < 1024; j++) {
        const BlockSurface *s = &sr_data_blocktemp.surfaces[j];

        memcpy(&sr_data_surface.points, s->ctrl, sizeof s->ctrl);
        memcpy(&sr_data_surface.uv, s->uv, sizeof s->uv);
        addbeziersurface((const float *)&sr_data_surface.points, (const float *)&sr_data_surface.uv,
                         s->nu, s->tu, s->nv, s->tv, s->slot);
    }
    return 1;
}

/* Write a mutated file and load it as a building. A building that loads is built as the level
 * does. The size of the building must stay in range. Return 1 when the file loads, 0 when the
 * default building is in place, and -1 when an invariant fails. */
static int fz_building(const unsigned char *data, size_t size)
{
    int loaded;
    FILE *file = fopen("data/building/zzfz.sbb", "wb");

    if (!file)
        return 0;
    fwrite(data, 1, size, file);
    fclose(file);
    building_load("zzfz", 0);
    if (sr_data_building.size_x < 0 || sr_data_building.size_x > 63 || sr_data_building.size_z < 0 ||
        sr_data_building.size_z > 63 || sr_data_building.floors < 0 || sr_data_building.floors > 63 ||
        sr_data_building.num_materials < 0 || sr_data_building.num_materials > 256 ||
        sr_data_building.num_blocks < 0 || sr_data_building.num_blocks > 256)
        return -1;
    loaded = sr_data_building.size_x != 24 || sr_data_building.size_z != 24 || sr_data_building.floors != 4;
    building_setupbuild();
    return loaded;
}

/* Give a mutated WAV file to the loader of SDL and to the check of the client. Return 1 when both
 * accept it. The sound is never played. */
static int fz_wav(unsigned char *data, size_t size)
{
    FzWavSpec spec;
    unsigned char *samples = NULL;
    unsigned length = 0;
    void *source = SDL_RWFromMem(data, (int)size);
    int ok = 0;

    memset(&spec, 0, sizeof spec);
    if (source && SDL_LoadWAV_RW(source, 1, &spec, &samples, &length) != NULL) {
        ok = wav_accepts(spec.frequency, spec.format, spec.channels, length);
        SDL_FreeWAV(samples);
    }
    return ok;
}

/* Write a mutated city file and load it. A city that loads must keep every count, street end and
 * turn count in range. Return 1 when the file loads, 0 when it is refused, -1 on a bad value. */
static int fz_city(const unsigned char *data, size_t size)
{
    int i;
    FILE *file = fopen("data/city.sbc", "wb");

    if (!file)
        return 0;
    fwrite(data, 1, size, file);
    fclose(file);
    sr_data_level_editor.num_buildings = -1;
    leveleditor_load();
    if (sr_data_level_editor.num_buildings < 0)
        return 0;
    if (sr_data_level_editor.num_buildings > 1024 || sr_data_level_editor.num_streets < 0 ||
        sr_data_level_editor.num_streets > 512 || sr_data_level_editor.num_intersections < 0 ||
        sr_data_level_editor.num_intersections > 1024)
        return -1;
    for (i = 0; i < sr_data_level_editor.num_streets; i++)
        if ((unsigned)sr_data_level_editor.streets[i].a >= (unsigned)sr_data_level_editor.num_intersections ||
            (unsigned)sr_data_level_editor.streets[i].b >= (unsigned)sr_data_level_editor.num_intersections)
            return -1;
    for (i = 0; i < sr_data_level_editor.num_buildings; i++)
        if ((unsigned)sr_data_level_editor.buildings[i].turns > 3)
            return -1;
    return 1;
}

/* Give random names to sr_name_ok. A name that passes must hold only the allowed bytes. Return 1
 * when the name passes, 0 when it fails, -1 when a bad name passes. */
static int fz_name(void)
{
    static const char alphabet[] = "abcnuxzCONUL0129_-. :/\\*?\"<>|\t\x7f\xc3\xa9";
    char name[96];
    size_t length = fz_below(80), i;
    int accepted;

    for (i = 0; i < length; i++)
        name[i] = alphabet[fz_below(sizeof alphabet - 1)];
    name[length] = 0;
    accepted = sr_name_ok(name);
    if (accepted) {
        if (length == 0 || length >= 64 || name[0] == '.' || name[0] == ' ' || name[length - 1] == '.' ||
            name[length - 1] == ' ' || strstr(name, "..") != NULL)
            return -1;
        for (i = 0; i < length; i++) {
            unsigned char c = (unsigned char)name[i];

            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
                  c == '-' || c == '.' || c == ' '))
                return -1;
        }
        if (_stricmp(name, "con") == 0 || _stricmp(name, "nul") == 0 || _stricmp(name, "aux") == 0 ||
            _stricmp(name, "prn") == 0 || _stricmp(name, "com1") == 0 || _stricmp(name, "lpt1") == 0)
            return -1;
    }
    return accepted != 0;
}

static int fuzzfiles(void)
{
    static const char *const model_files[] = {"data/weapon/ak47.csm", "model/ok.csm"};
    static const char *const png_files[] = {"texture/mouse01.png", "texture/mic.png", "texture/twitter01.png",
                                            "texture/dotmatrixfont.png"};
    static const char *const block_files[] = {"data/block/gunsigncorner.sbl", "data/block/hospitalcanopy.sbl",
                                              "data/block/reception-desk.sbl", "data/block/garagedoor.sbl",
                                              "data/block/m_stairs.sbl", "data/block/smokestack.sbl"};
    static const char *const building_files[] = {"data/building/gunshop.sbb", "data/building/test3.sbb",
                                                 "data/building/office1.sbb", "data/building/hospital0.sbb",
                                                 "data/building/parkinggarage.sbb"};
    static const char *const wav_files[] = {"sound/bullethitbody01.wav", "sound/reload01.wav",
                                            "sound/shell_hit_cement.wav", "sound/bullethitmetal02.wav"};
    unsigned char *model_corpus[FZ_CORPUS], *png_corpus[FZ_CORPUS];
    unsigned char *block_corpus[FZ_CORPUS], *building_corpus[FZ_CORPUS], *wav_corpus[FZ_CORPUS];
    size_t model_size[FZ_CORPUS], png_size[FZ_CORPUS];
    size_t block_size[FZ_CORPUS], building_size[FZ_CORPUS], wav_size[FZ_CORPUS];
    int models = 0, pngs = 0, blocks = 0, buildings = 0, wavs = 0, i;
    unsigned long long other_cases[5] = {0, 0, 0, 0, 0}, other_accepted[5] = {0, 0, 0, 0, 0};
    unsigned char *city_corpus = NULL;
    size_t city_size = 0;
    unsigned char *work = malloc(FZ_CAP + 64);
    const char *seconds_text = getenv("SR_SMOKE_FUZZ_SECONDS");
    const char *seed_text = getenv("SR_SMOKE_FUZZ_SEED");
    unsigned seconds = seconds_text ? (unsigned)atoi(seconds_text) : 60;
    unsigned seed = seed_text ? (unsigned)strtoul(seed_text, NULL, 10) : (unsigned)GetTickCount();
    DWORD end, next_report;
    unsigned long long cases = 0, accepted = 0, model_cases = 0;
    /* SR_SMOKE_FUZZ_SKIP=n makes the cases up to number n without loading them. Then every case
     * after it is printed before it loads, so a crash names its case. */
    const char *skip_text = getenv("SR_SMOKE_FUZZ_SKIP");
    unsigned long long skip = skip_text ? strtoull(skip_text, NULL, 10) : 0;
    int replay = skip_text != NULL;
    char model_name[64], model_path[96];

    if (!work)
        return fail("no memory for the fuzz buffer");
    fz_state = seed ? seed : 1u;
    _mkdir("model");
    bad_model("ok.csm", "CSMo", 1, 4, 2, 4, 2, BAD_PLAIN);
    for (i = 0; i < (int)(sizeof model_files / sizeof model_files[0]); i++)
        if ((model_corpus[models] = fz_read(model_files[i], &model_size[models])) != NULL) models++;
    for (i = 0; i < (int)(sizeof png_files / sizeof png_files[0]); i++)
        if ((png_corpus[pngs] = fz_read(png_files[i], &png_size[pngs])) != NULL) pngs++;
    for (i = 0; i < (int)(sizeof block_files / sizeof block_files[0]); i++)
        if ((block_corpus[blocks] = fz_read(block_files[i], &block_size[blocks])) != NULL) blocks++;
    for (i = 0; i < (int)(sizeof building_files / sizeof building_files[0]); i++)
        if ((building_corpus[buildings] = fz_read(building_files[i], &building_size[buildings])) != NULL) buildings++;
    for (i = 0; i < (int)(sizeof wav_files / sizeof wav_files[0]); i++)
        if ((wav_corpus[wavs] = fz_read(wav_files[i], &wav_size[wavs])) != NULL) wavs++;
    city_corpus = fz_read("data/city.sbc", &city_size);
    if (models == 0 || pngs == 0 || blocks == 0 || buildings == 0 || wavs == 0 || city_corpus == NULL)
        return fail("the fuzz corpus has no file");
    _mkdir("data/block");
    _mkdir("data/building");
    snprintf(model_name, sizeof model_name, "fz_%u.csm", seed);
    snprintf(model_path, sizeof model_path, "model/%s", model_name);
    fprintf(stderr, "SMOKE FUZZ start seed=%u seconds=%u models=%d pngs=%d\n", seed, seconds, models, pngs);
    end = GetTickCount() + seconds * 1000u;
    next_report = GetTickCount() + 5000u;
    while ((int)(end - GetTickCount()) > 0) {
        int batch;

        fprintf(stderr, "SMOKE FUZZ batch %llu\n", cases + 1);
        for (batch = 0; batch < FZ_BATCH; batch++) {
            size_t size;
            int run;
            uint32_t kind;

            cases++;
            run = cases > skip;
            if (replay && run)
                fprintf(stderr, "SMOKE FUZZ case %llu\n", cases);
            kind = fz_below(9);
            if (kind >= 4) {
                /* Block, building, sound, name and city cases. */
                int which = (int)kind - 4, result = 0;
                int pick = which == 0 ? (int)fz_below((uint32_t)blocks) : which == 1 ? (int)fz_below((uint32_t)buildings)
                                                                                      : (int)fz_below((uint32_t)wavs);

                if (which == 4) {
                    memcpy(work, city_corpus, city_size);
                    size = fz_mutate(work, city_size, FZ_CAP);
                    if (!run)
                        continue;
                    result = fz_city(work, size);
                } else if (which == 3) {
                    result = fz_name();
                    if (!run)
                        continue;
                } else {
                    const unsigned char *source = which == 0 ? block_corpus[pick] : which == 1 ? building_corpus[pick]
                                                                                              : wav_corpus[pick];
                    size_t source_size = which == 0 ? block_size[pick] : which == 1 ? building_size[pick] : wav_size[pick];

                    memcpy(work, source, source_size);
                    size = fz_mutate(work, source_size, FZ_CAP);
                    if (!run)
                        continue;
                    result = which == 0 ? fz_block(work, size) : which == 1 ? fz_building(work, size) : fz_wav(work, size);
                }
                if (result < 0) {
                    fprintf(stderr, "SMOKE FUZZ an invariant failed (kind %d, seed %u, case %llu)\n", which, seed, cases);
                    return fail("a fuzz invariant failed");
                }
                other_cases[which]++;
                other_accepted[which] += (unsigned)result;
            } else if (kind < 2) {
                int pick = (int)fz_below((uint32_t)models);
                int before = cl_data_modeltemp.num_verts, got;

                memcpy(work, model_corpus[pick], model_size[pick]);
                size = fz_mutate(work, model_size[pick], FZ_CAP);
                if (!run)
                    continue;
                bad_write(model_name, work, size);
                got = loadmodelcsm(BAD_MODEL_SLOT, model_name);
                model_cases++;
                accepted += (unsigned)got;
                if (!got && before != cl_data_modeltemp.num_verts) {
                    fprintf(stderr, "SMOKE FUZZ a refused model changed the model in work (seed %u, case %llu)\n", seed, cases);
                    return fail("a refused model file changed the model in work");
                }
            } else {
                int pick = (int)fz_below((uint32_t)pngs);
                int x = 0, y = 0, comp = 0;
                uint8_t *pixels;

                memcpy(work, png_corpus[pick], png_size[pick]);
                size = fz_mutate(work, png_size[pick], FZ_CAP);
                if (!run)
                    continue;
                pixels = load_png_limited(work, size, 4096, 16u << 20, &x, &y, &comp, 4);
                if (pixels) { accepted++; stbi_image_free(pixels); }
            }
        }
        if ((int)(GetTickCount() - next_report) >= 0) {
            fprintf(stderr, "SMOKE FUZZ cases=%llu accepted=%llu\n", cases, accepted);
            next_report = GetTickCount() + 5000u;
        }
    }
    fprintf(stderr, "SMOKE FUZZ done seed=%u cases=%llu accepted=%llu model_cases=%llu block=%llu/%llu building=%llu/%llu wav=%llu/%llu name=%llu/%llu city=%llu/%llu\n",
            seed, cases, accepted, model_cases, other_accepted[0], other_cases[0], other_accepted[1], other_cases[1],
            other_accepted[2], other_cases[2], other_accepted[3], other_cases[3], other_accepted[4], other_cases[4]);
    remove(model_path);
    /* Put the city file of the game back. */
    {
        FILE *city = fopen("data/city.sbc", "wb");

        if (city) {
            fwrite(city_corpus, 1, city_size, city);
            fclose(city);
        }
    }
    remove("data/block/zzfz.sbl");
    remove("data/building/zzfz.sbb");
    free(work);
    return shot("fuzzfiles");
}

/* Write data/block/zzbad.sbl: one surface with the given steps, degrees, slot and first point. */
static void bad_block_file(int size, int nu, int tu, int slot, float first_point)
{
    int header[11] = {1, size, size, size, 1, 1, 0, 0, 0, 0, 1};
    int surface[6];
    float points[80];
    FILE *file;
    int i;

    surface[0] = tu; surface[1] = nu; surface[2] = tu; surface[3] = nu; surface[4] = slot; surface[5] = 0;
    for (i = 0; i < 80; i++)
        points[i] = (float)(i % 3);
    points[0] = first_point;
    file = fopen("data/block/zzbad.sbl", "wb");
    if (!file)
        return;
    fwrite(header, 4, 11, file);
    fwrite(surface, 4, 6, file);
    fwrite(points, 4, 80, file);
    fclose(file);
}

/* Load the block file and return the surface count it gave, or -1 when the file was refused. */
static int bad_block_load(void)
{
    sr_data_blocktemp.num_surfaces = -1;
    loadblock("zzbad");
    return sr_data_blocktemp.num_surfaces;
}

/* Write data/building/zzbad.sbb with one floor of 2 by 2 cells. The first cell takes the given
 * outer word, inner word, wall row and style number. */
static void bad_building_file(uint32_t outer, uint32_t inner, int wall_row, int style)
{
    int header[4] = {9, 0, 0, 0};
    int sizes[3] = {1, 1, 1}, zero = 0, cell, i;
    char name[64] = "zzbad";
    FILE *file = fopen("data/building/zzbad.sbb", "wb");

    if (!file)
        return;
    fwrite(&header[0], 4, 1, file);
    fwrite(name, 1, 64, file);
    fwrite(sizes, 4, 3, file);
    fwrite(&zero, 4, 1, file);
    fwrite(&zero, 4, 1, file);
    for (cell = 0; cell < 4; cell++) {
        int words[6] = {0, 0, 0, 0, 0, 0};
        short textures[16] = {0};

        if (cell == 0) {
            words[0] = (int)outer;
            words[1] = (int)inner;
            words[2] = style;
            words[3] = wall_row;
        }
        fwrite(words, 4, 6, file);
        fwrite(textures, 2, 16, file);
        fwrite(&zero, 4, 1, file);
        fwrite(&zero, 4, 1, file);
    }
    for (i = 0; i < 16 * 6; i++)
        fwrite(&zero, 4, 1, file);
    fclose(file);
}

/* Load the building file and return its width in cells (24 means the default building). */
static int bad_building_load(void)
{
    building_load("zzbad", 0);
    return sr_data_building.size_x;
}

static void bad_names(void)
{
    static const char *const good[] = {"gunshop", "reception-desk", "m_stairs", "a b", "a.b", "Hospital0",
                                       "com10", "com0", "console", "nulla", "x"};
    static const char *const bad[] = {"", " lead", "trail ", ".lead", "trail.", "a..b", "a/b", "a\\b",
                                      "a:b", "a*b", "a?b", "a\"b", "a<b", "a>b", "a|b", "con", "CON",
                                      "Nul.txt", "aux", "prn.x", "com1", "COM9", "lpt3.x", "con .txt",
                                      "caf\xc3\xa9", "tab\tname",
                                      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"};
    size_t i;
    char label[64];

    for (i = 0; i < sizeof good / sizeof *good; i++) {
        snprintf(label, sizeof label, "name-ok-%u", (unsigned)i);
        bad_check(label, 1, sr_name_ok(good[i]));
    }
    for (i = 0; i < sizeof bad / sizeof *bad; i++) {
        snprintf(label, sizeof label, "name-bad-%u", (unsigned)i);
        bad_check(label, 0, sr_name_ok(bad[i]));
    }
    bad_check("name-null", 0, sr_name_ok(NULL));
}

/* Write a city file and say if the loader took it. */
static int bad_city_load(const unsigned char *data, size_t size)
{
    FILE *file = fopen("data/city.sbc", "wb");

    if (!file)
        return -1;
    fwrite(data, 1, size, file);
    fclose(file);
    sr_data_level_editor.num_buildings = -1;
    leveleditor_load();
    return sr_data_level_editor.num_buildings >= 0;
}

static void bad_city(void)
{
    enum { STREET_SIZE = 52, BUILDING_SIZE = 80, TILES = 0x100000 };
    FILE *file = fopen("data/city.sbc", "rb");
    unsigned char *real, *work;
    size_t size, streets, buildings;
    int count, turns;

    if (!file)
        return;
    fseek(file, 0, SEEK_END);
    size = (size_t)ftell(file);
    fseek(file, 0, SEEK_SET);
    real = malloc(size + 8);
    work = malloc(size + 8);
    if (!real || !work || fread(real, 1, size, file) != size || size < 16) {
        fclose(file);
        free(real);
        free(work);
        return;
    }
    fclose(file);
    memcpy(&count, real + 4, 4);
    streets = 8 + (size_t)count * 12 + 4;
    memcpy(&count, real + streets - 4, 4);
    buildings = streets + (size_t)count * STREET_SIZE + TILES + 4;
    bad_check("city-ok", 1, bad_city_load(real, size));
    memcpy(work, real, size);
    turns = 4;
    memcpy(work + buildings + 76, &turns, 4);
    bad_check("city-turns-4", 0, bad_city_load(work, size));
    memcpy(work, real, size);
    turns = -1;
    memcpy(work + buildings + 76, &turns, 4);
    bad_check("city-turns-negative", 0, bad_city_load(work, size));
    memcpy(work, real, size);
    turns = 0x7fffffff;
    memcpy(work + buildings + 76, &turns, 4);
    bad_check("city-turns-huge", 0, bad_city_load(work, size));
    memcpy(work, real, size);
    memcpy(&count, real + 4, 4);
    memcpy(work + streets, &count, 4);
    bad_check("city-street-end-past-list", 0, bad_city_load(work, size));
    memcpy(work, real, size);
    count = -1;
    memcpy(work + streets + 4, &count, 4);
    bad_check("city-street-end-negative", 0, bad_city_load(work, size));
    memcpy(work, real, size);
    memset(work + streets + 20, 0xff, 32);
    bad_check("city-street-name-no-end", 0, bad_city_load(work, size));
    memcpy(work, real, size);
    memset(work + buildings, 0xff, 64);
    bad_check("city-building-name-no-end", 0, bad_city_load(work, size));
    bad_check("city-short", 0, bad_city_load(real, size - 1));
    memcpy(work, real, size);
    work[size] = 0;
    bad_check("city-long", 0, bad_city_load(work, size + 1));
    bad_check("city-restored", 1, bad_city_load(real, size));
    free(real);
    free(work);
}

static void bad_maps(void)
{
    uint32_t bits = 0x7f800000u;
    float infinity;

    bad_names();
    bad_city();
    memcpy(&infinity, &bits, 4);
    _mkdir("data/block");
    _mkdir("data/building");
    bad_block_file(2, 4, 1, 3, 0.0f);
    bad_check("block-ok", 1, bad_block_load());
    bad_block_file(0, 4, 1, 3, 0.0f);
    bad_check("block-size-zero", -1, bad_block_load());
    bad_block_file(17, 4, 1, 3, 0.0f);
    bad_check("block-size-big", -1, bad_block_load());
    bad_block_file(2, 0, 1, 3, 0.0f);
    bad_check("block-steps-zero", -1, bad_block_load());
    bad_block_file(2, 100000, 1, 3, 0.0f);
    bad_check("block-steps-huge", -1, bad_block_load());
    bad_block_file(2, 4, 4, 3, 0.0f);
    bad_check("block-degree", -1, bad_block_load());
    bad_block_file(2, 4, 1, 16, 0.0f);
    bad_check("block-slot-big", -1, bad_block_load());
    bad_block_file(2, 4, 1, -1, 0.0f);
    bad_check("block-slot-negative", -1, bad_block_load());
    bad_block_file(2, 4, 1, 3, infinity);
    bad_check("block-infinity", -1, bad_block_load());
    bad_block_file(2, 4, 1, 3, infinity - infinity);
    bad_check("block-nan", -1, bad_block_load());
    remove("data/block/zzbad.sbl");

    bad_building_file(0, 0, 0, 0);
    bad_check("building-ok", 1, bad_building_load());
    bad_building_file(0x40000000u, 0xffffu, 5, 3);
    bad_check("building-ok-values", 1, bad_building_load());
    bad_building_file(0x12345678u, 0, 0, 0);
    bad_check("building-outer-word", 24, bad_building_load());
    bad_building_file(0, 0x00fffc00u, 0, 0);
    bad_check("building-inner-word", 24, bad_building_load());
    bad_building_file(0x80000005u, 0, 0, 0);
    bad_check("building-block-past-list", 24, bad_building_load());
    bad_building_file(0, 0, 16, 0);
    bad_check("building-wall-big", 24, bad_building_load());
    bad_building_file(0, 0, -1, 0);
    bad_check("building-wall-negative", 24, bad_building_load());
    bad_building_file(0, 0, 0, 16);
    bad_check("building-style-big", 24, bad_building_load());
    bad_building_file(0, 0, 0, -1);
    bad_check("building-style-negative", 24, bad_building_load());
    remove("data/building/zzbad.sbb");
}

/* The sound check: format 0x8010 is signed 16 bit, 0x8008 signed 8 bit, 8 unsigned 8 bit. */
static void bad_wavs(void)
{
    bad_check("wav-ok-16", 1, wav_accepts(44100, 0x8010, 1, 88200));
    bad_check("wav-ok-8", 1, wav_accepts(11025, 8, 1, 11025));
    bad_check("wav-ok-s8", 1, wav_accepts(11025, 0x8008, 1, 11025));
    bad_check("wav-ok-30s", 1, wav_accepts(44100, 0x8010, 1, 44100u * 2u * 30u));
    bad_check("wav-over-30s", 0, wav_accepts(44100, 0x8010, 1, 44100u * 2u * 30u + 2u));
    bad_check("wav-huge", 0, wav_accepts(44100, 0x8010, 1, 0xffffffffu));
    bad_check("wav-empty", 0, wav_accepts(44100, 0x8010, 1, 0));
    bad_check("wav-one-byte-16", 0, wav_accepts(44100, 0x8010, 1, 1));
    bad_check("wav-stereo", 0, wav_accepts(44100, 0x8010, 2, 1000));
    bad_check("wav-no-channels", 0, wav_accepts(44100, 0x8010, 0, 1000));
    bad_check("wav-many-channels", 0, wav_accepts(44100, 0x8010, 255, 1000));
    bad_check("wav-float", 0, wav_accepts(44100, 0x8120, 1, 1000));
    bad_check("wav-s32", 0, wav_accepts(44100, 0x8020, 1, 1000));
    bad_check("wav-big-endian", 0, wav_accepts(44100, 0x9010, 1, 1000));
    bad_check("wav-format-zero", 0, wav_accepts(44100, 0, 1, 1000));
    bad_check("wav-rate-zero", 0, wav_accepts(0, 0x8010, 1, 1000));
    bad_check("wav-rate-negative", 0, wav_accepts(-1, 0x8010, 1, 1000));
    bad_check("wav-rate-low", 0, wav_accepts(3999, 0x8010, 1, 1000));
    bad_check("wav-rate-high", 0, wav_accepts(96001, 0x8010, 1, 1000));
    bad_check("wav-rate-huge", 0, wav_accepts(0x7fffffff, 0x8010, 1, 1000));
}

static int badfiles(void)
{
    static const char long_name[] = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.csm";
    FILE *real;

    _mkdir("model");
    bad_model("ok.csm", "CSMo", 1, 4, 2, 4, 2, BAD_PLAIN);
    bad_model("max.csm", "CSMo", 1, 8192, 8192, 8192, 8192, BAD_PLAIN);
    bad_model("magic.csm", "CSMx", 1, 4, 2, 4, 2, BAD_PLAIN);
    bad_model("version.csm", "CSMo", 2, 4, 2, 4, 2, BAD_PLAIN);
    bad_model("zero_verts.csm", "CSMo", 1, 0, 2, 0, 2, BAD_PLAIN);
    bad_model("zero_tris.csm", "CSMo", 1, 4, 0, 4, 0, BAD_PLAIN);
    bad_model("over_verts.csm", "CSMo", 1, 8193, 2, 8193, 2, BAD_PLAIN);
    bad_model("over_tris.csm", "CSMo", 1, 4, 8193, 4, 8193, BAD_PLAIN);
    bad_model("huge_verts.csm", "CSMo", 1, 0x7fffffffu, 2, 4, 2, BAD_PLAIN);
    bad_model("neg_verts.csm", "CSMo", 1, 0xffffffffu, 2, 4, 2, BAD_PLAIN);
    bad_model("neg_tris.csm", "CSMo", 1, 4, 0xffffffffu, 4, 2, BAD_PLAIN);
    bad_model("wrap_verts.csm", "CSMo", 1, 0x20000000u, 2, 4, 2, BAD_PLAIN);
    bad_model("short.csm", "CSMo", 1, 5, 2, 4, 2, BAD_PLAIN);
    bad_model("long.csm", "CSMo", 1, 4, 2, 5, 2, BAD_PLAIN);
    bad_model("nan.csm", "CSMo", 1, 4, 2, 4, 2, BAD_NAN);
    bad_model("infinity.csm", "CSMo", 1, 4, 2, 4, 2, BAD_INFINITY);
    bad_model("index.csm", "CSMo", 1, 4, 2, 4, 2, BAD_INDEX);
    bad_write("header_only.csm", "CSMo\1\0\0\0", 8);
    bad_write("empty.csm", NULL, 0);

    bad_load("ok.csm", 1);
    bad_check("csm-ok-stored", 2, cl_data_model[BAD_MODEL_SLOT].num_tris);
    bad_load("max.csm", 1);
    bad_load("magic.csm", 0);
    bad_load("version.csm", 0);
    bad_load("zero_verts.csm", 0);
    bad_load("zero_tris.csm", 0);
    bad_load("over_verts.csm", 0);
    bad_load("over_tris.csm", 0);
    bad_load("huge_verts.csm", 0);
    bad_load("neg_verts.csm", 0);
    bad_load("neg_tris.csm", 0);
    bad_load("wrap_verts.csm", 0);
    bad_load("short.csm", 0);
    bad_load("long.csm", 0);
    bad_load("nan.csm", 0);
    bad_load("infinity.csm", 0);
    bad_load("index.csm", 0);
    bad_load("header_only.csm", 0);
    bad_load("empty.csm", 0);
    bad_load("missing.csm", 0);
    bad_load("../ok.csm", 0);
    bad_load("a/b.csm", 0);
    bad_load("a:b.csm", 0);
    bad_load(long_name, 0);
    bad_load("", 0);

    real = fopen("data/weapon/ak47.csm", "rb");
    if (real) {
        unsigned char *copy = malloc(1 << 16);
        size_t size = copy ? fread(copy, 1, 1 << 16, real) : 0;

        fclose(real);
        if (size) {
            bad_write("ak47.csm", copy, size);
            bad_load("ak47.csm", 1);
            bad_check("csm-ak47-tris", 221, cl_data_model[BAD_MODEL_SLOT].num_tris);
        }
        free(copy);
    }
    bad_images();
    bad_wavs();
    bad_maps();
    fprintf(stderr, "SMOKE ASSERT badfiles-all %s\n", bad_failed == 0 ? "PASS" : "FAIL");
    if (bad_failed)
        return fail("a bad file was not refused, or a valid file did not load");
    return shot("badfiles");
}
