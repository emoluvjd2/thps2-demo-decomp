// Face-clipping and embedded-area helpers used by generated model geometry.

#include "TYPES.h"
#include "FACEREMOVAL.h"
#include "MEM.h"
#include <STDIO.H>

FP *FPBuf;
FP *CurrentFP;
Sint32 NumUsedFps;

static FP *GetIntersection(FP *first1, FP *first2);
static Sint32 CrossProduct(Vector &a0, Vector &a1, Vector &b0, Vector &b1);

// Functions

/**
 * Allocate the fixed face-point pool and reset its cursor.
 */
void FaceRemoval_Setup(void) {
    FPBuf = (FP *)Mem_New(sizeof(FP) * FaceRemovalPoolCapacity, 1, 1);
    CurrentFP = FPBuf;
}


/**
 * Release the face-point pool and clear its base pointer.
 */
void FaceRemoval_Cleanup(void) {
    Mem_Delete(FPBuf);
    FPBuf = 0;
}


/**
 * Allocate the next point in the fixed pool, marked inside and unlinked.
 *
 * @return The new point.
 */
FP *NewFP(void) {
    ++NumUsedFps;
    CurrentFP->in = 1;
    CurrentFP->next = 0;
    CurrentFP->next2 = 0;
    return CurrentFP++;
}


/**
 * Reset the face-point pool cursor and allocation count.
 */
void ResetFPList(void) {
    NumUsedFps = 0;
    CurrentFP = FPBuf;
}

/**
 * Print a projected point and its marker during face clipping.
 * The format survives in the demo. The parameter list is inferred.
 */
static void PrintPoint(Sint32 x, Sint32 y, char marker) {
    printf("[%d,%d]%c ", x, y, marker);
}

/** Returns whether two face-removal points occupy the same rounded position. */
static inline Sint32 PointsAreShared(FP *point1, FP *point2) {
    Sint32 diffx;
    Sint32 diffy;
    Sint32 diffz;

    diffx = point1->pt.vx - point2->pt.vx;
    if (diffx < -3 || diffx > 3) {
        return 0;
    }

    diffy = point1->pt.vy - point2->pt.vy;
    if (diffy < -3 || diffy > 3) {
        return 0;
    }

    diffz = point1->pt.vz - point2->pt.vz;
    return diffz >= -3 && diffz <= 3;
}

/** Returns the signed two-dimensional cross product between two point pairs. */
static inline Sint32 FaceCrossProduct(Vector &a0, Vector &a1, Vector &b0, Vector &b1) {
    return (a1.vx - a0.vx) * (b1.vy - b0.vy) -
           (a1.vy - a0.vy) * (b1.vx - b0.vx);
}

/** Returns the two-dimensional dot product between two point-pair directions. */
static inline Sint32 FaceDotProduct(Vector &a0, Vector &a1, Vector &b0, Vector &b1) {
    Sint32 dot = (a1.vx - a0.vx) * (b1.vx - b0.vx) +
              (a1.vy - a0.vy) * (b1.vy - b0.vy);
    return dot;
}


/**
 * Measures the region where two face outlines overlap, so the caller can take
 * it off both faces' areas.  Each point loses its inside flag if it lies
 * outside an edge of the other outline, edge crossings are spliced into the
 * lists, and matching points in the two lists are cross-linked through next2.
 * The overlap is then traced from the first inside point, switching lists at
 * the cross-links, and measured with GetArea.  Both lists are modified.
 *
 * @param points1  First circular face-point list.
 * @param points2  Second circular face-point list.
 * @return Area of the overlap, or zero when the lists' first points differ in
 *         z by two or more, no point lies inside the other outline, or the
 *         trace cannot be closed.
 */
