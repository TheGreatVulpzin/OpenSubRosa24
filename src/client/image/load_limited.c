/* PNG loading for files that come from outside the game folder (a server, a mod).
 *
 * A file from outside is not trusted: it may ask for a very large image. This loader checks the
 * size in the header before the decoder runs, and it limits the bytes of the pixels.
 */
#include "image/load_limited.h"

#include <limits.h>
#include <string.h>

#include "image/load.h"
#include "image/zlib.h"

enum { PNG_SIGNATURE_SIZE = 8, PNG_HEADER_END = 33, PNG_HEADER_LENGTH = 13, BYTES_PER_PIXEL = 4 };

static const uint8_t png_signature[PNG_SIGNATURE_SIZE] = {0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a};

static uint32_t read_big_endian(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) | ((uint32_t)bytes[2] << 8) | bytes[3];
}

uint8_t *load_png_limited(const uint8_t *buffer, size_t length, uint32_t max_side, uint32_t max_bytes,
                          int *x, int *y, int *comp, int requested)
{
    uint32_t width, height;
    uint8_t *pixels;

    if (buffer == NULL || x == NULL || y == NULL || comp == NULL || length < PNG_HEADER_END || length > INT_MAX)
        return NULL;
    if (memcmp(buffer, png_signature, PNG_SIGNATURE_SIZE) != 0)
        return NULL;
    if (read_big_endian(buffer + 8) != PNG_HEADER_LENGTH || memcmp(buffer + 12, "IHDR", 4) != 0)
        return NULL;
    width = read_big_endian(buffer + 16);
    height = read_big_endian(buffer + 20);
    if (width == 0 || height == 0 || width > max_side || height > max_side)
        return NULL;
    if ((uint64_t)width * height * BYTES_PER_PIXEL > max_bytes)
        return NULL;
    /* The stream may not make more than the header allows: 4 bytes for each pixel and a filter byte
     * for each row of each pass (at most 8 for each line). */
    zlib_set_output_limit((size_t)(((uint64_t)width * BYTES_PER_PIXEL + 8) * height + 64));
    pixels = stbi_png_load_from_memory(buffer, (int)length, x, y, comp, requested);
    zlib_set_output_limit(0);
    if (pixels != NULL && ((uint32_t)*x != width || (uint32_t)*y != height)) {
        stbi_image_free(pixels);
        return NULL;
    }
    return pixels;
}
