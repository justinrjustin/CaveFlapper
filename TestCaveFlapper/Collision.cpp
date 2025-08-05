#include "Collision.h"
#include <algorithm>
#include <vector>

// Helper function to check if point q lies on segment pr
// Used for collinear cases in line segment intersection
bool onSegment(SDL_Point p, SDL_Point q, SDL_Point r) {
    return (q.x <= std::max(p.x, r.x) && q.x >= std::min(p.x, r.x) &&
            q.y <= std::max(p.y, r.y) && q.y >= std::min(p.y, r.y));
}

// Helper function to find orientation of ordered triplet (p, q, r).
// The function returns following values:
// 0 --> p, q and r are collinear
// 1 --> Clockwise
// 2 --> Counterclockwise
int orientation(SDL_Point p, SDL_Point q, SDL_Point r) {
    // We use long to prevent overflow during multiplication
    long val = (long)(q.y - p.y) * (r.x - q.x) -
               (long)(q.x - p.x) * (r.y - q.y);

    if (val == 0) return 0;  // collinear
    return (val > 0) ? 1 : 2; // clock or counterclock wise
}

// The main function that returns true if line segment p1q1 and p2q2 intersect.
bool doIntersect(SDL_Point p1, SDL_Point q1, SDL_Point p2, SDL_Point q2) {
    // Find the four orientations needed for general and special cases
    int o1 = orientation(p1, q1, p2);
    int o2 = orientation(p1, q1, q2);
    int o3 = orientation(p2, q2, p1);
    int o4 = orientation(p2, q2, q1);

    // General case: Non-collinear and orientations differ
    if (o1 != 0 && o1 != o2 && o3 != 0 && o3 != o4)
        return true;

    // Special Cases:
    // p1, q1 and p2 are collinear and p2 lies on segment p1q1
    if (o1 == 0 && onSegment(p1, p2, q1)) return true;

    // p1, q1 and q2 are collinear and q2 lies on segment p1q1
    if (o2 == 0 && onSegment(p1, q2, q1)) return true;

    // p2, q2 and p1 are collinear and p1 lies on segment p2q2
    if (o3 == 0 && onSegment(p2, p1, q2)) return true;

    // p2, q2 and q1 are collinear and q1 lies on segment p2q2
    if (o4 == 0 && onSegment(p2, q1, q2)) return true;

    return false; // Doesn't fall in any of the above cases
}


// Helper function for point-in-polygon (Ray Casting Algorithm)
// This algorithm assumes a non-self-intersecting polygon.
bool isPointInPolygon(const SDL_Point& point, const std::vector<SDL_Point>& polygon) {
    int n = polygon.size();
    bool inside = false;
    if (n < 3) return false; // A polygon needs at least 3 vertices

    // Iterate through each edge of the polygon
    for (int i = 0, j = n - 1; i < n; j = i++) {
        // Check if the ray from 'point' intersects the current edge (polygon[j] to polygon[i])
        // The condition ((polygon[i].y > point.y) != (polygon[j].y > point.y))
        // checks if the edge crosses the horizontal ray (if the y-coordinates of the edge endpoints
        // straddle the y-coordinate of the point).
        // The second part calculates the x-coordinate of the intersection point of the ray and the edge.
        // If point.x is less than this intersection x-coordinate, it means the intersection
        // is to the right of the point, so we toggle the 'inside' flag.
        if (((polygon[i].y > point.y) != (polygon[j].y > point.y)) &&
            (point.x < (polygon[j].x - polygon[i].x) * (point.y - polygon[i].y) /
                       (polygon[j].y - polygon[i].y) + polygon[i].x)) {
            inside = !inside;
        }
    }
    return inside;
}


// Function to check for collision between an AABB (rectangle) and a polygon
// This function uses three main checks:
// 1. Are any of the rectangle's corners inside the polygon?
// 2. Are any of the polygon's points inside the rectangle?
// 3. Do any of the rectangle's edges intersect any of the polygon's edges?
bool checkRectPolygonCollision(const SDL_Rect& rect, const std::vector<SDL_Point>& polygonPoints) {
    if (polygonPoints.empty()) return false;

    // 1. Check if any of the rectangle's corners are inside the polygon
    SDL_Point rectCorners[4] = {
            {rect.x, rect.y},
            {rect.x + rect.w, rect.y},
            {rect.x, rect.y + rect.h},
            {rect.x + rect.w, rect.y + rect.h}
    };

    for (int i = 0; i < 4; ++i) {
        if (isPointInPolygon(rectCorners[i], polygonPoints)) {
            return true; // Collision detected
        }
    }

    // 2. Check if any of the polygon's points are inside the rectangle
    for (const auto& polyPoint : polygonPoints) {
        if (SDL_PointInRect(&polyPoint, &rect)) {
            return true; // Collision detected
        }
    }

    // 3. Check for intersections between rectangle edges and polygon edges
    // Define the 4 edges of the rectangle
    SDL_Point rectEdges[4][2] = {
            {{rect.x, rect.y}, {rect.x + rect.w, rect.y}},         // Top edge
            {{rect.x + rect.w, rect.y}, {rect.x + rect.w, rect.y + rect.h}}, // Right edge
            {{rect.x + rect.w, rect.y + rect.h}, {rect.x, rect.y + rect.h}}, // Bottom edge
            {{rect.x, rect.y + rect.h}, {rect.x, rect.y}}          // Left edge
    };

    int n = polygonPoints.size();
    // Iterate through each edge of the polygon
    for (int i = 0; i < n; ++i) {
        SDL_Point polyEdgeP1 = polygonPoints[i];
        SDL_Point polyEdgeP2 = polygonPoints[(i + 1) % n]; // Connects last point to first to close polygon

        // Check this polygon edge against all 4 rectangle edges
        for (int j = 0; j < 4; ++j) {
            if (doIntersect(polyEdgeP1, polyEdgeP2, rectEdges[j][0], rectEdges[j][1])) {
                return true; // Collision detected
            }
        }
    }

    return false; // No collision found after all checks
}