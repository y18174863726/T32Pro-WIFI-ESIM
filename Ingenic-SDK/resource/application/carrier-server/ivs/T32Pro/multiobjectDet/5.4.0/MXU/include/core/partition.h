#ifndef PARTITION_H
#define PARTITION_H

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*mxu_partition_eq_fn)(int i, int j, void *userdata);

/*
 * OpenCV-style partition:
 * - nitems: number of elements
 * - labels: output cluster id per element, size nitems
 * - eq_fn: predicate to decide whether i and j are equivalent
 * Returns number of clusters.
 */
int mxuPartition(int nitems, int *labels, mxu_partition_eq_fn eq_fn, void *userdata);

#ifdef __cplusplus
}
#endif

#endif /* PARTITION_H */