Sint32 GetEmbeddedArea(FP *points1, FP *points2) {
    FP *points[2];
    FP *start;
    Sint32 other_face;
    FP *other_first;
    FP *t;

    points[0] = points1;
    points[1] = points2;

    if (points1->pt.vz - points2->pt.vz >= 2 ||
        points2->pt.vz - points1->pt.vz >= 2) {
        return 0;
    }

    start = 0;
    {
        Sint32 face;
        Sint32 other_index;
        FP **face_cursor;
        FP **other_cursor;

        face = 0;
        other_index = 1;
        face_cursor = points;
        other_cursor = points + 1;

        for (; face < 2; face++) {
            FP *A = *face_cursor;
            FP *B = *other_cursor;
            FP *t1 = A;

            do {
                FP *t2 = B;

                do {
                    FP *list;

                    if (CrossProduct(t2->pt, t2->next->pt, t2->next->pt, t1->pt) < 0) {
                        Sint32 inside = 1;
                        if (t1->in == inside) {
                            t1->in = 0;
                        }
                    }

                    list = GetIntersection(t1, t2);
                    if (list) {
                        FP *temp = list;

                        temp->in = 2;
                        while (temp->next) {
                            temp->in = 2;
                            temp = temp->next;
                        }

                        temp->next = t1->next;
                        t1->next = temp;
                    }

                    t2 = t2->next;
                } while (t2 != B);

                if (t1->in && !start) {
                    start = t1;
                    other_face = other_index;
                }

                t1 = t1->next;
            } while (t1 != A);

            other_cursor--;
            other_index--;
            face_cursor++;
        }
    }

    if (!start) {
        return 0;
    }

    other_first = points[other_face];
    t = start;
    do {
        FP *other = other_first;
        bool shared = false;

        do {
            if (PointsAreShared(t, other)) {
                shared = true;
                goto shared_point_found;
            }
            other = other->next;
        } while (other != other_first);

shared_point_found:
        if (shared) {
            t->in = 1;
            other->in = 1;
            t->next2 = other->next;
            other->next2 = t->next;
        }

        t = t->next;
    } while (t != start);

    t = start;
    for (;;) {
        FP *other = t->next2;

        if (other) {
            if (!t->next->in) {
                if (!other->in) {
                    return 0;
                }
                t->next = other;
            } else if (other->in) {
                t->next = other;
            }
        }

        if (PointsAreShared(t->next, start)) {
            t->next = start;
            return GetArea(start);
        }

        t = t->next;
    }
}


/**
 * Computes the area enclosed by a circular point list from the x and y
 * coordinates of its points, using the shoelace formula.  The doubled area is
 * halved before its sign is removed, so when it is odd a list with a negative
 * doubled area comes out one larger than the same list wound the other way.
 *
 * @param list  Circular polygon point list.
 * @return Absolute area of the polygon.
 */
Sint32 GetArea(FP *list) {
    Sint32 area = 0;
    FP *point = list;
    do {
        area += point->pt.vx * point->next->pt.vy -
                point->next->pt.vx * point->pt.vy;
        point = point->next;
    } while (point != list);
    area >>= 1;
    if (area < 0) return -area;
    return area;
}


/**
 * Print each vertex of a circular face outline once, starting at list.
 * The retail editor retains the traversal without the diagnostic output.
 */
static void PrintPoints(FP *list) {
    FP *point = list;
    printf("points: ");
    do {
        printf("[%d,%d,%d] ", point->pt.vx, point->pt.vy, point->pt.vz);
        point = point->next;
    } while (point != list);
    printf("\n");
}

/**
 * Computes intersection of two line segments from polygon edge lists
 *
 * @param first1  First directed polygon edge.
 * @param first2  Second directed polygon edge.
 * @return Newly allocated intersection point list, or null when the edges do not intersect.
 */
