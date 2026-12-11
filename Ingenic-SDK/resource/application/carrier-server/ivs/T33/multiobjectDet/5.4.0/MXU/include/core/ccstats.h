#ifndef CCSTATS_H
#define CCSTATS_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * connectedComponentsWithStats-like API for U8 single channel binary image.
 * Foreground pixels are where data[idx] != 0 and (valid_mask == NULL or valid_mask[idx] != 0).
 *
 * stats[label * 5 + k]: k={0:x,1:y,2:width,3:height,4:area}
 * centroids[label * 2 + k]: k={0:cx,1:cy}
 * labels is optional output image with same size, background=0.
 */
int mxuConnectedComponentsWithStatsU8(
    const unsigned char *data,
    const unsigned char *valid_mask,
    int width,
    int height,
    int connectivity,
    int *labels,
    int max_labels,
    int *stats,
    double *centroids,
    int *num_labels_out
);

#ifdef __cplusplus
}
#endif

#endif /* CCSTATS_H */
