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

/*
 * C port of the mxu-t32-c++ external contours + boundRect path.
 *
 * It consumes a binary mask and returns external-contour bounding rectangles.
 * The input mask is not modified; a reusable thread-local scratch copy is used
 * because the original C++ contour scanner clears each found ROI.
 */
int mxuFindExternalContourRectsU8(
    const unsigned char *mask,
    const unsigned char *silh,
    int width,
    int height,
    int mask_stride,
    int silh_stride,
    int min_width,
    int min_height,
    float min_fill_ratio,
    mxu_contour_rect *out_rects,
    int max_rects
);

#ifdef __cplusplus
}
#endif

#endif /* CONTOURS_H */
