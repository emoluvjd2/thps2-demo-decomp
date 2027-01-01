// Face-clipping and embedded-area helpers used by generated model geometry.

#include "TYPES.h"
#include "FACEREMOVAL.h"
#include "EDITORPIECES.h"
#include "MEM.h"

/** Points no farther apart than this on every axis count as one. */
enum { SamePointDistance = 3 };

/** Outlines this far apart in depth do not share a plane. */
enum { SeparatePlaneDistance = 2 };

static inline FP *GetIntersection(FP *first1, FP *first2);
static inline Sint32 CrossProduct(Vector &a0, Vector &a1, Vector &b0, Vector &b1);

/**
 * Allocate the fixed face-point pool and reset its cursor.
 */
void FaceRemoval_Setup(void)
{
    FPBuf = (FP *)Mem_New(sizeof(FP) * TOTAL_FP_SLOTS, BIGHEAP, 1);
    CurrentFP = FPBuf;
    FaceRemovalBailed = false;
}

/**
 * Release the face-point pool and clear its base pointer.
 */
void FaceRemoval_Cleanup(void)
{
    Mem_Delete(FPBuf);
    FPBuf = 0;
}

/**
 * Allocate the next point in the fixed pool, marked inside and unlinked.
 *
 * @return The new point.
 */
FP *NewFP(void)
{
    if (NumUsedFps >= MAX_FP_SLOTS)
    {
        FaceRemovalBailed = true;
    }
    ++NumUsedFps;
    CurrentFP->in = PointInside;
    CurrentFP->next = 0;
    CurrentFP->next2 = 0;
    return CurrentFP++;
}

/**
 * Reset the face-point pool cursor and allocation count.
 */
void ResetFPList(void)
{
    NumUsedFps = 0;
    CurrentFP = FPBuf;
    FaceRemovalBailed = false;
}

/**
 * Print a point, with a star if it is not outside the other outline. Nothing
 * calls it; its name is a best guess.
 */
static void PrintPoint(FP *point)
{
    printf("[%d,%d]%c ", point->pt.vx, point->pt.vy, point->in ? '*' : '/');
}

/** Returns whether two face points are at the same place, or nearly so. */
static inline Sint32 PointsAreShared(FP *point1, FP *point2)
{
    Sint32 diffx = point1->pt.vx - point2->pt.vx;
    if (diffx < -SamePointDistance || diffx > SamePointDistance)
    {
        return 0;
    }

    Sint32 diffy = point1->pt.vy - point2->pt.vy;
    if (diffy < -SamePointDistance || diffy > SamePointDistance)
    {
        return 0;
    }

    Sint32 diffz = point1->pt.vz - point2->pt.vz;
    return diffz >= -SamePointDistance && diffz <= SamePointDistance;
}