static FP *GetIntersection(FP *first1, FP *first2) {
    FP *add1;
    FP *add2;
    Vector *b = &first1->next->pt;
    Vector *c = &first2->pt;
    Vector *d = &first2->next->pt;
    Sint32 cross1 = FaceCrossProduct(first1->pt, *b, *b, *c);
    Sint32 cross2 = FaceCrossProduct(first1->pt, *b, *b, *d);
    Sint32 cross3 = FaceCrossProduct(*c, *d, *d, first1->pt);
    Sint32 cross4 = FaceCrossProduct(*c, *d, *d, *b);
    char test1;
    char test2;
    Sint32 r_num;
    Sint32 r_dnom;

    add1 = 0;
    add2 = 0;

    if (!cross1 && !cross2 && !cross3 && !cross4) {
        Sint32 abc = FaceDotProduct(first1->pt, *b, *b, *c) >= 0;
        Sint32 abd = FaceDotProduct(first1->pt, *b, *b, *d) >= 0;
        Sint32 bac = FaceDotProduct(*b, first1->pt, first1->pt, *c) >= 0;
        Sint32 bad = FaceDotProduct(*b, first1->pt, first1->pt, *d) >= 0;
        Sint32 cda = FaceDotProduct(*c, *d, *d, first1->pt) >= 0;
        Sint32 cdb = FaceDotProduct(*c, *d, *d, *b) >= 0;
        Sint32 dca = FaceDotProduct(*d, *c, *c, first1->pt) >= 0;
        Sint32 dcb = FaceDotProduct(*d, *c, *c, *b) >= 0;

        if (abc == abd && bac == bad && cda != cdb && dca != dcb) {
            add1 = NewFP();
            add1->pt = first2->pt;
            add2 = NewFP();
            add2->pt = *d;
        } else if (abc != abd && bac == bad && cda == cdb && dca != dcb) {
            add1 = NewFP();
            add1->pt = *c;
        } else if (abc == abd && bac != bad && cda != cdb && dca == dcb) {
            add1 = NewFP();
            add1->pt = *d;
        }

        if (PointsAreShared(add1, first1) || PointsAreShared(add1, first1->next)) {
            add1 = 0;
        }
        if (PointsAreShared(add2, first1) || PointsAreShared(add2, first1->next)) {
            add2 = 0;
        }

        if (add1) {
            if (add2) {
                add1->next = add2;
            }
        } else if (add2) {
            add1 = add2;
        }
        return add1;
    }

    test1 = 0;
    if ((cross1 <= 0 && cross2 >= 0) || (cross1 >= 0 && cross2 <= 0)) {
        test1 = 1;
    }

    test2 = 0;
    if ((cross3 <= 0 && cross4 >= 0) || (cross3 >= 0 && cross4 <= 0)) {
        test2 = 1;
    }

    if (PointsAreShared(first1, first2) ||
        PointsAreShared(first1, first2->next) ||
        PointsAreShared(first1->next, first2) ||
        PointsAreShared(first1->next, first2->next)) {
        return 0;
    }

    if (!test1 || !test2) {
        return 0;
    }

    add1 = NewFP();
    r_num = (c->vy - first1->pt.vy) * (b->vx - first1->pt.vx) -
            (c->vx - first1->pt.vx) * (b->vy - first1->pt.vy);
    r_dnom = (d->vx - c->vx) * (b->vy - first1->pt.vy) -
             (d->vy - c->vy) * (b->vx - first1->pt.vx);
    r_num <<= 6;
    r_dnom >>= 4;
    r_num /= r_dnom;

    add1->pt.vx = c->vx + ((r_num * (d->vx - c->vx)) >> 10);
    add1->pt.vy = c->vy + ((r_num * (d->vy - c->vy)) >> 10);
    add1->pt.vz = c->vz;

    if (PointsAreShared(add1, first1) || PointsAreShared(add1, first1->next)) {
        add1 = 0;
    }
    return add1;
}


/**
 * Returns the two-dimensional cross product of the directions a0->a1 and
 * b0->b1: (a1.x-a0.x)*(b1.y-b0.y) - (a1.y-a0.y)*(b1.x-b0.x).
 *
 * @param a0  First point of the first directed pair.
 * @param a1  Second point of the first directed pair.
 * @param b0  First point of the second directed pair.
 * @param b1  Second point of the second directed pair.
 * @return Signed two-dimensional cross product of the pair directions.
 */
static Sint32 CrossProduct(Vector &a0, Vector &a1, Vector &b0, Vector &b1) {
    return FaceCrossProduct(a0, a1, b0, b1);
}
