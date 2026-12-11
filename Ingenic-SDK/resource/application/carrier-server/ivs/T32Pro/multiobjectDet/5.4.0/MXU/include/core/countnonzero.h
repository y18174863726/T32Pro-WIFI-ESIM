#ifndef COUNTNONZERO_H
#define COUNTNONZERO_H

#ifdef __cplusplus
extern "C" {
#endif

int mxuCountNonZeroU8(const unsigned char *data, int width, int height);
int mxuCountNonZeroU8Masked(const unsigned char *data, const unsigned char *mask, int width, int height);
int mxuCountNonZeroU8Reset(unsigned char *data, int width, int height);

#ifdef __cplusplus
}
#endif

#endif /* COUNTNONZERO_H */
