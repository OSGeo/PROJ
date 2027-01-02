/*
 * Equal-Difference Parallel Polyconical Projection (edpp)
 *
 * Spherical compromise polyconic projection corresponding to Hao Xiaoguang &
 * Xue Huaiping's "generalized equip-difference parallel polyconical
 * projection" (广义等差分纬线多圆锥投影). In normal aspect it reproduces the
 * latitudinally equal-differential polyconic used for Hao's Series World Maps
 * (系列世界地图). The Southern and Northern Hemisphere vertical editions are
 * obtained via +proj=ob_tran +o_proj=edpp +axis=seu (or +proj=pipeline with
 * +proj=affine).
 *
 * Parallel-arc parameters y0(φ), yn(φ) and xn(φ) use the fifth-degree
 * polynomial approximation published in Appendix 1 of Hao (2011), which fits
 * the 1963 China Cartographic Publishing House design table documented in
 * Wu (1980). Meridian spacing follows the equal-difference law with
 * b = 1.1 and C = 1/(11π).
 *
 * References:
 *   Hao, Xiaoguang & Xue, Huaiping (2001). "Generalized Equip-Difference
 *     Parallel Polyconical Projection Method for the Global Map", Proceedings
 *     of the 20th International Cartographic Conference (ICC 2001), Beijing.
 *     https://icaci.org/files/documents/ICC_proceedings/ICC2001/icc2001/file/f08034.pdf
 *   Hao, Xiaoguang (2011). Crossing Four Hundred Years of Longitude and
 *     Latitude: Collected Papers on the Series World Maps
 *     (《经纬跨越四百年——系列世界地图文集》), Surveying and Mapping Press
 *     (测绘出版社), Beijing, Appendix 1 (polynomial coefficients used here).
 *   Wu, Zhongxing (吴忠性) (1980). Map Projections (《地图投影》), Surveying
 *     and Mapping Publishing House (测绘出版社), Beijing, pp. 129–138
 *     (1963 China Cartographic Publishing House design table).
 */

#include <algorithm>
#include <cmath>

#include "proj.h"
#include "proj_internal.h"

PROJ_HEAD(edpp, "Equal-Difference Parallel Polyconical")
"\n\tPolyconic, Sph";

namespace {

constexpr double B_SPACING = 1.1;
constexpr double C_SPACING = 0.028937262380344605; // C * pi = 1 / 11
constexpr double LAMBDA_N = M_PI;
constexpr double INV_TOL = 1e-14;
constexpr int MAX_BISECT = 100;

/* Parallel-arc parameters from Hao (2011), Appendix 1. */
inline void edpp_params(double phi, double &y0, double &yn, double &xn) {
    const double phi2 = phi * phi;
    const double phi3 = phi2 * phi;
    const double phi5 = phi3 * phi2;
    y0 = 0.9953510305742277 * phi + 0.014761224628025876 * phi3;
    yn = 1.501487749065408 * phi - 0.23845050808110835 * phi3 +
         0.03725714354686819 * phi5;
    const double xn_sq = 6.5736602244998785 - 1.625 * yn * yn;
    xn = (xn_sq > 0.0 ? std::sqrt(xn_sq) : 0.0) + 0.025898131504747363;
}

inline double edpp_residual(double phi, double x, double y) {
    if (std::fabs(phi) < 1e-12)
        return y;
    double y0, yn, xn;
    edpp_params(phi, y0, yn, xn);
    const double dy = yn - y0;
    const double rho = (xn * xn + dy * dy) / (2.0 * dy);
    return std::copysign(1.0, rho) *
           (std::fabs(rho) - std::hypot(x, y - y0 - rho));
}

} // anonymous namespace

static PJ_XY edpp_s_forward(PJ_LP lp, PJ *P) {
    PJ_XY xy = {0.0, 0.0};
    double y0, yn, xn;
    edpp_params(lp.phi, y0, yn, xn);
    const double frac =
        B_SPACING * (1.0 - C_SPACING * std::fabs(lp.lam)) * lp.lam / LAMBDA_N;
    if (std::fabs(lp.phi) < 1e-12) {
        xy.x = xn * frac;
        xy.y = 0.0;
    } else {
        const double dy = yn - y0;
        const double rho = (xn * xn + dy * dy) / (2.0 * dy);
        const double dn = aasin(P->ctx, xn / rho);
        const double delta = dn * frac;
        xy.x = rho * std::sin(delta);
        xy.y = y0 + rho * (1.0 - std::cos(delta));
    }
    return xy;
}

static PJ_LP edpp_s_inverse(PJ_XY xy, PJ *P) {
    PJ_LP lp = {0.0, 0.0};
    double y0, yn, xn;

    edpp_params(0.0, y0, yn, xn);
    double phi = 0.0;
    if (std::fabs(xy.y) < 1e-15 && std::fabs(xy.x) <= xn + 1e-9) {
        phi = 0.0;
    } else {
        double lo = -M_HALFPI;
        double hi = M_HALFPI;
        double flo = edpp_residual(lo, xy.x, xy.y);
        const double fhi = edpp_residual(hi, xy.x, xy.y);
        if (std::fabs(flo) < 1e-12) {
            phi = lo;
        } else if (std::fabs(fhi) < 1e-12) {
            phi = hi;
        } else if ((flo > 0.0 && fhi > 0.0) || (flo < 0.0 && fhi < 0.0)) {
            proj_errno_set(P, PROJ_ERR_COORD_TRANSFM_OUTSIDE_PROJECTION_DOMAIN);
            return {HUGE_VAL, HUGE_VAL};
        } else {
            for (int i = 0; i < MAX_BISECT; ++i) {
                const double mid = 0.5 * (lo + hi);
                const double fm = edpp_residual(mid, xy.x, xy.y);
                if ((fm > 0.0) == (flo > 0.0)) {
                    lo = mid;
                    flo = fm;
                } else {
                    hi = mid;
                }
                if (hi - lo < INV_TOL)
                    break;
            }
            phi = 0.5 * (lo + hi);
        }
    }

    edpp_params(phi, y0, yn, xn);
    double frac = 0.0;
    if (std::fabs(phi) < 1e-12) {
        frac = xy.x / xn;
    } else {
        const double dy = yn - y0;
        const double rho = (xn * xn + dy * dy) / (2.0 * dy);
        const double dn = aasin(P->ctx, xn / rho);
        const double delta =
            std::atan2(xy.x / rho, (rho - (xy.y - y0)) / rho);
        frac = delta / dn;
    }

    if (std::fabs(frac) > 1.0 + 1e-7) {
        proj_errno_set(P, PROJ_ERR_COORD_TRANSFM_OUTSIDE_PROJECTION_DOMAIN);
        return {HUGE_VAL, HUGE_VAL};
    }

    const double r = std::max(-1.0, std::min(1.0, frac));
    const double disc = std::max(0.0, 1.21 - 0.4 * std::fabs(r));
    const double s = std::copysign((1.1 - std::sqrt(disc)) / 0.2, r);
    lp.lam = s * M_PI;
    lp.phi = phi;
    return lp;
}

PJ *PJ_PROJECTION(edpp) {
    P->es = 0.0;
    P->fwd = edpp_s_forward;
    P->inv = edpp_s_inverse;
    return P;
}
