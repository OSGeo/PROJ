.. _edpp:

********************************************************************************
Equal-Difference Parallel Polyconical
********************************************************************************

.. versionadded:: 9.10.0

+---------------------+----------------------------------------------------------+
| **Classification**  | Polyconic                                                |
+---------------------+----------------------------------------------------------+
| **Available forms** | Forward and inverse, spherical                           |
+---------------------+----------------------------------------------------------+
| **Defined area**    | Global                                                   |
+---------------------+----------------------------------------------------------+
| **Alias**           | edpp                                                     |
+---------------------+----------------------------------------------------------+
| **Domain**          | 2D                                                       |
+---------------------+----------------------------------------------------------+
| **Input type**      | Geodetic coordinates                                     |
+---------------------+----------------------------------------------------------+
| **Output type**     | Projected coordinates                                    |
+---------------------+----------------------------------------------------------+

.. figure:: ./images/edpp.png
   :width: 500 px
   :align: center
   :alt:   Equal-Difference Parallel Polyconical

   proj-string: ``+proj=edpp``

Description
################################################################################

The Equal-Difference Parallel Polyconical projection (``+proj=edpp``)
implements Hao Xiaoguang & Xue Huaiping's *generalized equip-difference
parallel polyconical projection* (广义等差分纬线多圆锥投影). It is a spherical
compromise polyconic based on the 1963 China Cartographic Publishing House
latitudinally equal-differential polyconic design, later generalized by Hao
for the Series World Maps (系列世界地图), including vertical (oblique) world
map editions.

In normal aspect, parallels are circular arcs passing through the central
meridian point :math:`(0, y_0(\varphi))` and the outer meridian
:math:`(\pm x_n(\varphi), y_n(\varphi))`, with meridian spacing along each
parallel following a quadratic equal-difference law. Combined with
:ref:`ob_tran` and a 90° plane rotation (``+axis=seu`` or :ref:`affine`), it
places the North and South Poles inside the low-distortion central zone while
moving the map cut into the oceans near 15°N (Southern Hemisphere edition) or
60°S (Northern Hemisphere edition).

Usage
################################################################################

Normal aspect (East and West Hemisphere editions)::

    +proj=edpp +lon_0=150
    +proj=edpp +lon_0=0

Vertical world map editions via :ref:`ob_tran`::

    # Southern Hemisphere vertical edition (center 75°E, 15°S; cut through 15°N)
    +proj=ob_tran +o_proj=edpp +o_lat_p=0 +o_lon_p=105 +lon_0=165 +R=6371000 +axis=seu

    # Northern Hemisphere vertical edition (center 30°W, 60°N; cut through 60°S)
    +proj=ob_tran +o_proj=edpp +o_lat_p=0 +o_lon_p=30 +lon_0=60 +R=6371000 +axis=seu

.. figure:: ./images/edpp_vertical.png
   :width: 350 px
   :align: center
   :alt:   Equal-Difference Parallel Polyconical vertical world map

   Southern Hemisphere vertical edition:
   ``+proj=ob_tran +o_proj=edpp +o_lat_p=0 +o_lon_p=105 +lon_0=165 +axis=seu``
   (rendered via the equivalent :ref:`affine` 90° plane rotation).

Parameters
################################################################################

.. note:: All parameters are optional.

.. include:: ../options/lon_0.rst

.. include:: ../options/x_0.rst

.. include:: ../options/y_0.rst

.. include:: ../options/R.rst

Mathematical definition
################################################################################

For spherical coordinates :math:`(\lambda, \varphi)` in radians relative to
``lon_0``, with :math:`b = 1.1`, :math:`\lambda_n = \pi`, and
:math:`C = 1 / (11\pi) \approx 0.028937262380344605`.

The parallel-arc parameters use the fifth-degree polynomial approximation
published in Appendix 1 of Hao (2011), which fits the 1963 design table
documented in Wu (1980):

.. math::

    y_0(\varphi) &= 0.9953510305742277\,\varphi + 0.014761224628025876\,\varphi^3 \\
    y_n(\varphi) &= 1.501487749065408\,\varphi - 0.23845050808110835\,\varphi^3 + 0.03725714354686819\,\varphi^5 \\
    x_n(\varphi) &= \sqrt{6.5736602244998785 - 1.625\,y_n(\varphi)^2} + 0.025898131504747363

For :math:`\varphi = 0`:

.. math::

    x = x_n(0)\,b\,(1 - C|\lambda|)\frac{\lambda}{\pi}, \qquad y = 0

For :math:`\varphi \neq 0`:

.. math::

    \rho &= \frac{x_n^2 + (y_n - y_0)^2}{2(y_n - y_0)}, \qquad
    \delta_n = \arcsin\!\left(\frac{x_n}{\rho}\right) \\
    \delta &= \delta_n\,b\,(1 - C|\lambda|)\frac{\lambda}{\pi} \\
    x &= \rho \sin\delta, \qquad
    y = y_0 + \rho(1 - \cos\delta)

The inverse transformation solves for :math:`\varphi` via 1D bisection on the
parallel arc residual and then recovers :math:`\lambda` in closed form from the
quadratic relation in :math:`|\lambda|`.

References
################################################################################

- Hao, X., & Xue, H. (2001). *Generalized Equip-Difference Parallel Polyconical
  Projection Method for the Global Map*. Proceedings of the 20th International
  Cartographic Conference (ICC 2001), Beijing.
  https://icaci.org/files/documents/ICC_proceedings/ICC2001/icc2001/file/f08034.pdf
- Hao, X. (2011). *Crossing Four Hundred Years of Longitude and Latitude:
  Collected Papers on the Series World Maps*
  (《经纬跨越四百年——系列世界地图文集》). Surveying and Mapping Press
  (测绘出版社), Beijing, Appendix 1 (source of the polynomial coefficients
  implemented here).
- Wu, Z. (吴忠性) (1980). *Map Projections* (《地图投影》). Surveying and
  Mapping Publishing House (测绘出版社), Beijing, pp. 129–138 (original 1963
  China Cartographic Publishing House design table).