/** Returns whether the directions a0->a1 and b0->b1 point the same way: their dot product is not negative. */
static inline Sint32 SameDirection(Vector &a0, Vector &a1, Vector &b0, Vector &b1)
{
    Sint32 dot = (a1.vx - a0.vx) * (b1.vx - b0.vx) + (a1.vy - a0.vy) * (b1.vy - b0.vy);
    return dot >= 0;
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
 *         z by SeparatePlaneDistance or more, no point lies inside the other
 *         outline, the trace cannot be closed, or the points run out.
 */
Sint32 GetEmbeddedArea(FP *points1, FP *points2)
{
    FP *points[2];
    FP *start;
    Sint32 other_face;

    points[0] = points1;
    points[1] = points2;

    if (points1->pt.vz - points2->pt.vz >= SeparatePlaneDistance || points2->pt.vz - points1->pt.vz >= SeparatePlaneDistance)
    {
        return 0;
    }

    start = 0;
    for (Sint32 face = 0; face < 2; face++)
    {
        FP *A = points[face];
        FP *B = points[1 - face];
        FP *t1 = A;

        do
        {
            FP *t2 = B;

            do
            {
                if (CrossProduct(t2->pt, t2->next->pt, t2->next->pt, t1->pt) < 0)
                {
                    if (t1->in == PointInside)
                    {
                        t1->in = PointOutside;
                    }
                }

                FP *list = GetIntersection(t1, t2);
                if (FaceRemovalBailed)
                {
                    return 0;
                }
                if (list)
                {
                    FP *temp = list;

                    // Of two crossings only the second is linked in, and it
                    // stays marked as inside: a mistake of the original.
                    temp->in = PointCrossing;
                    while (temp->next)
                    {
                        temp->in = PointCrossing;
                        temp = temp->next;
                    }

                    temp->next = t1->next;
                    t1->next = temp;
                }

                t2 = t2->next;
            } while (t2 != B);

            if (t1->in && !start)
            {
                start = t1;
                other_face = 1 - face;
            }

            t1 = t1->next;
        } while (t1 != A);
    }

    if (!start)
    {
        return 0;
    }

    FP *other_first = points[other_face];
    FP *t = start;
    do
    {
        FP *other = other_first;
        bool shared = false;

        while (true)
        {
            if (PointsAreShared(t, other))
            {
                shared = true;
                break;
            }
            other = other->next;
            if (other == other_first)
            {
                break;
            }
        }

        if (shared)
        {
            t->in = PointInside;
            other->in = PointInside;
            t->next2 = other->next;
            other->next2 = t->next;
        }

        t = t->next;
    } while (t != start);

    t = start;
    while (true)
    {
        if (t->next2)
        {
            if (!t->next->in)
            {
                if (t->next2->in)
                {
                    t->next = t->next2;
                }
                else
                {
                    return 0;
                }
            }
            else if (t->next2->in)
            {
                t->next = t->next2;
            }
        }

        if (PointsAreShared(t->next, start))
        {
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
Sint32 GetArea(FP *list)
{
    Sint32 area = 0;
    FP *point = list;
    do
    {
        area += point->pt.vx * point->next->pt.vy - point->next->pt.vx * point->pt.vy;
        point = point->next;
    } while (point != list);
    area >>= 1;
    if (area < 0) return -area;
    return area;
}

/** Print the points of a circular face outline. Nothing calls it; its name is a best guess. */
static void PrintPoints(FP *list)
{
    printf("points: ");
    FP *point = list;
    do
    {
        printf("[%d,%d,%d] ", point->pt.vx, point->pt.vy, point->pt.vz);
        point = point->next;
    } while (point != list);
    printf("\n");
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
static inline Sint32 CrossProduct(Vector &a0, Vector &a1, Vector &b0, Vector &b1)
{
    return (a1.vx - a0.vx) * (b1.vy - b0.vy) - (a1.vy - a0.vy) * (b1.vx - b0.vx);
}

/**
 * Finds where an edge of one outline meets an edge of the other.  Two edges on
 * one line give the ends of the second edge that lie on the first.  A crossing
 * at an end of the first edge does not count.
 *
 * @param first1  Point the edge of the first outline starts at.
 * @param first2  Point the edge of the second outline starts at.
 * @return List of one or two new points, or null when the edges do not meet.
 */
static inline FP *GetIntersection(FP *first1, FP *first2)
{
    FP *add1 = 0;
    FP *add2 = 0;
    Vector *a = &first1->pt;
    Vector *b = &first1->next->pt;
    Vector *c = &first2->pt;
    Vector *d = &first2->next->pt;
    Sint32 cross1 = CrossProduct(*a, *b, *b, *c);
    Sint32 cross2 = CrossProduct(*a, *b, *b, *d);
    Sint32 cross3 = CrossProduct(*c, *d, *d, *a);
    Sint32 cross4 = CrossProduct(*c, *d, *d, *b);

    if (!cross1 && !cross2 && !cross3 && !cross4)
    {
        Sint32 abc = SameDirection(*a, *b, *b, *c);
        Sint32 abd = SameDirection(*a, *b, *b, *d);
        Sint32 bac = SameDirection(*b, *a, *a, *c);
        Sint32 bad = SameDirection(*b, *a, *a, *d);
        Sint32 cda = SameDirection(*c, *d, *d, *a);
        Sint32 cdb = SameDirection(*c, *d, *d, *b);
        Sint32 dca = SameDirection(*d, *c, *c, *a);
        Sint32 dcb = SameDirection(*d, *c, *c, *b);

        if (abc == abd && bac == bad && cda != cdb && dca != dcb)
        {
            add1 = NewFP();
            add1->pt = *c;
            add2 = NewFP();
            add2->pt = *d;
        }
        else if (abc != abd && bac == bad && cda == cdb && dca != dcb)
        {
            add1 = NewFP();
            add1->pt = *c;
        }
        else if (abc == abd && bac != bad && cda != cdb && dca == dcb)
        {
            add1 = NewFP();
            add1->pt = *d;
        }

        // Either point may be missing here, and is read all the same: a mistake of
        // the original.
        if (PointsAreShared(add1, first1) || PointsAreShared(add1, first1->next))
        {
            add1 = 0;
        }
        if (PointsAreShared(add2, first1) || PointsAreShared(add2, first1->next))
        {
            add2 = 0;
        }

        if (add1)
        {
            if (add2)
            {
                add1->next = add2;
            }
        }
        else if (add2)
        {
            add1 = add2;
        }
        return add1;
    }

    bool test1 = false;
    if ((cross1 <= 0 && cross2 >= 0) || (cross1 >= 0 && cross2 <= 0))
    {
        test1 = true;
    }

    bool test2 = false;
    if ((cross3 <= 0 && cross4 >= 0) || (cross3 >= 0 && cross4 <= 0))
    {
        test2 = true;
    }

    if (PointsAreShared(first1, first2) || PointsAreShared(first1, first2->next) || PointsAreShared(first1->next, first2) || PointsAreShared(first1->next, first2->next))
    {
        return 0;
    }

    if (!test1 || !test2)
    {
        return 0;
    }

    add1 = NewFP();
    Sint32 r_num = (c->vy - a->vy) * (b->vx - a->vx) - (c->vx - a->vx) * (b->vy - a->vy);
    Sint32 r_dnom = (d->vx - c->vx) * (b->vy - a->vy) - (d->vy - c->vy) * (b->vx - a->vx);
    // How far along the second edge the crossing lies, in 1024ths.
    r_num = (r_num << 6) / (r_dnom >> 4);

    add1->pt.vx = c->vx + ((r_num * (d->vx - c->vx)) >> 10);
    add1->pt.vy = c->vy + ((r_num * (d->vy - c->vy)) >> 10);
    add1->pt.vz = c->vz;

    if (PointsAreShared(add1, first1) || PointsAreShared(add1, first1->next))
    {
        add1 = 0;
    }
    return add1;
}
