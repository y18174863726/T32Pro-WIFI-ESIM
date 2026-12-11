#ifndef CONTOURS_H
#define CONTOURS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int x;
    int y;
    int width;
    int height;
    int area;
} mxu_contour_rect;

/*
 * Contours-like helper based on connected components.
 * Returns number of output rects.
 */
int mxuContoursFromBinary(
    const unsigned char *data,
    const unsigned char *valid_mask,
    int width,
    int height,
    int connectivity,
    int min_area,
    mxu_contour_rect *out_rects,
    int max_rects
);

#ifdef __cplusplus
}
#endif

#endif /* CONTOURS_H */
