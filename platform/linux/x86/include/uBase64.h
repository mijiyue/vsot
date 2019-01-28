#ifndef UTILS_BASE_64_H
#define UTILS_BASE_64_H

#ifdef __cplusplus
extern "C"
{
#endif

int32_t uB64_ntop(const unsigned char *src, size_t srclength, char *target, size_t targsize);
int32_t uB64_pton(const char *src, unsigned char *target, size_t targsize);


#ifdef __cplusplus
}
#endif

#endif

