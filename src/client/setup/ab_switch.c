/* See ab_switch.h. */
#include "setup/ab_switch.h"

#include <stdlib.h>
#include <string.h>

static const char *const names[AB_PASSES] = {
    "sectorshadow", "interiorshadow", "modelshadow", "landscapedepth", "interiordepth", "windows", "atmosphere",
    "wholedepth", "sectors", "landscape", "interior", "models", "sprites",
    "depthcopy", "maskquads", "blur",
    "scissor", "ssbuild", "ssupload", "isbuild", "isdraw", "msbuild", "msdraw", "overlay", "display", "nocache", "nocacheis"
};

int cl_shadow_models = 1;
int cl_shadow_buildings = 1;
int cl_shadow_interiors = 1;

int shadow_option_off(int pass)
{
    if (pass == AB_MODELSHADOW)
        return !cl_shadow_models;
    if (pass == AB_SECTORSHADOW)
        return !cl_shadow_buildings;
    if (pass == AB_INTERIORSHADOW)
        return !cl_shadow_interiors;
    return 0;
}

static int ready;
static unsigned fixed_mask;
static unsigned alt[AB_PASSES];
static int alt_count;
static int block = 30;
static int frame;
static unsigned current_mask;

static int find_pass(const char *text, size_t length)
{
    int i;
    for (i = 0; i < AB_PASSES; i++)
        if (strlen(names[i]) == length && !strncmp(names[i], text, length))
            return i;
    return -1;
}

/* Walk a list of names with commas. A name that is not known is ignored. */
static void read_list(const char *text, int *out, int *count)
{
    while (text != NULL && *text) {
        const char *end = strchr(text, ',');
        size_t length = end ? (size_t)(end - text) : strlen(text);
        int pass = find_pass(text, length);
        if (pass >= 0 && *count < AB_PASSES)
            out[(*count)++] = pass;
        text = end ? end + 1 : NULL;
    }
}

/* The list of SR_AB_ALT: a state is one name, or several names joined with plus (nocache+nocacheis), and the states are split with commas. */
static void read_states(const char *text)
{
    while (text != NULL && *text && alt_count < AB_PASSES) {
        const char *end = strchr(text, ',');
        const char *stop = end ? end : text + strlen(text);
        unsigned mask = 0;

        while (text < stop) {
            const char *plus = memchr(text, '+', (size_t)(stop - text));
            const char *name_end = plus ? plus : stop;
            int pass = find_pass(text, (size_t)(name_end - text));

            if (pass >= 0)
                mask |= 1u << pass;
            text = plus ? plus + 1 : stop;
        }
        if (mask != 0)
            alt[alt_count++] = mask;
        text = end ? end + 1 : NULL;
    }
}

static void setup(void)
{
    int list[AB_PASSES], count = 0, i;
    const char *text;

    ready = 1;
    read_list(getenv("SR_AB_SKIP"), list, &count);
    for (i = 0; i < count; i++)
        fixed_mask |= 1u << list[i];
    read_states(getenv("SR_AB_ALT"));
    text = getenv("SR_AB_BLOCK");
    if (text != NULL && atoi(text) > 0)
        block = atoi(text);
    current_mask = fixed_mask;
}

int ab_skip(int pass)
{
    if (!ready)
        setup();
    return (int)((current_mask >> pass) & 1u);
}

int ab_state(void)
{
    int step;
    if (!ready)
        setup();
    if (alt_count == 0)
        return 0;
    /* The cycle has one state for each name, and a base state (0) before each one. */
    step = (frame / block) % (alt_count * 2);
    return (step & 1) ? (step / 2) + 1 : 0;
}

void ab_frame(void)
{
    int state;
    frame++;
    state = ab_state();
    current_mask = fixed_mask;
    if (state > 0)
        current_mask |= alt[state - 1];
}
