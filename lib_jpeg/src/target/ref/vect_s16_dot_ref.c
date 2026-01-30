#if !defined(__XS3A__)

#include <stdint.h>

int64_t vect_s16_dot(
    const int16_t b[], const int16_t c[], const unsigned length)
{
    int64_t acc = 0;
    for (unsigned i = 0; i < length; i++) {
        acc += (int64_t)b[i] * (int64_t)c[i];
    }
    return acc;
}

#endif // !defined(__XS3A__)
