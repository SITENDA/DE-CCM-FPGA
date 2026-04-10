#ifndef SAMPLING_H
#define SAMPLING_H

#include <stdint.h>

#ifndef MAX_POLYGONS
#define MAX_POLYGONS   200
#endif
#ifndef MAX_VERTICES_PER_POLYGON
#define MAX_VERTICES_PER_POLYGON   50
#endif
#ifndef MAX_VERTICES
#define MAX_VERTICES   MAX_POLYGONS * MAX_VERTICES_PER_POLYGON
#endif

typedef struct {
    double x;
    double y;
} Point2D;

typedef struct {
    uint32_t vertex_count;
    Point2D vertices[MAX_VERTICES];
} Polygon2D;

#endif  //  SAMPLING_H
