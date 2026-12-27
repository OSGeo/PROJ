

#include <math.h>

#include "proj.h"
#include "proj_internal.h"

PROJ_HEAD(nicol, "Nicolosi Globular") "\n\tMisc Sph, no inv";

// Keep special cases within sub-millimetre accuracy at Earth scale.
#define EPS 1e-12

static PJ_XY nicol_s_forward(PJ_LP lp, PJ *P) { /* Spheroidal, forward */
    PJ_XY xy = {0.0, 0.0};
    (void)P;

    if (fabs(lp.lam) < EPS) {
        xy.x = 0;
        xy.y = lp.phi;
    } else if (fabs(lp.phi) < EPS) {
        xy.x = lp.lam;
        xy.y = 0.;
    } else if (fabs(fabs(lp.lam) - M_HALFPI) < EPS) {
        xy.x = lp.lam * cos(lp.phi);
        xy.y = M_HALFPI * sin(lp.phi);
    } else if (fabs(fabs(lp.phi) - M_HALFPI) < EPS) {
        xy.x = 0;
        xy.y = lp.phi;
    } else {
        const double b = M_HALFPI / lp.lam - lp.lam / M_HALFPI;
        const double c = lp.phi / M_HALFPI;
        const double s = sin(lp.phi);
        const double cosphi = cos(lp.phi);
        const double delta = s - c;
        const double q = b / ((1 - c) * (1 + c));
        const double r = q * delta;
        const double denom = 1 + r * r;

        // In units of pi/2, subtracting the meridian and parallel circle
        // equations gives y = s - r*x. Solve only for x so both coordinates
        // use the same intersection even when b changes sign at 90 degrees.
        // Write 2*s*(s-c) - (1-c*c) as (s-c)^2 - cos(phi)^2 near the poles.
        const double m = 0.5 * q * (delta * delta - cosphi * cosphi) / denom;
        const double k = cosphi * cosphi / denom;
        const double root = copysign(sqrt(m * m + k), lp.lam);
        // Rationalize the root near the central meridian.
        const double x = m * root < 0 ? k / (root - m) : m + root;
        xy.x = M_HALFPI * x;
        xy.y = M_HALFPI * (s - r * x);
    }
    return (xy);
}

PJ *PJ_PROJECTION(nicol) {
    P->es = 0.;
    P->fwd = nicol_s_forward;

    return P;
}
