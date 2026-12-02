/* Load a PNG image from outside the game files, with size limits. See load_limited.c. */
#ifndef CL_IMAGE_LOAD_LIMITED_H
#define CL_IMAGE_LOAD_LIMITED_H
#include <stddef.h>
#include <stdint.h>

/* Load a PNG from a buffer. Only a PNG loads: the 8 letter signature and the first chunk (the
 * header, 13 bytes) are checked first. The width and the height must be at least 1 and at most
 * max_side, and the size of the image with 4 bytes for each pixel must be at most max_bytes. Both
 * checks use the numbers of the header and come before any decode and any allocation. The result
 * is the same as stbi_png_load_from_memory, or NULL when a check fails. Free it with stbi_image_free. */
uint8_t *load_png_limited(const uint8_t *buffer, size_t length, uint32_t max_side, uint32_t max_bytes,
                          int *x, int *y, int *comp, int requested);

#endif /* CL_IMAGE_LOAD_LIMITED_H */
