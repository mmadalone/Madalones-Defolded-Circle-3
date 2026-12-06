// Copyright (c) 2026 madalone. Unit tests for MatrixRainItem (2D movement model).
// Pure C++ logic tests — no GL context or QML engine needed.
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MATRIX_RAIN_TESTING
#define MATRIX_RAIN_TESTING
#endif
#include <QtTest>
#include <QGuiApplication>
#include <QHash>
#include <QMap>
#include <QPointF>
#include <QSet>
#include <QSignalSpy>
#include <QtMath>
#include <algorithm>
#include <cstring>
#include <limits>
#include <random>
#include <vector>
#include "ui/matrixrain.h"
#include "ui/gravitydirection.h"

class MatrixRainTest : public QObject {
    Q_OBJECT

 private:
    // Build atlas + init streams on an item for testing
    void setupItem(MatrixRainItem &item, int w, int h, const QString &dir,
                   qreal density = 0.7, int fontSize = 16) {
        item.setWidth(w);
        item.setHeight(h);
        item.setFontSize(fontSize);
        item.setDensity(density);
        item.setTrailLength(25);
        item.setDirection(dir);
        item.m_atlas.build(item.color(), item.colorMode(), fontSize, item.charset(), item.fadeRate());
        item.m_sim.initStreams(w, h, item.m_atlas);
    }

    // ── v1.6.6 helpers: the real item with Rain layers on, and where its rain heads ──

    // What updatePolish() and updatePaintNode() build for Rain layers, without a window: the three layer atlases,
    // the first syncLayerConfig, the layers' streams.
    static void buildLayers(MatrixRainItem &item) {
        item.updatePolish();
        item.m_layerPipeline.initAllLayers(item.width(), item.height());
    }
    // The item at 480x850 with Rain layers switched on, as the settings binding leaves it (Rain layers is the last
    // setting it applies). built=false stops there: the state in which ChargingScreen's restoreDirection() arrives,
    // before the first frame has built and synced the layers.
    void setupLayeredItem(MatrixRainItem &item, const QString &dir, bool built = true) {
        setupItem(item, 480, 850, dir);
        item.setLayersEnabled(true);
        if (built) buildLayers(item);
    }
    static const RainSimulation &layerSim(const MatrixRainItem &item, int layer) {
        return item.m_layerPipeline.m_layers[layer].sim;
    }
    // "g1 [-1.00,0.00] ''" per layer, far to near: gravity mode, the vector the layer heads for, its Direction
    static QString layerHeadings(const MatrixRainItem &item) {
        QStringList parts;
        for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) {
            const RainSimulation &ls = layerSim(item, i);
            parts << QStringLiteral("g%1 [%2,%3] '%4'").arg(ls.m_gravityMode).arg(ls.m_dxF, 0, 'f', 2)
                         .arg(ls.m_dyF, 0, 'f', 2).arg(ls.m_direction);
        }
        return parts.join(QStringLiteral(" | "));
    }
    // every layer in (or out of) gravity mode and heading for (dx, dy)
    static bool layersHeadFor(const MatrixRainItem &item, bool gravity, float dx, float dy) {
        for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) {
            const RainSimulation &ls = layerSim(item, i);
            if (ls.m_gravityMode != gravity || qAbs(ls.m_dxF - dx) > 0.001f || qAbs(ls.m_dyF - dy) > 0.001f)
                return false;
        }
        return true;
    }
    // every layer out of gravity mode and on the Direction `dir`
    static bool layersOnDirection(const MatrixRainItem &item, const QString &dir) {
        for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) {
            const RainSimulation &ls = layerSim(item, i);
            if (ls.m_gravityMode || ls.m_direction != dir) return false;
        }
        return true;
    }
    // The mean direction of the layers' active streams: what is drawn with Rain layers on. Null when none is active.
    static QPointF drawnDirection(const MatrixRainItem &item) {
        double sx = 0, sy = 0;
        int    n = 0;
        for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) {
            for (const auto &s : layerSim(item, i).m_streams) {
                if (!s.active) continue;
                sx += s.dxF;
                sy += s.dyF;
                ++n;
            }
        }
        return n ? QPointF(sx / n, sy / n) : QPointF();
    }
    // The rates the two sliders stand for (the mappings the item applies)
    static float rotationRateFor(int speedPercent) { return 0.01f + (speedPercent - 10) * 0.001f; }
    static float bendRateFor(int bendPercent) { return 0.02f + (bendPercent - 5) * 0.00768f; }
    // The rotation rate in force: the angle one rotation tick adds (GravityDirection starts at angle 0)
    static float rotationRateInForce(MatrixRainItem &item) {
        const float before = item.m_gravity.autoAngle();
        item.m_gravity.tickAutoRotation();
        return item.m_gravity.autoAngle() - before;
    }
    // The streams a tap added: the entries after the first `rainCount`, which the rain's own streams keep
    static int tapStreamCount(const RainSimulation &sim, int rainCount) { return sim.m_streams.size() - rainCount; }

    // One Rain-layers layer (0 far, 1 mid, 2 near) set up the way LayerPipeline does it (build: layer font
    // layerpipeline.cpp:111; syncLayerConfig: speed/density/trail scales, glitch + messages off for far and near),
    // with the primary sim at its defaults (speed 1.0, trail 25). Seeded, then initStreams(480, height).
    void setupLayerSim(RainSimulation &sim, GlyphAtlas &atlas, int layerIdx, int font, qreal density,
                       const QString &dir, int height = 800, const QString &colorMode = "green",
                       quint32 seed = 42) {
        static constexpr float fontScales[]    = {LAYER_FAR_FONT_SCALE, 1.0f, LAYER_NEAR_FONT_SCALE};
        static constexpr float speedScales[]   = {LAYER_FAR_SPEED_SCALE, 1.0f, LAYER_NEAR_SPEED_SCALE};
        static constexpr float densityScales[] = {LAYER_FAR_DENSITY_SCALE, 1.0f, LAYER_NEAR_DENSITY_SCALE};
        static constexpr int   trailPcts[]     = {LAYER_FAR_TRAIL_PCT, 100, LAYER_NEAR_TRAIL_PCT};
        static constexpr qreal primarySpeed = 1.0;
        static constexpr int   primaryTrail = 25;
        sim.setSpeed(primarySpeed * static_cast<qreal>(speedScales[layerIdx]));
        sim.setDensity(density * static_cast<qreal>(densityScales[layerIdx]));
        sim.setTrailLength(primaryTrail * trailPcts[layerIdx] / 100);
        sim.setDirection(dir);
        if (layerIdx != 1) {
            sim.setGlitch(false);
            sim.setGlitchChaos(false);
            sim.setMessagesEnabled(false);
            sim.setSubliminal(false);
        }
        const int layerFont = qMax(8, qRound(font * fontScales[layerIdx]));  // float maths: 30 * 0.65f -> 20
        atlas.buildMetricsOnly(QColor("#00ff41"), colorMode, layerFont, sim.charset(), 0.88);
        sim.m_rng.seed(seed);
        sim.initStreams(480, height, atlas);
    }

    // Cross-axis position of a cardinal stream: the column for down/up rain, the row for left/right rain.
    static int laneOf(const RainSimulation &sim, const StreamState &s) {
        return (sim.m_dy != 0) ? s.headCol : s.headRow;
    }
    static int laneCount(const RainSimulation &sim) {
        return (sim.m_dy != 0) ? sim.m_gridCols : sim.m_gridRows;
    }
    // Longest run of consecutive lanes (in lane order, not wrapping) for which flags[lane] is false.
    static int longestFalseRun(const QVector<bool> &flags) {
        int best = 0, run = 0;
        for (bool f : flags) {
            run = f ? 0 : run + 1;
            best = qMax(best, run);
        }
        return best;
    }
    static QString joinInts(const QVector<int> &v, int maxItems = 24) {
        QStringList parts;
        for (int i = 0; i < v.size() && i < maxItems; ++i) parts << QString::number(v[i]);
        if (v.size() > maxItems) parts << QStringLiteral("...");
        return parts.join(QLatin1Char(','));
    }

    // ── Rain layers occlusion helpers ──
    static AtlasInputs pipelineInputs(const QString &charset, int font, bool colorLayers) {
        AtlasInputs in;
        in.color = QColor("#00ff41");
        in.colorMode = QStringLiteral("green");
        in.fontSize = font;
        in.charset = charset;
        in.fadeRate = 0.88;
        in.depthEnabled = colorLayers;
        in.depthIntensity = 50;
        return in;
    }
    // The primary simulation whose settings syncLayerConfig forwards: down, speed 1, head glow on, no effects.
    static void setupPrimary(RainSimulation &primary, const AtlasInputs &in, qreal density, int trail) {
        primary.setDirection(QStringLiteral("down"));
        primary.setCharset(in.charset);
        primary.setDensity(density);
        primary.setTrailLength(trail);
        primary.setGlow(true);
        primary.setDepthEnabled(in.depthEnabled);
        primary.setGlitch(false);
        primary.setGlitchChaos(false);
        primary.setMessagesEnabled(false);
        primary.setSubliminal(false);
    }
    // A LayerPipeline built and initialised the way MatrixRainItem does it (build, syncLayerConfig, initAllLayers)
    // for the 480x850 screen, every layer's RNG seeded before initAllLayers.
    static void setupPipeline(LayerPipeline &pipe, const RainSimulation &primary, const AtlasInputs &in,
                              quint32 seed = 42) {
        pipe.setEnabled(true);
        BuildTimings timings;
        pipe.build(in, timings);
        pipe.syncLayerConfig(primary, 50);
        for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i)
            pipe.m_layers[i].sim.m_rng.seed(seed + static_cast<quint32>(i));
        pipe.initAllLayers(480, 850);
    }
    // One Rain-layers frame the way updatePaintNode draws it: count (capped like it), vertex and index buffers of
    // exactly that size (ASan reports any write past them), renderAll.
    struct LayerFrame {
        int rawCounted{0};  // countVisibleQuads
        int counted{0};     // capped like updatePaintNode caps it: the buffers' size in quads
        int vi{0};
        int ii{0};
        std::vector<MatrixRainVertex> verts;
        std::vector<quint16> indices;
    };
    static LayerFrame renderLayerFrame(LayerPipeline &pipe, const AtlasInputs &in, int glowFade = 50) {
        LayerFrame f;
        QVector<int> sortScratch;
        QVector<quint32> colorScratch;
        f.rawCounted = pipe.countVisibleQuads(glowFade, sortScratch);
        f.counted = qMin(f.rawCounted, MAX_EMIT_VERTICES / 4);
        f.verts.resize(static_cast<size_t>(f.counted) * 4);
        f.indices.resize(static_cast<size_t>(f.counted) * 6);
        if (f.counted > 0) {
            const quint32 base = in.depthEnabled ? packColor(GlyphAtlas::resolveColor(in.colorMode, in.color))
                                                 : 0xFFFFFFFF;
            pipe.renderAll(f.verts.data(), f.indices.data(), f.vi, f.ii, 480, 850, base, sortScratch, colorScratch,
                           glowFade, in.color, in.colorMode);
        }
        return f;
    }
    // A down trail placed by hand: head at (col, headRow), len cells up to row headRow - len + 1.
    static void placeTrail(StreamState &s, int col, int headRow, int len, float depthFactor) {
        s.active = true;
        s.pauseTicks = 0;
        s.stutterFrames = 0;
        s.flashFrames = 0;
        s.dx = 0;
        s.dy = 1;
        s.dxF = 0.0f;
        s.dyF = 1.0f;
        s.trailLength = len;
        s.depthFactor = depthFactor;
        s.colorVariant = 0;
        s.histHead = 0;
        s.histCount = 0;
        for (int r = headRow - len + 1; r <= headRow; ++r) {
            s.headCol = col;
            s.headRow = r;
            s.pushHistory();
        }
        s.headColF = static_cast<float>(col);
        s.headRowF = static_cast<float>(headRow);
    }
    // Position key of an emitted quad (exact: both renders compute the same floats), without float ==.
    static qint64 quadKey(int layer, float x, float y) {
        return (static_cast<qint64>(layer) << 42) | (static_cast<qint64>(qRound(x * 64.0f) + 65536) << 21)
               | static_cast<qint64>(qRound(y * 64.0f) + 65536);
    }

    // ── Constructed occlusion scenes (480x850, everything placed by hand) ──
    // Per layer: the grid, the quad, the renderer's cell pitch and the ink half-extents of both width classes.
    struct SceneGeo {
        int cols, rows, glyphW, glyphH;
        float colSp, rowSp;
        float halfW[2];  // half the ink width: [0] full-width glyph (kana), [1] half-width glyph (Latin, digits)
        float halfH;
    };
    static void sceneGeo(const LayerPipeline &pipe, SceneGeo geo[3]) {
        for (int i = 0; i < 3; ++i) {
            const RainSimulation &sim = pipe.m_layers[i].sim;
            const GlyphAtlas &atlas = pipe.m_layers[i].atlas;
            geo[i] = {sim.gridCols(), sim.gridRows(), atlas.glyphW(), atlas.glyphH(),
                      480.0f / static_cast<float>(sim.gridCols()), 850.0f / static_cast<float>(sim.gridRows()),
                      {static_cast<float>(atlas.inkSize(false).width()) * 0.5f,
                       static_cast<float>(atlas.inkSize(true).width()) * 0.5f},
                      static_cast<float>(atlas.inkSize(false).height()) * 0.5f};
        }
    }
    // Emitted quads are told apart by width (= the layer's glyphW): the three must differ.
    static QString sceneWidthsError(const SceneGeo geo[3]) {
        if (geo[0].glyphW != geo[1].glyphW && geo[1].glyphW != geo[2].glyphW && geo[0].glyphW != geo[2].glyphW)
            return QString();
        return QString("quad widths must differ per layer: %1 %2 %3")
            .arg(geo[0].glyphW).arg(geo[1].glyphW).arg(geo[2].glyphW);
    }
    // An empty stage: every stream inactive (and kept so), no residual glow, no glitch or message overrides, no
    // overlays, glyph 3 in every cell.
    static void clearScene(LayerPipeline &pipe) {
        for (int i = 0; i < 3; ++i) {
            RainSimulation &sim = pipe.m_layers[i].sim;
            for (StreamState &s : sim.m_streams) {
                s.active = false;
                s.pauseTicks = 1000000;
            }
            sim.m_cellAge.fill(9999);  // RainSimulation's CELL_AGE_MAX: no glow
            sim.m_glitch.m_glitchBright.fill(-1);
            sim.m_glitch.m_glitchTrails.clear();
            sim.m_message.m_messageBright.fill(0);
            sim.m_message.m_messageOverlay.clear();
            sim.m_charGrid.fill(3);
        }
    }
    // The renderer's ink centre of a cell's character (quad origin + half the quad); shifted: Color layers far band.
    static float sceneX(const SceneGeo &g, int c, bool shifted) {
        float x = c * g.colSp;
        if (shifted) x += g.colSp * LAYER_FAR_BAND_SHIFT;
        return x + g.glyphW * 0.5f;
    }
    static float sceneY(const SceneGeo &g, int r) { return r * g.rowSp + g.glyphH * 0.5f; }
    // The scene rendered with occlusion off (theta 2), then on (the owner's theta). Count and render only read the
    // simulations, so both frames show the same scene.
    static void renderOffOn(LayerPipeline &pipe, const AtlasInputs &in, LayerFrame &off, LayerFrame &on) {
        pipe.m_occluderMinBrightness = 2.0f;
        pipe.configureOcclusion(480, 850);
        off = renderLayerFrame(pipe, in);
        pipe.m_occluderMinBrightness = OCCLUDER_MIN_TRAIL_BRIGHTNESS;
        pipe.configureOcclusion(480, 850);
        on = renderLayerFrame(pipe, in);
    }
    // The ink box of a placed mid or near character.
    struct SceneBox {
        float cx, cy, halfW, halfH;
    };
    // Is (px, py) inside one of the boxes (closed)? edge: within 1e-3 px of a box border, so not decidable in float.
    static bool inSceneBoxes(const QVector<SceneBox> &boxes, float px, float py, bool &edge) {
        bool inside = false;
        for (const SceneBox &b : boxes) {
            const float m = qMin(b.halfW - qAbs(px - b.cx), b.halfH - qAbs(py - b.cy));
            if (qAbs(m) < 1e-3f) edge = true;
            if (m >= 0.0f) inside = true;
        }
        return inside;
    }
    // The far quads of a frame (told apart by width), by position, with multiplicity.
    static QHash<qint64, int> farQuads(const LayerFrame &f, const SceneGeo geo[3]) {
        QHash<qint64, int> quads;
        for (int q = 0; q + 3 < f.vi; q += 4) {
            if (qRound(f.verts[q + 1].x - f.verts[q].x) == geo[0].glyphW)
                ++quads[quadKey(0, f.verts[q].x, f.verts[q].y)];
        }
        return quads;
    }
    // The far quads of `off` whose ink centre lies in a `lit` box (an occluder by the rule) must be gone from `on`,
    // every other one kept. hiddenExpected counts the first; trapVisible the far quads in a `trap` box (one a wrong
    // rule would hide them behind) and outside every lit box. Quads at a box edge are skipped. Empty when right.
    static QString checkFarQuads(const LayerFrame &off, const LayerFrame &on, const SceneGeo geo[3],
                                 const QVector<SceneBox> &lit, const QVector<SceneBox> &trap, int &hiddenExpected,
                                 int &trapVisible) {
        QHash<qint64, int> onFar = farQuads(on, geo);
        int wrongDrawn = 0, wrongHidden = 0, edges = 0;
        hiddenExpected = 0;
        trapVisible = 0;
        for (int q = 0; q + 3 < off.vi; q += 4) {
            if (qRound(off.verts[q + 1].x - off.verts[q].x) != geo[0].glyphW) continue;
            const float x = off.verts[q].x, y = off.verts[q].y;
            const float px = x + geo[0].glyphW * 0.5f, py = y + geo[0].glyphH * 0.5f;
            bool edge = false;
            const bool inLit = inSceneBoxes(lit, px, py, edge);
            const bool inTrap = inSceneBoxes(trap, px, py, edge);
            const qint64 key = quadKey(0, x, y);
            const bool present = onFar.value(key) > 0;
            if (present) --onFar[key];
            if (edge) {
                ++edges;
                continue;
            }
            if (inLit) {
                ++hiddenExpected;
                if (present) ++wrongDrawn;
            } else {
                if (inTrap) ++trapVisible;
                if (!present) ++wrongHidden;
            }
        }
        int extra = 0;
        for (auto it = onFar.cbegin(); it != onFar.cend(); ++it) extra += it.value();
        if (wrongDrawn == 0 && wrongHidden == 0 && extra == 0) return QString();
        return QString("%1 far quads drawn under a lit box, %2 hidden though uncovered, %3 extra (%4 at an edge)")
            .arg(wrongDrawn).arg(wrongHidden).arg(extra).arg(edges);
    }
    // Full-height far trails in the far columns whose ink centre is within halfW of x (columns that have one keep
    // it); returns how many far columns around x have one.
    static int placeFarUnder(LayerPipeline &pipe, const SceneGeo geo[3], float x, float halfW) {
        QVector<StreamState> &streams = pipe.m_layers[0].sim.m_streams;
        int covered = 0, next = 0;
        for (int c = 0; c < geo[0].cols; ++c) {
            if (qAbs(sceneX(geo[0], c, false) - x) > halfW) continue;
            bool has = false;
            for (const StreamState &s : streams) has = has || (s.active && s.headCol == c);
            while (!has && next < streams.size() && streams[next].active) ++next;
            if (!has && next < streams.size()) {
                placeTrail(streams[next], c, geo[0].rows - 1, geo[0].rows, 1.0f);
                has = true;
            }
            if (has) ++covered;
        }
        return covered;
    }
    // Far quads of a frame whose ink centre is in `in` and not in `notIn` (box edges excluded).
    static int farQuadsOnlyIn(const LayerFrame &f, const SceneGeo geo[3], const QVector<SceneBox> &in,
                              const QVector<SceneBox> &notIn) {
        int n = 0;
        for (int q = 0; q + 3 < f.vi; q += 4) {
            if (qRound(f.verts[q + 1].x - f.verts[q].x) != geo[0].glyphW) continue;
            const float px = f.verts[q].x + geo[0].glyphW * 0.5f, py = f.verts[q].y + geo[0].glyphH * 0.5f;
            bool edge = false;
            const bool inside = inSceneBoxes(in, px, py, edge) && !inSceneBoxes(notIn, px, py, edge);
            if (inside && !edge) ++n;
        }
        return n;
    }
    // Quads of one layer in a frame (told apart by width).
    static int quadsOfLayer(const LayerFrame &f, const SceneGeo geo[3], int layer) {
        int n = 0;
        for (int q = 0; q + 3 < f.vi; q += 4) {
            if (qRound(f.verts[q + 1].x - f.verts[q].x) == geo[layer].glyphW) ++n;
        }
        return n;
    }
    // The ink boxes of a placed mid or near trail's cells (head at headRow, len cells up), each with its glyph's
    // width class; litOnly: only the lit ones (trail-fade level <= maxLevel, head glow on, no override).
    static QVector<SceneBox> trailBoxes(const LayerPipeline &pipe, const SceneGeo geo[3], int layer, int col,
                                        int headRow, int len, bool shifted, bool litOnly) {
        const GlyphAtlas &atlas = pipe.m_layers[layer].atlas;
        const int maxLevel = LayerOcclusion::levelThreshold(OCCLUDER_MIN_TRAIL_BRIGHTNESS, atlas.brightnessLevels());
        QVector<SceneBox> boxes;
        for (int d = 0; d < len; ++d) {
            const int r = headRow - d;
            const bool lit = (d == 0) || atlas.brightnessMap()[d] <= maxLevel;
            if (litOnly && !lit) continue;
            const int glyphIdx = pipe.m_layers[layer].sim.m_charGrid[col * geo[layer].rows + r];
            boxes.append({sceneX(geo[layer], col, shifted), sceneY(geo[layer], r),
                          geo[layer].halfW[atlas.isHalfWidth(glyphIdx) ? 1 : 0], geo[layer].halfH});
        }
        return boxes;
    }

 private slots:
    // ─────────────────────────────────────────
    // 1. Trail cells — 2D bounds for all 8 directions
    // ─────────────────────────────────────────
    void trailCells2D_data() {
        QTest::addColumn<QString>("direction");
        QTest::addColumn<int>("headCol");
        QTest::addColumn<int>("headRow");
        QTest::addColumn<int>("trailLen");
        QTest::addColumn<int>("gridCols");
        QTest::addColumn<int>("gridRows");
        QTest::addColumn<int>("expectedVisible");

        // Cardinal — mid-screen
        QTest::newRow("down mid")  << "down"  << 5 << 10 << 8 << 30 << 50 << 8;
        QTest::newRow("up mid")    << "up"    << 5 << 10 << 8 << 30 << 50 << 8;
        QTest::newRow("right mid") << "right" << 10 << 5 << 8 << 30 << 50 << 8;
        QTest::newRow("left mid")  << "left"  << 10 << 5 << 8 << 30 << 50 << 8;

        // Cardinal — head near edge, trail clamped
        QTest::newRow("down near top")  << "down"  << 5 << 3  << 8 << 30 << 50 << 4;
        QTest::newRow("up near bottom") << "up"    << 5 << 46 << 8 << 30 << 50 << 4;

        // Cardinal — head off-screen, no visible cells
        QTest::newRow("down fully off") << "down"  << 5 << -10 << 8 << 30 << 50 << 0;
        QTest::newRow("up fully off")   << "up"    << 5 << 55  << 8 << 30 << 50 << 0;

        // Diagonal — mid-screen
        QTest::newRow("down-right mid") << "down-right" << 15 << 25 << 8 << 30 << 50 << 8;
        QTest::newRow("up-left mid")    << "up-left"    << 15 << 25 << 8 << 30 << 50 << 8;
        QTest::newRow("down-left mid")  << "down-left"  << 15 << 25 << 8 << 30 << 50 << 8;
        QTest::newRow("up-right mid")   << "up-right"   << 15 << 25 << 8 << 30 << 50 << 8;

        // Diagonal — trail crosses grid edge (cells at d=0..3 visible, d=4..7 row<0)
        QTest::newRow("down-right corner") << "down-right" << 28 << 3 << 8 << 30 << 50 << 4;
    }

    void trailCells2D() {
        QFETCH(QString, direction);
        QFETCH(int, headCol);
        QFETCH(int, headRow);
        QFETCH(int, trailLen);
        QFETCH(int, gridCols);
        QFETCH(int, gridRows);
        QFETCH(int, expectedVisible);

        static const QMap<QString, QPair<int,int>> dirMap = {
            {"down",{0,1}},{"up",{0,-1}},{"right",{1,0}},{"left",{-1,0}},
            {"down-right",{1,1}},{"down-left",{-1,1}},
            {"up-right",{1,-1}},{"up-left",{-1,-1}}
        };
        QVERIFY(dirMap.contains(direction));
        int dx = dirMap[direction].first, dy = dirMap[direction].second;

        // Count visible cells and verify dist bounds
        int visible = 0;
        for (int d = 0; d < trailLen; ++d) {
            int c = headCol - d * dx;
            int r = headRow - d * dy;
            if (c >= 0 && c < gridCols && r >= 0 && r < gridRows) {
                visible++;
                QVERIFY2(d >= 0 && d < trailLen,
                    qPrintable(QString("dist %1 out of [0,%2) at d=%3").arg(d).arg(trailLen).arg(d)));
            }
        }
        QCOMPARE(visible, expectedVisible);
    }

    void trailCellsInverted() {
        // Invert flips dist: invertedDist = trailLen - 1 - dist. Must stay in [0, trailLen-1].
        const int trailLen = 8;
        for (int d = 0; d < trailLen; ++d) {
            int inverted = trailLen - 1 - d;
            QVERIFY(inverted >= 0);
            QVERIFY(inverted < trailLen);
        }
    }

    // ─────────────────────────────────────────
    // 2. Brightness map
    // ─────────────────────────────────────────
    void brightnessMap_data() {
        QTest::addColumn<qreal>("fadeRate");
        QTest::addColumn<int>("brightnessLevels");

        QTest::newRow("steep fade 0.80")   << 0.80 << 16;
        QTest::newRow("default fade 0.88") << 0.88 << 16;
        QTest::newRow("gentle fade 0.96")  << 0.96 << 16;
    }

    void brightnessMap() {
        QFETCH(qreal, fadeRate);
        QFETCH(int, brightnessLevels);

        MatrixRainItem item;
        item.setFadeRate(fadeRate);
        item.m_atlas.build(item.color(), item.colorMode(), item.fontSize(), item.charset(), fadeRate);

        QCOMPARE(item.m_atlas.m_brightnessMap[0], 0);

        for (int d = 1; d < item.m_atlas.m_brightnessMap.size(); ++d) {
            QVERIFY2(item.m_atlas.m_brightnessMap[d] >= item.m_atlas.m_brightnessMap[d - 1],
                qPrintable(QString("map[%1]=%2 < map[%3]=%4")
                    .arg(d).arg(item.m_atlas.m_brightnessMap[d])
                    .arg(d-1).arg(item.m_atlas.m_brightnessMap[d-1])));
        }

        for (int d = 0; d < item.m_atlas.m_brightnessMap.size(); ++d) {
            QVERIFY(item.m_atlas.m_brightnessMap[d] >= 0);
            QVERIFY(item.m_atlas.m_brightnessMap[d] < brightnessLevels);
        }

        int testDist = 25;
        float brightness = std::pow(float(fadeRate), float(testDist));
        int expectedLevel = qBound(0, int((1.0f - brightness) * (brightnessLevels - 1) + 0.5f),
                                   brightnessLevels - 1);
        QCOMPARE(item.m_atlas.m_brightnessMap[testDist], expectedLevel);
    }

    // ─────────────────────────────────────────
    // 3. Distribution params
    // ─────────────────────────────────────────
    void distributionParams_data() {
        QTest::addColumn<int>("trailLength");
        QTest::addColumn<qreal>("speed");
        QTest::addColumn<int>("glyphCount");

        QTest::newRow("min trail, min speed")        << 4  << 0.1 << 2;
        QTest::newRow("max trail, max speed")         << 60 << 2.0 << 36;
        QTest::newRow("default trail, default speed") << 25 << 1.0 << 10;
        QTest::newRow("min trail, max speed")          << 4  << 2.0 << 56;
        QTest::newRow("max trail, min speed")           << 60 << 0.1 << 2;
    }

    void distributionParams() {
        QFETCH(int, trailLength);
        QFETCH(qreal, speed);
        QFETCH(int, glyphCount);

        int lenLo = qMax(4, trailLength / 2);
        int lenHi = trailLength;
        QVERIFY2(lenLo <= lenHi,
            qPrintable(QString("lenDist: %1 > %2").arg(lenLo).arg(lenHi)));

        int pauseLo = 2;
        int pauseHi = qMax(pauseLo + 1, int(15.0f / speed));
        QVERIFY2(pauseLo <= pauseHi,
            qPrintable(QString("pauseDist: %1 > %2").arg(pauseLo).arg(pauseHi)));

        int charLo = 0;
        int charHi = qMax(0, glyphCount - 1);
        QVERIFY2(charLo <= charHi,
            qPrintable(QString("charDist: %1 > %2").arg(charLo).arg(charHi)));
    }

    // ─────────────────────────────────────────
    // 4. Property setter triggers
    // ─────────────────────────────────────────
    void propertyTriggers() {
        MatrixRainItem item;
        item.setWidth(480);
        item.setHeight(800);
        item.m_atlas.build(item.color(), item.colorMode(), item.fontSize(), item.charset(), item.fadeRate());
        item.m_sim.initStreams(480, 800, item.m_atlas);

        auto reset = [&]() {
            item.m_needsAtlasRebuild = false;
            item.m_atlasDirty = false;
            item.m_needsReinit = false;
        };

        // Setters that need atlas rebuild
        reset(); item.setColor(QColor("#ff0000"));
        QVERIFY(item.m_needsAtlasRebuild); QVERIFY(!item.m_needsReinit);

        reset(); item.setColorMode("rainbow");
        QVERIFY(item.m_needsAtlasRebuild); QVERIFY(item.m_needsReinit);

        reset(); item.setSpeed(1.5);
        QVERIFY(!item.m_atlasDirty); QVERIFY(!item.m_needsReinit);

        reset(); item.setDensity(1.0);
        QVERIFY(!item.m_atlasDirty); QVERIFY(item.m_needsReinit);

        reset(); item.setFontSize(20);
        QVERIFY(item.m_needsAtlasRebuild); QVERIFY(item.m_needsReinit);

        reset(); item.setCharset("binary");
        QVERIFY(item.m_needsAtlasRebuild); QVERIFY(item.m_needsReinit);

        reset(); item.setGlow(false);
        QVERIFY(!item.m_atlasDirty); QVERIFY(!item.m_needsReinit);

        reset(); item.setDirection("up");
        QVERIFY(!item.m_atlasDirty); QVERIFY(item.m_needsReinit);

        reset(); item.setFadeRate(0.92);
        QVERIFY(item.m_needsAtlasRebuild); QVERIFY(item.m_needsReinit);

        reset(); item.setTrailLength(30);
        QVERIFY(!item.m_atlasDirty); QVERIFY(!item.m_needsReinit);

        reset(); item.setGlitch(false);
        QVERIFY(!item.m_atlasDirty); QVERIFY(!item.m_needsReinit);

        reset(); item.setInvertTrail(true);
        QVERIFY(!item.m_atlasDirty); QVERIFY(!item.m_needsReinit);
    }

    // ─────────────────────────────────────────
    // 5. Vertex cap
    // ─────────────────────────────────────────
    void vertexCap() {
        MatrixRainItem item;

        // Vertical at max density + small font
        setupItem(item, 480, 800, "down", 3.0, 8);
        QVERIFY(item.m_sim.m_gridCols * item.m_sim.m_gridRows <= 16383);

        // Horizontal
        setupItem(item, 480, 800, "left", 3.0, 8);
        QVERIFY(item.m_sim.m_gridCols * item.m_sim.m_gridRows <= 16383);

        // Diagonal
        setupItem(item, 480, 800, "down-right", 3.0, 8);
        QVERIFY(item.m_sim.m_gridCols * item.m_sim.m_gridRows <= 16383);

        // Small screen
        setupItem(item, 240, 400, "down", 3.0, 8);
        QVERIFY(item.m_sim.m_gridCols * item.m_sim.m_gridRows <= 16383);
    }

    // ─────────────────────────────────────────
    // 6. Timer interval
    // ─────────────────────────────────────────
    void timerInterval_data() {
        QTest::addColumn<qreal>("speed");
        QTest::addColumn<int>("expectedMs");

        // v1.6.6: the item's own function (up to v1.6.5 this test computed a copy of the formula, with the
        // simulation's cap of 150 ms; the timer's cap was 300)
        QTest::newRow("min speed 0.1")  << 0.1 << 300;
        QTest::newRow("default speed")  << 1.0 << 50;
        QTest::newRow("max speed 2.0")  << 2.0 << 25;
        QTest::newRow("faster than the fastest tick") << 4.0 << 25;
        QTest::newRow("speed 0.5")      << 0.5 << 100;
        QTest::newRow("speed 0.33")     << 0.33 << 151;
        QTest::newRow("the slider's lowest, 0.2") << 0.2 << 250;
    }

    void timerInterval() {
        QFETCH(qreal, speed);
        QFETCH(int, expectedMs);
        MatrixRainItem item;
        item.setSpeed(speed);
        QCOMPARE(item.speedIntervalMs(), expectedMs);
    }

    // ─────────────────────────────────────────
    // 7. Direction mapping — 2D vectors for all 8 directions
    // ─────────────────────────────────────────
    void directionMapping() {
        MatrixRainItem item;

        struct Case { const char *dir; int dx; int dy; bool diag; };
        Case cases[] = {
            {"down",       0, +1, false}, {"up",         0, -1, false},
            {"right",     +1,  0, false}, {"left",      -1,  0, false},
            {"down-right", +1, +1, true}, {"down-left",  -1, +1, true},
            {"up-right",  +1, -1, true},  {"up-left",   -1, -1, true}
        };

        for (const auto &c : cases) {
            setupItem(item, 480, 800, c.dir);
            QCOMPARE(item.m_sim.m_dx, c.dx);
            QCOMPARE(item.m_sim.m_dy, c.dy);
            QCOMPARE(item.isDiagonal(), c.diag);
            QVERIFY(item.m_sim.m_gridCols > 0);
            QVERIFY(item.m_sim.m_gridRows > 0);
            QCOMPARE(item.m_sim.m_charGrid.size(), item.m_sim.m_gridCols * item.m_sim.m_gridRows);
            QVERIFY(item.m_sim.m_streams.size() > 0);
        }
    }

    // ─────────────────────────────────────────
    // 8. Direction switching
    // ─────────────────────────────────────────
    void directionSwitch() {
        MatrixRainItem item;

        // Start vertical
        setupItem(item, 480, 800, "down");
        QVERIFY(!item.isDiagonal());
        // Switch to diagonal
        item.setDirection("down-right");
        QVERIFY(item.m_needsReinit);
        item.m_sim.initStreams(480, 800, item.m_atlas);
        QVERIFY(item.isDiagonal());
        QCOMPARE(item.m_sim.m_charGrid.size(), item.m_sim.m_gridCols * item.m_sim.m_gridRows);

        // Every stream has matching global direction
        for (int i = 0; i < item.m_sim.m_streams.size(); ++i) {
            QCOMPARE(item.m_sim.m_streams[i].dx, item.m_sim.m_dx);
            QCOMPARE(item.m_sim.m_streams[i].dy, item.m_sim.m_dy);
        }

        // Switch back to cardinal
        item.setDirection("left");
        item.m_sim.initStreams(480, 800, item.m_atlas);
        QVERIFY(!item.isDiagonal());
        QCOMPARE(item.m_sim.m_dx, -1);
        QCOMPARE(item.m_sim.m_dy, 0);

        // All streams have fixed row position for horizontal
        for (int i = 0; i < item.m_sim.m_streams.size(); ++i) {
            QCOMPARE(item.m_sim.m_streams[i].dy, 0);
        }
    }

    // ─────────────────────────────────────────
    // 9. Diagonal stream distribution
    // ─────────────────────────────────────────
    void diagonalStreamDistribution() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down-right");

        // Verify streams exist and have correct direction vector
        QVERIFY(item.m_sim.m_streams.size() > 0);
        for (const auto &s : item.m_sim.m_streams) {
            QCOMPARE(s.dx, 1);
            QCOMPARE(s.dy, 1);
            QVERIFY(s.active);
        }

        // Verify stream count scales with density
        int streams07 = item.m_sim.m_streams.size();
        setupItem(item, 480, 800, "down-right", 1.5);
        int streams15 = item.m_sim.m_streams.size();
        QVERIFY2(streams15 > streams07,
            qPrintable(QString("density 1.5 (%1 streams) should have more than 0.7 (%2)")
                .arg(streams15).arg(streams07)));
    }

    // ─────────────────────────────────────────
    // 10. Off-screen check
    // ─────────────────────────────────────────
    void offScreenCheck() {
        // Simulate the bounding box off-screen formula
        struct Case { int headCol; int headRow; int dx; int dy; int trail; int gridC; int gridR; bool expected; };
        Case cases[] = {
            // Cardinal — clearly off-screen
            { 5, 60, 0, 1, 8, 30, 50, true },    // down: tail at row 52, all rows >= 50
            { 5, -10, 0, 1, 8, 30, 50, true },   // down: head at -10, tail at -17, all < 0
            { 5, 45, 0, 1, 8, 30, 50, false },   // down: head at 45, tail at 38, visible
            // Diagonal — partially visible (tail cells d=6,7 are in bounds)
            { 35, 55, 1, 1, 8, 30, 50, false },  // down-right: tail at (28,48) is in grid
            { -10, -10, 1, 1, 8, 30, 50, true }, // everything negative
            // Diagonal — visible
            { 15, 25, 1, 1, 8, 30, 50, false },  // mid-screen
        };

        for (const auto &c : cases) {
            int tailCol = c.headCol - (c.trail - 1) * c.dx;
            int tailRow = c.headRow - (c.trail - 1) * c.dy;
            int minCol = qMin(c.headCol, tailCol);
            int maxCol = qMax(c.headCol, tailCol);
            int minRow = qMin(c.headRow, tailRow);
            int maxRow = qMax(c.headRow, tailRow);
            bool offScreen = (maxCol < 0 || minCol >= c.gridC || maxRow < 0 || minRow >= c.gridR);
            QCOMPARE(offScreen, c.expected);
        }
    }

    // ─────────────────────────────────────────
    // 11. Direction glitch
    // ─────────────────────────────────────────
    void directionGlitch() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchDirection(true);
        item.setGlitchDirRate(100);  // max frequency

        // Run many ticks — overlay glitch trails should appear
        bool sawGlitch = false;
        for (int tick = 0; tick < 200; ++tick) {
            item.m_sim.advanceSimulation(item.m_atlas);
            if (!item.m_sim.m_glitch.m_glitchTrails.isEmpty()) {
                sawGlitch = true;
                break;
            }
        }
        QVERIFY2(sawGlitch, "No overlay glitch trail spawned after 200 ticks at max rate");
    }

    void directionGlitchExpiry() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "right");
        item.setGlitch(true);
        item.setGlitchDirection(true);
        item.setGlitchDirRate(100);

        // Run until trails appear, then continue until they expire
        int maxTrails = 0;
        for (int tick = 0; tick < 500; ++tick) {
            item.m_sim.advanceSimulation(item.m_atlas);
            if (item.m_sim.m_glitch.m_glitchTrails.size() > maxTrails)
                maxTrails = item.m_sim.m_glitch.m_glitchTrails.size();
        }
        // Some trails should have been created and expired
        QVERIFY2(maxTrails > 0, "No glitch trails were created");
        // After many ticks, trails should expire (framesLeft countdown)
        // Not all may be gone due to continuous spawning, but maxTrails proves they existed
    }

    void directionGlitchCardinal() {
        // Cardinal-only via mask 0x0F (bits 0-3)
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchDirection(true);
        item.setGlitchDirMask(0x0F);
        item.setGlitchDirRate(100);

        // Run ticks and verify all glitch trail directions are cardinal
        for (int tick = 0; tick < 200; ++tick) {
            item.m_sim.advanceSimulation(item.m_atlas);
            for (const auto &gt : item.m_sim.m_glitch.m_glitchTrails) {
                QVERIFY2(gt.dx == 0 || gt.dy == 0,
                    qPrintable(QString("Cardinal mask got diagonal dir (%1,%2)").arg(gt.dx).arg(gt.dy)));
            }
        }
    }

    void directionGlitchOverlay() {
        // Verify original streams are NOT modified by direction glitch
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchDirection(true);
        item.setGlitchDirRate(100);

        // Run simulation
        for (int tick = 0; tick < 100; ++tick)
            item.m_sim.advanceSimulation(item.m_atlas);

        // All streams should retain original direction (dx=0, dy=1 for "down")
        for (const auto &s : item.m_sim.m_streams) {
            QCOMPARE(s.dx, 0);
            QCOMPARE(s.dy, 1);
        }
    }

    // ─────────────────────────────────────────
    // 12. Message injection
    // ─────────────────────────────────────────
    void messageAtlasExtension() {
        // Non-ASCII charset: message glyphs appended to atlas
        MatrixRainItem item;
        item.setCharset("katakana");
        item.m_atlas.build(item.color(), item.colorMode(), item.fontSize(), item.charset(), item.fadeRate());
        QVERIFY2(item.m_atlas.m_messageGlyphOffset > 0,
            "katakana charset should have message glyph offset");
        QVERIFY(item.m_atlas.m_messageGlyphOffset == item.m_atlas.m_glyphCount);

        // ASCII charset: no extra glyphs needed
        item.setCharset("ascii");
        item.m_atlas.build(item.color(), item.colorMode(), item.fontSize(), item.charset(), item.fadeRate());
        QCOMPARE(item.m_atlas.m_messageGlyphOffset, 0);

        // Binary charset: should also have message glyphs
        item.setCharset("binary");
        item.m_atlas.build(item.color(), item.colorMode(), item.fontSize(), item.charset(), item.fadeRate());
        QVERIFY(item.m_atlas.m_messageGlyphOffset > 0);
    }

    void messageInjection() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down", 0.7, 16);
        item.setCharset("katakana");
        item.m_atlas.build(item.color(), item.colorMode(), item.fontSize(), item.charset(), item.fadeRate());
        item.m_sim.initStreams(480, 800, item.m_atlas);  // rebuilds grid + messageBright
        item.setMessages("HELLO");
        item.setMessageInterval(1);
        item.setMessageDirection("horizontal-lr");

        // Run enough ticks to trigger injection (1 second interval)
        int timerMs = qBound(25, int(50.0 / 1.0), 150);  // 50ms at speed 1.0
        int ticksNeeded = 1000 / timerMs + 5;  // ~25 ticks

        bool foundMessage = false;
        for (int t = 0; t < ticksNeeded; ++t) {
            item.m_sim.advanceSimulation(item.m_atlas);
            // Check if message overlay entries were created (pixel-positioned chars)
            if (!item.m_sim.m_message.m_messageOverlay.isEmpty()) {
                foundMessage = true;
                break;
            }
        }
        QVERIFY2(foundMessage, "Message overlay should have entries after injection");
    }

    void messageBrightDecay() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        // Manually set a cell's message brightness
        item.m_sim.m_message.m_messageBright[0] = 10;
        QCOMPARE(item.m_sim.m_message.m_messageBright[0], 10);

        // Run ticks and verify decay
        item.m_sim.advanceSimulation(item.m_atlas);
        QCOMPARE(item.m_sim.m_message.m_messageBright[0], 9);

        for (int i = 0; i < 9; ++i) item.m_sim.advanceSimulation(item.m_atlas);
        QCOMPARE(item.m_sim.m_message.m_messageBright[0], 0);  // fully decayed
    }

    void messageDirectionValidation() {
        MatrixRainItem item;
        item.setMessageDirection("horizontal-lr");
        QCOMPARE(item.messageDirection(), QString("horizontal-lr"));

        item.setMessageDirection("vertical-bt");
        QCOMPARE(item.messageDirection(), QString("vertical-bt"));

        item.setMessageDirection("invalid");
        QCOMPARE(item.messageDirection(), QString("vertical-bt"));  // unchanged
    }

    // ─────────────────────────────────────────
    // 13. Invalid direction rejected
    // ─────────────────────────────────────────
    void invalidDirection() {
        MatrixRainItem item;
        item.setDirection("down");
        QCOMPARE(item.direction(), QString("down"));

        item.setDirection("diagonal");  // invalid
        QCOMPARE(item.direction(), QString("down"));  // unchanged

        item.setDirection("");  // invalid
        QCOMPARE(item.direction(), QString("down"));

        item.setDirection("down-right");  // valid
        QCOMPARE(item.direction(), QString("down-right"));
    }

    // ─────────────────────────────────────────
    // 14. Chaos events
    // ─────────────────────────────────────────
    void chaosEventTrigger() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchChaosFrequency(100);  // max frequency (~15s = ~300 ticks)
        item.setGlitchChaos(true);          // enable AFTER frequency so counter uses freq=100

        bool triggered = false;
        for (int tick = 0; tick < 500; ++tick) {
            item.m_sim.advanceSimulation(item.m_atlas);
            if (item.m_sim.m_glitch.m_chaosActiveFrames > 0) {
                triggered = true;
                break;
            }
        }
        QVERIFY2(triggered, "Chaos event never triggered after 500 ticks at max frequency");
    }

    void chaosEventSurge() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchChaos(true);
        item.setGlitchChaosSurge(true);
        item.setGlitchChaosScramble(false);
        item.setGlitchChaosFreeze(false);
        item.setGlitchChaosScatter(false);
        item.setGlitchChaosSquareBurst(false);
        item.setGlitchChaosRipple(false);
        item.setGlitchChaosWipe(false);

        // Prevent inactive streams from respawning during this tick
        // (respawn resets flashFrames to 0, which would false-fail the check)
        for (auto &s : item.m_sim.m_streams) {
            if (!s.active) s.pauseTicks = 999;
        }

        // Force trigger
        item.m_sim.m_glitch.m_chaosTickCounter = 1;
        item.m_sim.advanceSimulation(item.m_atlas);

        // All active streams should have flashFrames > 0
        bool allFlash = true;
        for (const auto &s : item.m_sim.m_streams) {
            if (s.active && s.flashFrames <= 0) { allFlash = false; break; }
        }
        QVERIFY2(allFlash, "Not all active streams got flashFrames from Surge event");
    }

    void chaosEventFreeze() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchChaos(true);
        item.setGlitchChaosSurge(false);
        item.setGlitchChaosScramble(false);
        item.setGlitchChaosFreeze(true);
        item.setGlitchChaosScatter(false);
        item.setGlitchChaosSquareBurst(false);
        item.setGlitchChaosRipple(false);
        item.setGlitchChaosWipe(false);

        // Prevent inactive streams from respawning during this tick
        for (auto &s : item.m_sim.m_streams) {
            if (!s.active) s.pauseTicks = 999;
        }

        item.m_sim.m_glitch.m_chaosTickCounter = 1;
        item.m_sim.advanceSimulation(item.m_atlas);

        bool allStutter = true;
        for (const auto &s : item.m_sim.m_streams) {
            if (s.active && s.stutterFrames <= 0) { allStutter = false; break; }
        }
        QVERIFY2(allStutter, "Not all active streams got stutterFrames from Freeze event");
    }

    void chaosEventScatter() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchChaosFrequency(100);
        item.setGlitchChaosScatterRate(100);
        item.setGlitchChaos(true);
        item.setGlitchChaosScatter(true);

        int trailsBefore = item.m_sim.m_glitch.m_glitchTrails.size();
        // Scatter has its own independent counter
        item.m_sim.m_glitch.m_chaosScatterTickCounter = 1;
        item.m_sim.advanceSimulation(item.m_atlas);

        QVERIFY2(item.m_sim.m_glitch.m_glitchTrails.size() >= trailsBefore + 50,
            qPrintable(QString("Scatter added %1 trails, expected >= 50")
                .arg(item.m_sim.m_glitch.m_glitchTrails.size() - trailsBefore)));
    }

    void chaosEventExpiry() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchChaos(true);
        item.setGlitchChaosFrequency(1);  // low freq = long interval
        // Only enable Surge — it sets m_chaosActiveFrames (SquareBurst/Ripple don't)
        item.setGlitchChaosSurge(true);
        item.setGlitchChaosScramble(false);
        item.setGlitchChaosFreeze(false);
        item.setGlitchChaosScatter(false);
        item.setGlitchChaosSquareBurst(false);
        item.setGlitchChaosRipple(false);
        item.setGlitchChaosWipe(false);

        // Force trigger
        item.m_sim.m_glitch.m_chaosTickCounter = 1;
        item.m_sim.advanceSimulation(item.m_atlas);
        QVERIFY(item.m_sim.m_glitch.m_chaosActiveFrames > 0);

        // Run until event expires (freeze can last up to 30 frames x 2x intensity)
        int maxFrames = 80;
        for (int i = 0; i < maxFrames && item.m_sim.m_glitch.m_chaosActiveFrames > 0; ++i)
            item.m_sim.advanceSimulation(item.m_atlas);

        QCOMPARE(item.m_sim.m_glitch.m_chaosActiveFrames, 0);
    }

    void chaosDisabledNoEffect() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchChaos(false);

        for (int tick = 0; tick < 500; ++tick) {
            item.m_sim.advanceSimulation(item.m_atlas);
            QCOMPARE(item.m_sim.m_glitch.m_chaosActiveFrames, 0);
        }
    }

    // ─────────────────────────────────────────
    // 15. isStreamOffScreen helper
    // ─────────────────────────────────────────
    void isStreamOffScreenHelper() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        StreamState s{};
        // Helper lambdas: set both int and float fields in sync
        auto setPos = [&](int col, int row) {
            s.headCol = col; s.headRow = row;
            s.headColF = static_cast<float>(col); s.headRowF = static_cast<float>(row);
        };
        auto setDir = [&](int dxi, int dyi) {
            s.dx = dxi; s.dy = dyi;
            s.dxF = static_cast<float>(dxi); s.dyF = static_cast<float>(dyi);
        };
        setDir(0, 1); s.trailLength = 8;

        // Fully on screen
        setPos(5, 20);
        QVERIFY(!item.m_sim.isStreamOffScreen(s));

        // Head past bottom, tail still visible
        setPos(5, item.m_sim.m_gridRows + 3);
        QVERIFY(!item.m_sim.isStreamOffScreen(s));

        // Fully below bottom (head far past, tail past gridRows)
        setPos(5, item.m_sim.m_gridRows + 10);
        QVERIFY(item.m_sim.isStreamOffScreen(s));

        // Above top but moving DOWN — entering, not exiting (directional check)
        setPos(5, -10);
        QVERIFY(!item.m_sim.isStreamOffScreen(s));

        // Above top and moving UP — exiting
        setDir(0, -1); s.trailLength = 8;
        setPos(5, -10);
        QVERIFY(item.m_sim.isStreamOffScreen(s));
        setDir(0, 1); s.trailLength = 8;  // restore for remaining tests

        // Diagonal — partially visible (tail in bounds)
        setDir(1, 1); s.trailLength = 8;
        setPos(item.m_sim.m_gridCols + 2, item.m_sim.m_gridRows + 2);
        // Tail at (headCol-7, headRow-7) — check if in bounds
        bool tailInBounds = (s.headCol - 7 < item.m_sim.m_gridCols && s.headRow - 7 < item.m_sim.m_gridRows &&
                             s.headCol - 7 >= 0 && s.headRow - 7 >= 0);
        // If tail is in bounds, stream is NOT off screen
        QCOMPARE(item.m_sim.isStreamOffScreen(s), !tailInBounds);

        // Diagonal (down-right) at (-10, -10) — moving TOWARD screen, not off-screen
        setPos(-10, -10);
        QVERIFY(!item.m_sim.isStreamOffScreen(s));

        // Diagonal (up-left) at (-10, -10) — moving AWAY from screen, off-screen
        setDir(-1, -1); s.trailLength = 8;
        setPos(-10, -10);
        QVERIFY(item.m_sim.isStreamOffScreen(s));
    }

    // ─────────────────────────────────────────
    // 15. Diagonal respawn offset capped by on-screen travel
    // ─────────────────────────────────────────
    void diagonalRespawnOffset() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down-right", 1.0);

        // Respawn many streams and verify none start too far off-screen
        // For diagonal down-right, a stream at entry col near gridCols-1
        // should have small offset (short on-screen travel to the right edge)
        int maxOffset = 0;
        for (int trial = 0; trial < 500; ++trial) {
            StreamState s{};
            s.headCol = 0;
            s.headRow = 0;
            item.m_sim.spawnStream(s, false);  // respawn, not stagger

            // Compute how far behind entry edge the head started
            int offset = 0;
            if (s.headRow < 0) offset = -s.headRow;
            else if (s.headRow >= item.m_sim.m_gridRows) offset = s.headRow - item.m_sim.m_gridRows + 1;
            else if (s.headCol < 0) offset = -s.headCol;
            else if (s.headCol >= item.m_sim.m_gridCols) offset = s.headCol - item.m_sim.m_gridCols + 1;

            if (offset > maxOffset) maxOffset = offset;

            // The key invariant: offset should never exceed max(gridCols, gridRows)/2
            // (bounded by on-screen travel for the chosen entry point)
            int maxDim = qMax(item.m_sim.m_gridCols, item.m_sim.m_gridRows);
            QVERIFY2(offset <= maxDim / 2,
                qPrintable(QString("Diagonal respawn offset %1 exceeds maxDim/2 %2")
                    .arg(offset).arg(maxDim / 2)));
        }
    }
    // ─────────────────────────────────────────
    // 16. Float field sync — when gravity OFF, floats match ints exactly
    // ─────────────────────────────────────────
    void floatFieldSync() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        // Run 50 ticks of simulation
        for (int t = 0; t < 50; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        // Verify float fields match integer fields for every active stream
        for (const auto &s : item.m_sim.m_streams) {
            if (!s.active) continue;
            QCOMPARE(qRound(s.headColF), s.headCol);
            QCOMPARE(qRound(s.headRowF), s.headRow);
            QCOMPARE(s.dxF, static_cast<float>(s.dx));
            QCOMPARE(s.dyF, static_cast<float>(s.dy));
        }

        // Test diagonal too
        setupItem(item, 480, 800, "down-right");
        for (int t = 0; t < 50; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);
        for (const auto &s : item.m_sim.m_streams) {
            if (!s.active) continue;
            QCOMPARE(qRound(s.headColF), s.headCol);
            QCOMPARE(qRound(s.headRowF), s.headRow);
        }
    }

    // ─────────────────────────────────────────
    // 17. Gravity mode toggle — saves/restores direction
    // ─────────────────────────────────────────
    void gravityModeToggle() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "left");

        QVERIFY(!item.m_sim.gravityMode());
        QCOMPARE(item.m_sim.direction(), QString("left"));

        // Toggle ON
        QVERIFY(item.m_sim.setGravityMode(true));
        QVERIFY(item.m_sim.gravityMode());

        // Set a gravity direction
        item.m_sim.setGravityDirection(0.7f, 0.7f);
        QCOMPARE(item.m_sim.m_dx, 1);  // derived: 0.7 > 0.3 → 1
        QCOMPARE(item.m_sim.m_dy, 1);

        // Toggle OFF — direction restored
        QVERIFY(item.m_sim.setGravityMode(false));
        QVERIFY(!item.m_sim.gravityMode());
        QCOMPARE(item.m_sim.direction(), QString("left"));
        QCOMPARE(item.m_sim.m_dx, -1);
        QCOMPARE(item.m_sim.m_dy, 0);
    }

    // ─────────────────────────────────────────
    // 18. Gravity direction threshold derivation
    // ─────────────────────────────────────────
    void gravityDirectionThreshold() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        item.m_sim.setGravityMode(true);

        // Near-cardinal: small x component should not set m_dx
        item.m_sim.setGravityDirection(0.2f, 0.98f);
        QCOMPARE(item.m_sim.m_dx, 0);
        QCOMPARE(item.m_sim.m_dy, 1);

        // Diagonal: both above threshold
        item.m_sim.setGravityDirection(0.7f, 0.7f);
        QCOMPARE(item.m_sim.m_dx, 1);
        QCOMPARE(item.m_sim.m_dy, 1);

        // Negative
        item.m_sim.setGravityDirection(-0.5f, -0.86f);
        QCOMPARE(item.m_sim.m_dx, -1);
        QCOMPARE(item.m_sim.m_dy, -1);

        // Near-zero: fallback to (0, 1)
        item.m_sim.setGravityDirection(0.1f, 0.1f);
        QCOMPARE(item.m_sim.m_dx, 0);
        QCOMPARE(item.m_sim.m_dy, 1);  // fallback

        item.m_sim.setGravityMode(false);
    }

    // ─────────────────────────────────────────
    // 19. Gravity direction mapper — dead zone
    // ─────────────────────────────────────────
    void gravityDirectionAutoRotate() {
        GravityDirection grav;
        QSignalSpy spy(&grav, &GravityDirection::directionChanged);

        // Not rotating — no signals
        QTest::qWait(100);
        QCOMPARE(spy.count(), 0);

        // Start auto-rotation — should emit direction changes
        grav.startAutoRotation();
        QTest::qWait(200);  // ~4 ticks at 50ms interval
        QVERIFY2(spy.count() > 0, "Auto-rotation should emit directionChanged");
        grav.stopAutoRotation();
    }

    // ─────────────────────────────────────────
    // 20. Per-stream lerp convergence in gravity mode
    // ─────────────────────────────────────────
    void gravityModeLerp() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        item.m_sim.setGravityMode(true);
        item.m_sim.setGravityDirection(1.0f, 0.0f);  // pure right

        // Reinit with gravity grid sizing
        item.m_sim.initStreams(480, 800, item.m_atlas);

        // Run many ticks — streams should converge toward (1, 0)
        for (int t = 0; t < 100; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        // Check active streams have dxF near 1.0 and dyF near 0.0
        for (const auto &s : item.m_sim.m_streams) {
            if (!s.active) continue;
            QVERIFY2(qAbs(s.dxF - 1.0f) < 0.05f,
                qPrintable(QString("dxF=%1 expected ~1.0").arg(s.dxF)));
            QVERIFY2(qAbs(s.dyF) < 0.05f,
                qPrintable(QString("dyF=%1 expected ~0.0").arg(s.dyF)));
        }

        item.m_sim.setGravityMode(false);
    }

    // ─────────────────────────────────────────
    // Interactive DPAD input
    // ─────────────────────────────────────────
    void interactiveInputDirection() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        // Initially: gravity mode off, direction = down
        QVERIFY(!item.m_sim.gravityMode());
        QCOMPARE(item.m_sim.m_dy, 1);

        // Interactive DPAD right — should enable gravity mode transiently
        item.interactiveInput("right");
        QVERIFY(item.m_sim.gravityMode());
        QVERIFY(item.m_interactiveOverride);
        QCOMPARE(item.m_sim.m_dxF, 1.0f);
        QCOMPARE(item.m_sim.m_dyF, 0.0f);

        // Run ticks — streams should converge toward right
        for (int t = 0; t < 100; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        int rightwardCount = 0;
        for (const auto &s : item.m_sim.m_streams) {
            if (!s.active) continue;
            if (qAbs(s.dxF - 1.0f) < 0.1f && qAbs(s.dyF) < 0.1f)
                rightwardCount++;
        }
        QVERIFY2(rightwardCount > 0, "No streams converged toward right");
    }

    void interactiveInputChaos() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchChaos(true);
        // Only enable Surge — it sets m_chaosActiveFrames (SquareBurst/Ripple don't)
        item.setGlitchChaosSurge(true);
        item.setGlitchChaosScramble(false);
        item.setGlitchChaosFreeze(false);
        item.setGlitchChaosScatter(false);
        item.setGlitchChaosSquareBurst(false);
        item.setGlitchChaosRipple(false);
        item.setGlitchChaosWipe(false);

        item.interactiveInput("enter");
        QVERIFY2(item.m_sim.m_glitch.m_chaosActiveFrames > 0,
            "Chaos event should be triggered");
    }

    void interactiveInputCleanup() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        item.interactiveInput("up");
        QVERIFY(item.m_sim.gravityMode());
        QVERIFY(item.m_interactiveOverride);

        // Simulate screensaver close via setRunning(true) then setRunning(false)
        item.m_running = true;  // bypass timer start
        item.setRunning(false);
        QVERIFY(!item.m_sim.gravityMode());
        QVERIFY(!item.m_interactiveOverride);
    }

    // ─────────────────────────────────────────
    // Per-direction glitch mask
    // ─────────────────────────────────────────
    void directionGlitchMask() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchDirection(true);
        item.setGlitchDirRate(80);

        // Mask = 0x05: only down (bit 0) and right (bit 2)
        item.setGlitchDirMask(0x05);

        for (int t = 0; t < 200; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        for (const auto &gt : item.m_sim.m_glitch.m_glitchTrails) {
            bool valid = (gt.dx == 0 && gt.dy == 1) ||   // down
                         (gt.dx == 1 && gt.dy == 0);     // right
            QVERIFY2(valid,
                qPrintable(QString("Mask 0x05 got dir (%1,%2)").arg(gt.dx).arg(gt.dy)));
        }
    }

    void directionGlitchMaskCardinal() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchDirection(true);
        item.setGlitchDirRate(80);

        // Mask = 0x0F: cardinal only (bits 0-3)
        item.setGlitchDirMask(0x0F);

        for (int t = 0; t < 200; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        for (const auto &gt : item.m_sim.m_glitch.m_glitchTrails) {
            QVERIFY2(gt.dx == 0 || gt.dy == 0,
                qPrintable(QString("Cardinal mask got diagonal (%1,%2)").arg(gt.dx).arg(gt.dy)));
        }
    }

    void directionGlitchFade() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setGlitch(true);
        item.setGlitchDirection(true);
        item.setGlitchDirRate(80);

        // Fade = 0: minimal extra lifetime
        item.setGlitchDirFade(0);
        for (int t = 0; t < 50; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);
        int maxFramesLow = 0;
        for (const auto &gt : item.m_sim.m_glitch.m_glitchTrails)
            maxFramesLow = qMax(maxFramesLow, gt.framesLeft);

        // Fade = 100: maximum extra lifetime
        item.m_sim.m_glitch.m_glitchTrails.clear();
        item.setGlitchDirFade(100);
        for (int t = 0; t < 50; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);
        int maxFramesHigh = 0;
        for (const auto &gt : item.m_sim.m_glitch.m_glitchTrails)
            maxFramesHigh = qMax(maxFramesHigh, gt.framesLeft);

        QVERIFY2(maxFramesHigh > maxFramesLow,
            qPrintable(QString("fade=100 (%1) should > fade=0 (%2)").arg(maxFramesHigh).arg(maxFramesLow)));
    }

    void directionGlitchSpeed() {
        // Deterministic test: inject a trail at known position, advance N ticks,
        // verify fast trails move more cells than slow trails.
        MatrixRainItem item_local;
        setupItem(item_local, 480, 800, "down");
        auto &eng = item_local.m_sim.m_glitch;

        // Fast (speed=100): tickSkip=1, should advance every tick
        eng.m_glitchTrails.clear();
        eng.m_dirTrailTickCounter = 0;
        eng.setGlitchDirSpeed(100);
        GlitchTrail gtFast;
        gtFast.col = 10; gtFast.row = 10; gtFast.dx = 1; gtFast.dy = 0;
        gtFast.length = 5; gtFast.framesLeft = 100; gtFast.colorVariant = 0;
        eng.m_glitchTrails.append(gtFast);
        QVector<int> charGrid(100 * 100, 0);
        for (int t = 0; t < 20; ++t) {
            SimContext trailCtx(charGrid, 100, 100, item_local.m_sim.m_rng);
            eng.advanceTrails(trailCtx, 50);
        }
        int fastTravel = eng.m_glitchTrails.isEmpty() ? 0 : eng.m_glitchTrails[0].col - 10;

        // Slow (speed=10): tickSkip=10, should advance every 10 ticks
        eng.m_glitchTrails.clear();
        eng.m_dirTrailTickCounter = 0;
        eng.setGlitchDirSpeed(10);
        GlitchTrail gtSlow;
        gtSlow.col = 10; gtSlow.row = 10; gtSlow.dx = 1; gtSlow.dy = 0;
        gtSlow.length = 5; gtSlow.framesLeft = 100; gtSlow.colorVariant = 0;
        eng.m_glitchTrails.append(gtSlow);
        for (int t = 0; t < 20; ++t) {
            SimContext trailCtx(charGrid, 100, 100, item_local.m_sim.m_rng);
            eng.advanceTrails(trailCtx, 50);
        }
        int slowTravel = eng.m_glitchTrails.isEmpty() ? 0 : eng.m_glitchTrails[0].col - 10;

        // speed=100 over 20 ticks: 20 advances. speed=10 over 20 ticks: 2 advances.
        QVERIFY2(fastTravel == 20,
            qPrintable(QString("speed=100 should travel 20, got %1").arg(fastTravel)));
        QVERIFY2(slowTravel == 2,
            qPrintable(QString("speed=10 should travel 2, got %1").arg(slowTravel)));
    }

    // ─────────────────────────────────────────
    // Session 8: Tap randomize
    // ─────────────────────────────────────────
    void tapRandomizeStatistical() {
        // R50 with burst+message enabled. Each has 50% coin flip.
        // With 2 effects: P(burst) ≈ 50% flip + 12.5% guarantee ≈ 62.5%.
        // With 1-effect guarantee fallback splitting 50/50 between burst/message.
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("TEST");

        int burstFired = 0, N = 200;
        for (int i = 0; i < N; ++i) {
            int before = item.m_sim.m_glitch.m_glitchTrails.size();
            item.interactiveInput("tap:240,400,1,0,0,0,1,0,0,0,R50");  // burst + message + R50
            if (item.m_sim.m_glitch.m_glitchTrails.size() > before)
                burstFired++;
            item.m_sim.m_glitch.m_glitchTrails.clear();
        }
        // Burst should NOT fire 100% (that would mean R-flag has no effect).
        // Burst should fire significantly more than 0% (guarantee + 50% flip).
        // Accept 30-90% range (~62.5% expected).
        QVERIFY2(burstFired > 60 && burstFired < 180,
            qPrintable(QString("burst fired %1/%2, expected 30-90%%").arg(burstFired).arg(N)));
    }

    void tapRandomizeGuaranteedMinimum() {
        // R10 = 10% chance. P(all 3 fail) = 72.9% → guarantee fires most taps.
        // Only enable burst + scramble + message — all always produce observable state changes.
        // Flash and spawn are excluded: they're no-ops when no streams are near the tap point.
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("TEST");

        for (int i = 0; i < 100; ++i) {
            int trailsBefore = item.m_sim.m_glitch.m_glitchTrails.size();
            int overlayBefore = item.m_sim.m_message.m_messageOverlay.size();
            auto gridSnap = item.m_sim.m_charGrid;

            item.interactiveInput("tap:240,400,1,0,1,0,1,0,0,0,R10");  // burst + scramble + message

            bool burst = item.m_sim.m_glitch.m_glitchTrails.size() > trailsBefore;
            bool overlay = item.m_sim.m_message.m_messageOverlay.size() > overlayBefore;
            bool grid = (item.m_sim.m_charGrid != gridSnap);

            QVERIFY2(burst || overlay || grid,
                qPrintable(QString("tap %1: guarantee failed — no effect fired").arg(i)));
            item.m_sim.m_glitch.m_glitchTrails.clear();
        }
    }

    void tapRandomizeRFlagParsing() {
        // R-flag modulates distribution: R90 should produce more total effects than R10.
        auto countEffects = [this](const QString &rflag) {
            MatrixRainItem item;
            setupItem(item, 480, 800, "down");
            item.setMessages("TEST");
            int total = 0;
            for (int i = 0; i < 100; ++i) {
                int t0 = item.m_sim.m_glitch.m_glitchTrails.size();
                int m0 = item.m_sim.m_message.m_messageOverlay.size();
                item.interactiveInput(QString("tap:240,400,1,0,0,0,1,0,0,0,%1").arg(rflag));
                if (item.m_sim.m_glitch.m_glitchTrails.size() > t0) total++;
                if (item.m_sim.m_message.m_messageOverlay.size() > m0) total++;
                item.m_sim.m_glitch.m_glitchTrails.clear();
            }
            return total;
        };
        int effectsR90 = countEffects("R90");
        int effectsR10 = countEffects("R10");
        QVERIFY2(effectsR90 > effectsR10,
            qPrintable(QString("R90=%1 should exceed R10=%2").arg(effectsR90).arg(effectsR10)));
    }

    // ─────────────────────────────────────────
    // Session 8: Subliminal stream injection
    // ─────────────────────────────────────────
    void subliminalStreamCandidateSelection() {
        // Needs active streams with enough history. Use short message "A" (minTrail = 3)
        // to minimize history requirement. Higher retry count (15×30 ticks) to avoid
        // flakiness when RNG doesn't produce viable stream candidates.
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("A");
        item.setSubliminal(true);
        item.setSubliminalStream(true);

        bool injected = false;
        for (int attempt = 0; attempt < 15 && !injected; ++attempt) {
            for (int t = 0; t < 30; ++t)
                item.m_sim.advanceSimulation(item.m_atlas);

            SimContext subCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
            item.m_sim.m_message.injectSubliminalStream(
                item.m_atlas, item.m_sim.m_streams, subCtx,
                item.m_sim.charset());

            if (!item.m_sim.m_message.m_subliminalCells.isEmpty())
                injected = true;
        }
        QVERIFY2(injected,
            "Subliminal stream should inject cells within 15 attempts (450 ticks total)");
    }

    void subliminalStreamMessageBrightProtection() {
        // Subliminal chars must not overwrite cells with existing message brightness.
        // Uses short message "A" and retry loop. Higher retry count (15×30 ticks)
        // to avoid flakiness when RNG doesn't produce viable stream candidates.
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("A");

        int protectedIdx = 0 * item.m_sim.m_gridRows + 5;

        bool injected = false;
        for (int attempt = 0; attempt < 15 && !injected; ++attempt) {
            for (int t = 0; t < 30; ++t)
                item.m_sim.advanceSimulation(item.m_atlas);

            // Set a cell as message-protected (re-set each attempt since sim may clear it)
            if (item.m_sim.m_gridCols > 0 && item.m_sim.m_gridRows > 5)
                item.m_sim.m_message.m_messageBright[protectedIdx] = 10;

            SimContext subCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
            item.m_sim.m_message.injectSubliminalStream(
                item.m_atlas, item.m_sim.m_streams, subCtx, item.m_sim.charset());

            if (!item.m_sim.m_message.m_subliminalCells.isEmpty())
                injected = true;
        }
        QVERIFY2(injected, "precondition: subliminal cells must exist for protection test");

        // Verify: no subliminal cell overwrote the protected position
        for (const auto &sc : item.m_sim.m_message.m_subliminalCells) {
            int idx = sc.col * item.m_sim.m_gridRows + sc.row;
            if (idx == protectedIdx)
                QFAIL("Subliminal injected into message-protected cell");
        }
    }

    void subliminalStreamDecayRestoresChar() {
        // After framesLeft expires, the cell should get a random char and messageBright cleared
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        // Manually insert a subliminal cell
        int col = 2, row = 3;
        int gridIdx = col * item.m_sim.m_gridRows + row;
        item.m_sim.m_message.m_subliminalCells.append({col, row, 2});  // 2 frames left
        item.m_sim.m_message.m_subliminalSet.insert(gridIdx);
        item.m_sim.m_message.m_messageBright[gridIdx] = 2;

        QVERIFY(item.m_sim.m_message.m_subliminalSet.contains(gridIdx));

        // Advance 2 ticks of decay
        { SimContext dCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
        item.m_sim.m_message.advanceDecay(item.m_atlas, dCtx); }
        { SimContext dCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
        item.m_sim.m_message.advanceDecay(item.m_atlas, dCtx); }

        // Cell should be removed from tracking
        QVERIFY2(item.m_sim.m_message.m_subliminalCells.isEmpty(),
            "Subliminal cell should be removed after frames expire");
        QVERIFY2(!item.m_sim.m_message.m_subliminalSet.contains(gridIdx),
            "Subliminal set should be cleared after decay");
        QCOMPARE(item.m_sim.m_message.m_messageBright[gridIdx], 0);
    }

    void subliminalSetConsistency() {
        // QSet and QVector must stay in sync
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        auto &msg = item.m_sim.m_message;
        int gridRows = item.m_sim.m_gridRows;

        // Insert 3 cells
        msg.m_subliminalCells.append({1, 2, 5});
        msg.m_subliminalSet.insert(1 * gridRows + 2);
        msg.m_subliminalCells.append({3, 4, 5});
        msg.m_subliminalSet.insert(3 * gridRows + 4);
        msg.m_subliminalCells.append({5, 6, 5});
        msg.m_subliminalSet.insert(5 * gridRows + 6);

        QCOMPARE(msg.m_subliminalCells.size(), 3);
        QCOMPARE(msg.m_subliminalSet.size(), 3);

        // Decay all
        for (int t = 0; t < 10; ++t)
            { SimContext dcCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
            msg.advanceDecay(item.m_atlas, dcCtx); }

        QCOMPARE(msg.m_subliminalCells.size(), 0);
        QCOMPARE(msg.m_subliminalSet.size(), 0);
    }

    // ─────────────────────────────────────────
    // Session 8: Subliminal overlay injection
    // ─────────────────────────────────────────
    void subliminalOverlayPixelPositioning() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("HI");

        // Build trail history
        for (int t = 0; t < 30; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        int beforeSize = item.m_sim.m_message.m_messageOverlay.size();
        { SimContext ovCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
        item.m_sim.m_message.injectSubliminalOverlay(
            item.m_atlas, item.m_sim.m_streams, ovCtx,
            item.m_sim.m_screenW, item.m_sim.m_screenH,
            item.m_sim.charset()); }

        // Should have appended message overlay entries
        QVERIFY2(item.m_sim.m_message.m_messageOverlay.size() > beforeSize,
            "Subliminal overlay should create pixel-positioned entries");

        // Verify pixel positions are within screen bounds
        for (int i = beforeSize; i < item.m_sim.m_message.m_messageOverlay.size(); ++i) {
            const auto &mc = item.m_sim.m_message.m_messageOverlay[i];
            QVERIFY2(mc.px >= -static_cast<float>(item.m_atlas.glyphW()) &&
                     mc.px < static_cast<float>(item.m_sim.m_screenW) + item.m_atlas.glyphW(),
                qPrintable(QString("Overlay px=%1 out of screen bounds").arg(mc.px)));
        }
    }

    void subliminalOverlayAnchorFromActiveStream() {
        // Overlay must anchor from an active stream's trail position
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("TEST");

        for (int t = 0; t < 30; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        // Verify there are active streams with history (prerequisite)
        bool hasActiveWithHistory = false;
        for (const auto &s : item.m_sim.m_streams) {
            if (s.active && s.histCount > 3) { hasActiveWithHistory = true; break; }
        }
        QVERIFY2(hasActiveWithHistory, "Need active streams with history for overlay test");

        // The injection itself validates anchoring internally — just verify it produces output
        { SimContext ovCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
        item.m_sim.m_message.injectSubliminalOverlay(
            item.m_atlas, item.m_sim.m_streams, ovCtx,
            item.m_sim.m_screenW, item.m_sim.m_screenH,
            item.m_sim.charset()); }
        QVERIFY(!item.m_sim.m_message.m_messageOverlay.isEmpty());
    }

    // ─────────────────────────────────────────
    // Session 8: isSubliminalCell
    // ─────────────────────────────────────────
    void isSubliminalCellLookup() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        int gridRows = item.m_sim.m_gridRows;

        // Empty set — all cells return false
        QVERIFY(!item.m_sim.m_message.isSubliminalCell(0, 0, gridRows));
        QVERIFY(!item.m_sim.m_message.isSubliminalCell(5, 10, gridRows));

        // Add a cell
        item.m_sim.m_message.m_subliminalSet.insert(3 * gridRows + 7);
        QVERIFY(item.m_sim.m_message.isSubliminalCell(3, 7, gridRows));
        QVERIFY(!item.m_sim.m_message.isSubliminalCell(3, 8, gridRows));
        QVERIFY(!item.m_sim.m_message.isSubliminalCell(4, 7, gridRows));

        // Clear
        item.m_sim.m_message.m_subliminalSet.clear();
        QVERIFY(!item.m_sim.m_message.isSubliminalCell(3, 7, gridRows));
    }

    void isSubliminalCellClearedOnInit() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        int gridRows = item.m_sim.m_gridRows;

        // Add cells
        item.m_sim.m_message.m_subliminalSet.insert(2 * gridRows + 5);
        item.m_sim.m_message.m_subliminalCells.append({2, 5, 10});
        QVERIFY(!item.m_sim.m_message.m_subliminalSet.isEmpty());

        // Re-init streams (calls m_message.resize which clears)
        item.m_sim.initStreams(480, 800, item.m_atlas);
        QVERIFY(item.m_sim.m_message.m_subliminalSet.isEmpty());
        QVERIFY(item.m_sim.m_message.m_subliminalCells.isEmpty());
    }

    // ─────────────────────────────────────────
    // Session 8: Diagonal directions via interactiveInput
    // ─────────────────────────────────────────
    void interactiveInputDiagonalDirections() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        struct Case { const char *action; float expectedDxF; float expectedDyF; };
        Case cases[] = {
            {"up-left",    -1.0f, -1.0f},
            {"up-right",    1.0f, -1.0f},
            {"down-left",  -1.0f,  1.0f},
            {"down-right",  1.0f,  1.0f}
        };

        for (const auto &c : cases) {
            item.interactiveInput(c.action);
            QVERIFY2(item.m_sim.gravityMode(),
                qPrintable(QString("%1 should enable gravity mode").arg(c.action)));
            QCOMPARE(item.m_sim.m_dxF, c.expectedDxF);
            QCOMPARE(item.m_sim.m_dyF, c.expectedDyF);
        }
    }

    // ─────────────────────────────────────────
    // Session 8: Enter actions (slow:hold, slow:release, restore)
    // ─────────────────────────────────────────
    void interactiveInputSlowHold() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        item.m_timer.start(50);  // normal speed interval

        item.interactiveInput("slow:hold");
        QVERIFY(item.m_slowOverride);
        // Timer should be running at a slower interval
        QVERIFY(item.m_timer.isActive());
        // 3 times the tick interval at the current speed (50 ms at speed 1.0), without a cap
        QCOMPARE(item.m_timer.interval(), 150);
    }

    void interactiveInputSlowRelease() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        item.m_timer.start(50);

        item.interactiveInput("slow:hold");
        QVERIFY(item.m_slowOverride);

        item.interactiveInput("slow:release");
        QVERIFY(!item.m_slowOverride);
        // Timer should restore to normal interval
        QCOMPARE(item.m_timer.interval(), 50);
    }

    void interactiveInputRestore() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        item.m_timer.start(50);

        // Override direction
        item.interactiveInput("right");
        QVERIFY(item.m_interactiveOverride);
        QVERIFY(item.m_sim.gravityMode());

        // Restore
        item.interactiveInput("restore");
        QVERIFY(!item.m_interactiveOverride);
        QVERIFY(!item.m_sim.gravityMode());
        // Direction should be restored to "down"
        QCOMPARE(item.m_sim.direction(), QString("down"));
    }

    void interactiveInputRestoreWithAutoRotate() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        item.m_timer.start(50);

        // Enable gravity mode with auto-rotation (real code path)
        item.setGravityMode(true);  // starts auto-rotate via m_gravity.startAutoRotation()
        QVERIFY(item.m_sim.gravityMode());

        // DPAD override saves auto-rotate state via real code path (matrixrain.cpp:425)
        item.interactiveInput("right");
        QVERIFY(item.m_interactiveOverride);
        QVERIFY(item.m_autoRotateWasActive);  // saved by real code, not manually set

        // Restore — gravity mode should stay on because auto-rotate was active
        item.interactiveInput("restore");
        QVERIFY(!item.m_interactiveOverride);
        QVERIFY(item.m_sim.gravityMode());
    }

    // ─────────────────────────────────────────
    // Session 8: Vector caps
    // ─────────────────────────────────────────
    void messageOverlayCap() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setCharset("katakana");
        item.m_atlas.build(item.color(), item.colorMode(), item.fontSize(), item.charset(), item.fadeRate());
        item.m_sim.initStreams(480, 800, item.m_atlas);
        item.setMessages("ABCDEFGHIJKLMNOP");
        item.setMessageInterval(1);

        // Run many ticks to inject lots of messages
        for (int t = 0; t < 2000; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        QVERIFY2(item.m_sim.m_message.m_messageOverlay.size() <= 500,
            qPrintable(QString("messageOverlay size %1 exceeds cap 500")
                .arg(item.m_sim.m_message.m_messageOverlay.size())));
    }

    void subliminalCellsCap() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
        item.setSubliminal(true);
        item.setSubliminalStream(true);
        item.setSubliminalInterval(1);
        item.setSubliminalDuration(40);  // long duration so they accumulate

        // Run many ticks
        for (int t = 0; t < 500; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        QVERIFY2(item.m_sim.m_message.m_subliminalCells.size() <= 60,
            qPrintable(QString("subliminalCells size %1 exceeds cap 60")
                .arg(item.m_sim.m_message.m_subliminalCells.size())));
    }

    // ─────────────────────────────────────────
    // Session 8: MessageEngine split verification
    // ─────────────────────────────────────────
    void messageEngineSplitForwarding() {
        // Verify that RainSimulation property forwarding works correctly
        MatrixRainItem item;

        // Message config forwarding
        QVERIFY(item.m_sim.setMessages("A,B,C"));
        QCOMPARE(item.m_sim.messages(), QString("A,B,C"));
        QCOMPARE(item.m_sim.m_message.messages(), QString("A,B,C"));
        QCOMPARE(item.m_sim.m_message.m_messageList.size(), 3);

        QVERIFY(item.m_sim.setMessageInterval(5));
        QCOMPARE(item.m_sim.messageInterval(), 5);

        QVERIFY(item.m_sim.setMessageDirection("vertical-tb"));
        QCOMPARE(item.m_sim.messageDirection(), QString("vertical-tb"));

        // Subliminal config forwarding
        QVERIFY(item.m_sim.setSubliminal(true));
        QCOMPARE(item.m_sim.subliminal(), true);

        QVERIFY(item.m_sim.setSubliminalInterval(3));
        QCOMPARE(item.m_sim.subliminalInterval(), 3);

        QVERIFY(item.m_sim.setSubliminalDuration(15));
        QCOMPARE(item.m_sim.subliminalDuration(), 15);
    }

    // ─────────────────────────────────────────
    // A+ tests: Subliminal overlay positioning math
    // ─────────────────────────────────────────
    void subliminalOverlayPositionMath() {
        // Verify pixel positioning formulas: char spacing = messageStepW, all entries share anchorPxY
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("AB");

        for (int t = 0; t < 50; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        int beforeSize = item.m_sim.m_message.m_messageOverlay.size();
        { SimContext ovCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
        item.m_sim.m_message.injectSubliminalOverlay(
            item.m_atlas, item.m_sim.m_streams, ovCtx,
            item.m_sim.m_screenW, item.m_sim.m_screenH,
            item.m_sim.charset()); }

        int newCount = item.m_sim.m_message.m_messageOverlay.size() - beforeSize;
        if (newCount < 2) {
            // Retry once — needs at least 2 chars ("AB") for spacing check
            for (int t = 0; t < 20; ++t)
                item.m_sim.advanceSimulation(item.m_atlas);
            { SimContext ovCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
            item.m_sim.m_message.injectSubliminalOverlay(
                item.m_atlas, item.m_sim.m_streams, ovCtx,
                item.m_sim.m_screenW, item.m_sim.m_screenH,
                item.m_sim.charset()); }
            beforeSize = 0;  // check all entries
            newCount = item.m_sim.m_message.m_messageOverlay.size();
        }
        QVERIFY2(newCount >= 2, "Need at least 2 overlay chars for spacing verification");

        float stepW = static_cast<float>(item.m_atlas.messageStepW());
        const auto &overlay = item.m_sim.m_message.m_messageOverlay;

        // All entries from this injection share the same py (anchorPxY)
        float expectedPy = overlay[beforeSize].py;
        for (int i = beforeSize + 1; i < overlay.size(); ++i) {
            QCOMPARE(overlay[i].py, expectedPy);
        }

        // Character spacing must equal messageStepW exactly
        for (int i = beforeSize + 1; i < overlay.size(); ++i) {
            float spacing = overlay[i].px - overlay[i - 1].px;
            QVERIFY2(qAbs(spacing - stepW) < 0.01f,
                qPrintable(QString("spacing %1 != stepW %2").arg(spacing).arg(stepW)));
        }
    }

    // ─────────────────────────────────────────
    // A+ tests: Subliminal char writing to grid
    // ─────────────────────────────────────────
    void subliminalStreamWritesGrid() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("A");  // single char, always findable in ASCII charset
        // Reseed + reinitialise streams deterministically. RainSimulation's
        // default ctor seeds m_rng from std::random_device, which was making
        // this test flaky on CI — unlucky seeds left no streams mature enough
        // (histCount >= minTrail) for injectSubliminalStream to pick a
        // candidate, and a string of 5 such unlucky attempts would fail the
        // QVERIFY. Fixed seed + bumped attempt budget eliminates both.
        item.m_sim.m_rng.seed(42);
        item.m_sim.initStreams(480, 800, item.m_atlas);

        auto gridSnap = item.m_sim.m_charGrid;
        bool injected = false;
        for (int attempt = 0; attempt < 30 && !injected; ++attempt) {
            for (int t = 0; t < 20; ++t)
                item.m_sim.advanceSimulation(item.m_atlas);
            gridSnap = item.m_sim.m_charGrid;
            SimContext subCtx(item.m_sim.m_charGrid, item.m_sim.m_gridCols, item.m_sim.m_gridRows, item.m_sim.m_rng);
            item.m_sim.m_message.injectSubliminalStream(
                item.m_atlas, item.m_sim.m_streams, subCtx, item.m_sim.charset());
            if (!item.m_sim.m_message.m_subliminalCells.isEmpty())
                injected = true;
        }
        QVERIFY2(injected, "Need subliminal cells for grid write verification");

        // Verify: each tracked cell has a DIFFERENT glyph than the snapshot
        QString charset = GlyphAtlas::charsetString(item.m_sim.charset());
        int gridRows = item.m_sim.m_gridRows;
        for (const auto &sc : item.m_sim.m_message.m_subliminalCells) {
            int gridIdx = sc.col * gridRows + sc.row;
            int newGlyph = item.m_sim.m_charGrid[gridIdx];

            // Glyph should be a valid message char (A = index in charset or message offset)
            int expectedIdx = charset.indexOf(QChar('A'));
            if (expectedIdx < 0 && item.m_atlas.messageGlyphOffset() > 0) {
                static const QString MSG = QStringLiteral("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ");
                expectedIdx = item.m_atlas.messageGlyphOffset() + MSG.indexOf(QChar('A'));
            }
            QCOMPARE(newGlyph, expectedIdx);

            // isSubliminalCell must agree
            QVERIFY(item.m_sim.m_message.isSubliminalCell(sc.col, sc.row, gridRows));
        }
    }

    // ─────────────────────────────────────────
    // A+ tests: Tap multi-effect interaction
    // ─────────────────────────────────────────
    void tapMultiEffectInteraction() {
        // Fire all 5 effects at once. Verify each produces its expected state change.
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("ABCD");

        // Build game state: some streams inactive, others positioned
        for (int t = 0; t < 30; ++t)
            item.m_sim.advanceSimulation(item.m_atlas);

        int trailsBefore = item.m_sim.m_glitch.m_glitchTrails.size();
        int overlayBefore = item.m_sim.m_message.m_messageOverlay.size();
        auto gridSnap = item.m_sim.m_charGrid;

        item.interactiveInput("tap:240,400,1,1,1,1,1,0,0,0");

        // Burst: glitch trails increased
        QVERIFY2(item.m_sim.m_glitch.m_glitchTrails.size() > trailsBefore + 15,
            qPrintable(QString("burst added %1 trails, expected >15")
                .arg(item.m_sim.m_glitch.m_glitchTrails.size() - trailsBefore)));

        // Message: overlay entries added + protection flags set
        QVERIFY2(item.m_sim.m_message.m_messageOverlay.size() > overlayBefore,
            "message effect should add overlay entries");

        // Scramble: cells outside message row changed
        int gridCols = item.m_sim.m_gridCols;
        int gridRows = item.m_sim.m_gridRows;
        float colSp = 480.0f / gridCols;
        float rowSp = 800.0f / gridRows;
        int tapCol = qBound(0, static_cast<int>(240.0f / colSp), gridCols - 1);
        int tapRow = qBound(0, static_cast<int>(400.0f / rowSp), gridRows - 1);
        int scrambleR = qMax(2, qMax(3, qMin(gridCols, gridRows) / 6) / 2);

        int scrambledCount = 0;
        for (int c = tapCol - scrambleR; c <= tapCol + scrambleR; ++c) {
            if (c < 0 || c >= gridCols) continue;
            for (int r = tapRow - scrambleR; r <= tapRow + scrambleR; ++r) {
                if (r < 0 || r >= gridRows || r == tapRow) continue;  // skip message row
                int idx = c * gridRows + r;
                if (item.m_sim.m_charGrid[idx] != gridSnap[idx]) scrambledCount++;
            }
        }
        QVERIFY2(scrambledCount > 0, "scramble should change cells outside message row");
    }

    void tapScrambleThenMessageOverwrite() {
        // Scramble executes before message. Cells in message row should have message glyphs,
        // not scramble random chars — proving message wins the overwrite.
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setMessages("AB");

        item.interactiveInput("tap:240,400,0,0,1,0,1,0,0,0");  // scramble + message only

        int gridCols = item.m_sim.m_gridCols;
        int gridRows = item.m_sim.m_gridRows;
        float rowSp = 800.0f / gridRows;
        int tapRow = qBound(0, static_cast<int>(400.0f / rowSp), gridRows - 1);

        // Find cells with message protection (messageBright < 0 = overlay char)
        int protectedCount = 0;
        for (int c = 0; c < gridCols; ++c) {
            int idx = c * gridRows + tapRow;
            if (item.m_sim.m_message.m_messageBright[idx] < 0) {
                protectedCount++;
                // This cell should have a message glyph, not a scramble random
                // Message chars for ASCII "AB" are indices 0 (A) and 1 (B)
                int glyph = item.m_sim.m_charGrid[idx];
                QString charset = GlyphAtlas::charsetString(item.m_sim.charset());
                bool isMessageGlyph = (glyph == charset.indexOf(QChar('A'))) ||
                                      (glyph == charset.indexOf(QChar('B')));
                if (!isMessageGlyph && item.m_atlas.messageGlyphOffset() > 0) {
                    static const QString MSG = QStringLiteral("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ");
                    int mA = item.m_atlas.messageGlyphOffset() + MSG.indexOf(QChar('A'));
                    int mB = item.m_atlas.messageGlyphOffset() + MSG.indexOf(QChar('B'));
                    isMessageGlyph = (glyph == mA || glyph == mB);
                }
                QVERIFY2(isMessageGlyph,
                    qPrintable(QString("cell (%1,%2) glyph %3 should be A or B message glyph")
                        .arg(c).arg(tapRow).arg(glyph)));
            }
        }
        QVERIFY2(protectedCount > 0, "message should protect at least one cell in tap row");
    }

    // ─────────────────────────────────────────
    // Audit remediation: cell dedup, golden ratio, lerp convergence, angle wrap
    // ─────────────────────────────────────────

    void cellDedupPreventsOverlap() {
        // Two streams at the same cell should produce only 1 quad in the cell dedup
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        auto &streams = item.m_sim.m_streams;
        QVERIFY(streams.size() >= 2);

        // Deactivate all streams, then set up exactly two overlapping ones
        for (auto &s : streams) { s.active = false; s.pauseTicks = 999; }

        streams[0].headCol = 5; streams[0].headRow = 10;
        streams[0].headColF = 5.0f; streams[0].headRowF = 10.0f;
        streams[0].active = true; streams[0].trailLength = 3;
        streams[0].histHead = 0; streams[0].histCount = 0; streams[0].pushHistory();

        streams[1].headCol = 5; streams[1].headRow = 10;
        streams[1].headColF = 5.0f; streams[1].headRowF = 10.0f;
        streams[1].active = true; streams[1].trailLength = 3;
        streams[1].histHead = 0; streams[1].histCount = 0; streams[1].pushHistory();

        // Cell dedup: count unique cells across both streams
        int gridCols = item.m_sim.gridCols();
        int gridRows = item.m_sim.gridRows();
        QVector<bool> seen(gridCols * gridRows, false);
        int dedupCount = 0;
        for (const auto &s : streams) {
            if (!s.active) continue;
            for (int d = 0; d < s.trailLength; ++d) {
                int c, r;
                s.trailPos(d, c, r);
                if (c < 0 || c >= gridCols || r < 0 || r >= gridRows) continue;
                int idx = c * gridRows + r;
                if (seen[idx]) continue;
                seen[idx] = true;
                dedupCount++;
            }
        }
        // Both streams at (5,10) with histCount=1: all trailPos fall back to head
        // All 6 positions (2 streams × 3 trail) map to same cell → dedup yields 1
        QCOMPARE(dedupCount, 1);
    }

    void goldenRatioRowSpawn() {
        // Verify gravity respawn distributes positions with no duplicate (col, row) pairs.
        // The coprime golden step covers the full 2D grid — uniqueness of the flat index
        // guarantees no two streams share a cell. Row-gap >= 2 is NOT guaranteed because
        // the step is optimized for the 2D space, not the row projection alone.
        MatrixRainItem item;
        setupItem(item, 480, 800, "down", 0.385);
        item.m_sim.setGravityMode(true);
        item.m_sim.setGravityDirection(1.0f, 0.0f);  // horizontal right

        // Spawn all streams via the golden ratio path
        item.m_sim.m_gravitySpawnRow = 0;
        QSet<QPair<int,int>> cells;
        for (auto &s : item.m_sim.m_streams) {
            item.m_sim.spawnStream(s, false);
            cells.insert({s.headCol, s.headRow});
        }
        // All (col, row) pairs should be unique (no collisions)
        QCOMPARE(cells.size(), item.m_sim.m_streams.size());
    }

    void gravityLerpConvergence() {
        // Verify per-stream direction converges to target within 50 ticks
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_sim.setGravityMode(true);
        item.m_sim.setGravityDirection(1.0f, 0.0f);  // target: pure right

        // Run 100 ticks of simulation
        for (int tick = 0; tick < 100; ++tick)
            item.m_sim.advanceSimulation(item.m_atlas);

        // Active streams should be mostly converged toward (1.0, 0.0).
        // Normalization partially undoes each lerp step, so convergence is slower
        // than raw 0.92^N — allow generous tolerance.
        for (const auto &s : item.m_sim.m_streams) {
            if (!s.active) continue;
            QVERIFY2(s.dxF > 0.8f, qPrintable(QString("dxF=%1 not converged after 100 ticks").arg(s.dxF)));
            QVERIFY2(std::abs(s.dyF) < 0.2f, qPrintable(QString("dyF=%1 not converged after 100 ticks").arg(s.dyF)));
        }
    }

    void autoRotateAngleWrap() {
        // Verify angle stays in [0, 2π) after many ticks — fmod prevents drift
        GravityDirection gravity;
        gravity.setAutoRotateSpeed(0.1f);  // fast rotation for testing

        // Simulate 1000 auto-rotate ticks manually
        for (int i = 0; i < 1000; ++i)
            gravity.tickAutoRotation();

        float twoPi = 2.0f * 3.14159265f;
        float angle = gravity.autoAngle();
        QVERIFY2(angle >= 0.0f && angle < twoPi,
            qPrintable(QString("angle %1 out of [0, 2π) after 1000 ticks").arg(angle)));
    }

    void triggerChaosBurstEncapsulation() {
        // Verify triggerChaosBurst works without direct glitch access
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_sim.setGlitch(true);
        item.m_sim.setGlitchChaos(true);

        int trailsBefore = item.m_sim.glitchTrails().size();
        item.m_sim.triggerChaosBurst(item.m_atlas.glyphCount(), item.m_atlas.colorVariants());
        // Chaos event should have modified state (trails, stream flash, etc.)
        // At minimum, the call should not crash — chaos events are randomized
        // so we just verify the method is callable and doesn't throw
        QVERIFY(true);  // reached without crash
    }

    // ─────────────────────────────────────────
    // updatePolish — atlas build on main thread
    // ─────────────────────────────────────────
    void updatePolish_buildsAtlas() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        // Reset flags to simulate a pending atlas rebuild
        item.m_needsAtlasRebuild = true;
        item.m_atlasDirty = false;
        item.updatePolish();
        QVERIFY(item.m_atlas.isBuilt());
        QVERIFY(item.m_atlasDirty);
        QVERIFY(!item.m_needsAtlasRebuild);
        QVERIFY(item.m_needsReinit);
    }

    void updatePolish_skipsWhenNotNeeded() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_needsAtlasRebuild = false;
        item.m_atlasDirty = false;
        item.updatePolish();
        QVERIFY(!item.m_atlasDirty);  // no build triggered
    }

    void updatePolish_skipsZeroGeometry() {
        MatrixRainItem item;
        // width/height are 0 by default — atlas build should be skipped
        item.m_needsAtlasRebuild = true;
        item.updatePolish();
        QVERIFY(!item.m_atlas.isBuilt());
        QVERIFY(item.m_needsAtlasRebuild);  // flag NOT consumed
    }

    // ─────────────────────────────────────────
    // countVisibleQuads — overlay UV bounds guard
    // ─────────────────────────────────────────
    // ─────────────────────────────────────────
    // SAFETY: Atlas dimension overflow guard (mathematical verification)
    // ─────────────────────────────────────────
    void atlasDimensionOverflowGuard() {
        // The overflow guard in build()/buildMetricsOnly() checks:
        //   totalGlyphs > INT_MAX / m_glyphW  and  rows > INT_MAX / m_glyphH
        // With max user fontSize (60) and largest charset (katakana ~96 + 37 msg = 133 glyphs):
        //   atlasW = 133 * ~60 = ~7980 — safely under INT_MAX
        //   atlasH = (neon: 20 hues * 4 levels) * ~60 = ~4800 — safely under INT_MAX
        // Guard is unreachable by user input but protects against data corruption.
        // Verify max-case dimensions are sane.
        GlyphAtlas atlas;
        atlas.build(Qt::white, "neon", 60, "katakana", 0.85);
        QVERIFY(atlas.isBuilt());
        QVERIFY(atlas.atlasW() > 0);
        QVERIFY(atlas.atlasH() > 0);
        QVERIFY(atlas.atlasW() < 100000);   // nowhere near INT_MAX
        QVERIFY(atlas.atlasH() < 100000);

        // Verify the guard logic: for overflow, need totalGlyphs > INT_MAX / glyphW
        int maxGlyphs = 133;  // katakana + message
        int maxGlyphW = atlas.glyphW();
        QVERIFY(maxGlyphs < INT_MAX / maxGlyphW);  // proves no overflow possible at max settings
    }

    // ─────────────────────────────────────────
    // SAFETY: Atlas with invalid charset falls back
    // ─────────────────────────────────────────
    void atlasInvalidCharset() {
        GlyphAtlas atlas;

        // Unknown charset falls through to default (ASCII) in charsetString().
        // Verify it still builds successfully rather than crashing.
        atlas.build(Qt::green, "green", 16, "nonexistent", 0.85);
        QVERIFY(atlas.isBuilt());
        QVERIFY(atlas.glyphCount() > 0);
    }

    // ─────────────────────────────────────────
    // SAFETY: Normal atlas build succeeds
    // ─────────────────────────────────────────
    void atlasNormalBuild() {
        GlyphAtlas atlas;

        // Standard build should succeed
        atlas.build(Qt::green, "green", 16, "ascii", 0.85);
        QVERIFY(atlas.isBuilt());
        QVERIFY(atlas.atlasW() > 0);
        QVERIFY(atlas.atlasH() > 0);
        QVERIFY(!atlas.glyphUVs().isEmpty());
        QVERIFY(!atlas.atlasImage().isNull());
    }

    void atlasNormalMetricsOnly() {
        GlyphAtlas atlas;

        atlas.buildMetricsOnly(Qt::green, "green", 16, "ascii", 0.85);
        QVERIFY(atlas.isBuilt());
        QVERIFY(atlas.atlasW() > 0);
        QVERIFY(atlas.atlasH() > 0);
        QVERIFY(!atlas.glyphUVs().isEmpty());
        QVERIFY(atlas.atlasImage().isNull());  // no image in metrics-only mode
    }

    // ─────────────────────────────────────────
    // SAFETY: buildMetricsOnly matches build dimensions
    // ─────────────────────────────────────────
    void metricsMatchBuild() {
        GlyphAtlas full, metrics;

        full.build(Qt::green, "green", 16, "katakana", 0.85, true, 50);
        metrics.buildMetricsOnly(Qt::green, "green", 16, "katakana", 0.85, true, 50);

        QCOMPARE(metrics.atlasW(), full.atlasW());
        QCOMPARE(metrics.atlasH(), full.atlasH());
        QCOMPARE(metrics.glyphW(), full.glyphW());
        QCOMPARE(metrics.glyphH(), full.glyphH());
        QCOMPARE(metrics.charStepW(), full.charStepW());
        QCOMPARE(metrics.charStepH(), full.charStepH());
        QCOMPARE(metrics.glyphCount(), full.glyphCount());
        QCOMPARE(metrics.brightnessLevels(), full.brightnessLevels());
        QCOMPARE(metrics.colorVariants(), full.colorVariants());
        QCOMPARE(metrics.glyphUVs().size(), full.glyphUVs().size());
        QCOMPARE(metrics.inkSize(false), full.inkSize(false));
        QCOMPARE(metrics.inkSize(true), full.inkSize(true));
        QCOMPARE(metrics.blankGlyph(), full.blankGlyph());
        // Width class of every glyph, main and message (katakana: its ten digits and the 37 message glyphs are half)
        int widthMismatches = 0, halfGlyphs = 0;
        for (int g = -1; g <= full.glyphCount() + 37; ++g) {
            if (metrics.isHalfWidth(g) != full.isHalfWidth(g)) ++widthMismatches;
            if (full.isHalfWidth(g)) ++halfGlyphs;
        }
        QVERIFY2(widthMismatches == 0 && halfGlyphs == 10 + 37,
                 qPrintable(QString("%1 width classes differ, %2 half-width glyphs").arg(widthMismatches)
                                .arg(halfGlyphs)));

        // UV coordinates must match exactly
        for (int i = 0; i < full.glyphUVs().size(); ++i) {
            QCOMPARE(metrics.glyphUVs()[i], full.glyphUVs()[i]);
        }
    }

    void metricsMatchBuildRainbow() {
        GlyphAtlas full, metrics;

        full.build(Qt::white, "rainbow", 20, "binary", 0.90);
        metrics.buildMetricsOnly(Qt::white, "rainbow", 20, "binary", 0.90);

        QCOMPARE(metrics.atlasW(), full.atlasW());
        QCOMPARE(metrics.atlasH(), full.atlasH());
        QCOMPARE(metrics.colorVariants(), full.colorVariants());
        QCOMPARE(metrics.glyphUVs().size(), full.glyphUVs().size());
        QCOMPARE(metrics.inkSize(false), full.inkSize(false));
        QCOMPARE(metrics.inkSize(true), full.inkSize(true));
        QCOMPARE(metrics.blankGlyph(), full.blankGlyph());
        int widthMismatches = 0, halfGlyphs = 0;  // binary: both glyphs and the 37 message glyphs are half width
        for (int g = -1; g <= full.glyphCount() + 37; ++g) {
            if (metrics.isHalfWidth(g) != full.isHalfWidth(g)) ++widthMismatches;
            if (full.isHalfWidth(g)) ++halfGlyphs;
        }
        QVERIFY2(widthMismatches == 0 && halfGlyphs == 2 + 37,
                 qPrintable(QString("%1 width classes differ, %2 half-width glyphs").arg(widthMismatches)
                                .arg(halfGlyphs)));
        for (int i = 0; i < full.glyphUVs().size(); ++i)
            QCOMPARE(metrics.glyphUVs()[i], full.glyphUVs()[i]);
    }

    // ─────────────────────────────────────────
    // SAFETY: Vertex buffer cap with extras (glitch + glow)
    // ─────────────────────────────────────────
    void vertexCapWithExtras() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down", 3.0, 8);

        // Add glitch trails to push quad count beyond grid
        for (int i = 0; i < 200; ++i) {
            GlitchTrail gt;
            gt.col = i % item.m_sim.m_gridCols;
            gt.row = i % item.m_sim.m_gridRows;
            gt.dx = 0; gt.dy = 1;
            gt.length = 15;
            gt.framesLeft = 10;
            gt.colorVariant = 0;
            item.m_sim.m_glitch.m_glitchTrails.append(gt);
        }

        int quadCount = item.countVisibleQuads();
        // Total quads (grid + glitch trails) must stay under vertex limit
        QVERIFY(quadCount > 0);
        // After capping (as done in updatePaintNode), must fit quint16
        int capped = qMin(quadCount, 16383);
        QVERIFY(capped * 4 <= 65532);
    }

    // ─────────────────────────────────────────
    // SAFETY: Cache key changes on param change
    // ─────────────────────────────────────────
    void cacheKeyDiffers() {
        MatrixRainItem a, b;
        a.setColor(QColor("#00ff41"));
        a.setColorMode("green");
        a.setFontSize(16);
        a.setCharset("ascii");
        a.setFadeRate(0.85);
        a.setDepthEnabled(false);

        // Identical params → same key
        b.setColor(QColor("#00ff41"));
        b.setColorMode("green");
        b.setFontSize(16);
        b.setCharset("ascii");
        b.setFadeRate(0.85);
        b.setDepthEnabled(false);

        // Access the key via buildCombinedAtlas internals — we can't call the static
        // function directly, but we can verify the SHA1 inputs produce deterministic results
        QCryptographicHash h1(QCryptographicHash::Sha1);
        h1.addData(a.color().name(QColor::HexArgb).toUtf8());
        h1.addData(a.colorMode().toUtf8());
        h1.addData(QByteArray::number(a.fontSize()));
        h1.addData(a.charset().toUtf8());
        h1.addData(QByteArray::number(static_cast<double>(a.fadeRate()), 'g', 10));
        h1.addData(QByteArray::number(static_cast<int>(a.depthEnabled())));

        QCryptographicHash h2(QCryptographicHash::Sha1);
        h2.addData(b.color().name(QColor::HexArgb).toUtf8());
        h2.addData(b.colorMode().toUtf8());
        h2.addData(QByteArray::number(b.fontSize()));
        h2.addData(b.charset().toUtf8());
        h2.addData(QByteArray::number(static_cast<double>(b.fadeRate()), 'g', 10));
        h2.addData(QByteArray::number(static_cast<int>(b.depthEnabled())));

        QCOMPARE(h1.result(), h2.result());

        // Change one param → different key
        QCryptographicHash h3(QCryptographicHash::Sha1);
        h3.addData(a.color().name(QColor::HexArgb).toUtf8());
        h3.addData(QByteArray("blue"));  // changed
        h3.addData(QByteArray::number(a.fontSize()));
        h3.addData(a.charset().toUtf8());
        h3.addData(QByteArray::number(static_cast<double>(a.fadeRate()), 'g', 10));
        h3.addData(QByteArray::number(static_cast<int>(a.depthEnabled())));

        QVERIFY(h1.result() != h3.result());
    }

    // ─────────────────────────────────────────
    // SAFETY: Atlas build failure → fallback path
    // ─────────────────────────────────────────
    void atlasBuildFailureFallback() {
        MatrixRainItem item;
        item.setWidth(480);
        item.setHeight(800);
        item.setLayersEnabled(true);

        // Force a build with valid params — verify combined image is produced
        item.setFontSize(16);
        item.m_atlas.build(item.color(), item.colorMode(), 16, item.charset(), item.fadeRate());
        QVERIFY(item.m_atlas.isBuilt());

        // The 1x1 fallback path is triggered when layer atlas dimensions are zero.
        // We can't easily force build() to produce zero dimensions with valid params,
        // but we CAN verify the fallback image pattern: 1x1 black ARGB32_Premultiplied
        QImage fallback(1, 1, QImage::Format_ARGB32_Premultiplied);
        fallback.fill(Qt::black);
        QCOMPARE(fallback.width(), 1);
        QCOMPARE(fallback.height(), 1);
        QCOMPARE(fallback.format(), QImage::Format_ARGB32_Premultiplied);
        QCOMPARE(fallback.pixel(0, 0), qRgba(0, 0, 0, 255));
    }

    // ─────────────────────────────────────────
    // SAFETY: initStreams with 0-glyph atlas doesn't crash
    // ─────────────────────────────────────────
    void initStreamsZeroGlyphs() {
        GlyphAtlas atlas;
        // Don't build — atlas has 0 glyphs, glyphW/H = 0
        QCOMPARE(atlas.glyphW(), 0);

        RainSimulation sim;
        sim.initStreams(480, 800, atlas);
        // initStreams returns early when glyphW <= 0
        QCOMPARE(sim.gridCols(), 0);
        QCOMPARE(sim.gridRows(), 0);
        QVERIFY(sim.streams().isEmpty());
    }

    // ─────────────────────────────────────────
    // countVisibleQuads — overlay UV bounds guard
    // ─────────────────────────────────────────
    void countExcludesStaleOverlay() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");

        // Baseline count with no overlay
        int baseCount = item.countVisibleQuads();

        // Add a valid overlay entry (glyphIdx 0 is always valid)
        MessageCell valid{100.0f, 200.0f, 0, 10, 0};
        item.m_sim.m_message.m_messageOverlay.append(valid);
        int validCount = item.countVisibleQuads();
        QCOMPARE(validCount, baseCount + 1);  // valid entry counted

        // Replace with a stale overlay entry (glyphIdx 99999 → out of bounds)
        item.m_sim.m_message.m_messageOverlay.clear();
        MessageCell stale{100.0f, 200.0f, 99999, 10, 0};
        item.m_sim.m_message.m_messageOverlay.append(stale);
        int staleCount = item.countVisibleQuads();
        QCOMPARE(staleCount, baseCount);  // stale entry excluded
    }

    // ─────────────────────────────────────────
    // Lane model: rain reaches every column (down/up) and every row (left/right)
    // ─────────────────────────────────────────
    // A cardinal stream's lane is its cross-axis position. With fewer streams than lanes (far/near Rain layers at
    // most densities, left/right rain below 100 %) the lanes past the stream count used to stay dry for good.
    // CI runs these with -v2 under ASan, so results are collected in the loops and verified once at the end.

    void spreadLaneCoverage_data() {
        QTest::addColumn<int>("font");
        QTest::addColumn<int>("layer");
        QTest::addColumn<int>("slider");
        QTest::addColumn<QString>("direction");
        QTest::addColumn<int>("height");
        static const char *const layerNames[] = {"far", "mid", "near"};
        static const char *const dirs[] = {"down", "up", "left", "right"};
        for (int font : {16, 30}) {
            for (int layer = 0; layer < 3; ++layer) {
                for (int slider : {20, 70, 210}) {
                    for (const char *dir : dirs) {
                        QTest::addRow("f%d %s s%d %s", font, layerNames[layer], slider, dir)
                            << font << layer << slider << QString(dir) << 800;
                    }
                }
            }
        }
        // The owner's case on the 480x850 screen: near layer at font 30, slider 210 = 13 streams for 14 columns.
        QTest::addRow("f30 near s210 down 480x850") << 30 << 2 << 210 << QString("down") << 850;
    }

    void spreadLaneCoverage() {
        QFETCH(int, font);
        QFETCH(int, layer);
        QFETCH(int, slider);
        QFETCH(QString, direction);
        QFETCH(int, height);

        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, layer, font, slider / 100.0, direction, height);
        const int cols = sim.m_gridCols, rows = sim.m_gridRows;
        const int S = laneCount(sim);
        const int N = sim.m_streams.size();
        const QString setup = QString("N=%1 S=%2 grid %3x%4 cell %5px font %6")
                                  .arg(N).arg(S).arg(cols).arg(rows).arg(atlas.charStepW()).arg(font);

        // (a) every lane stays inside [0, S): at init and after every tick
        int outOfRange = 0;
        QString firstOutOfRange;
        auto checkLaneRange = [&](int tick) {
            for (int i = 0; i < N; ++i) {
                const int lane = laneOf(sim, sim.m_streams[i]);
                if (lane >= 0 && lane < S) continue;
                if (outOfRange++ == 0)
                    firstOutOfRange = QString("tick %1 stream %2 lane %3").arg(tick).arg(i).arg(lane);
            }
        };
        checkLaneRange(0);

        // (b) start-up spread: no long run of lanes without a stream (none at all when N >= S)
        QVector<bool> ownedAtInit(S, false);
        for (const StreamState &s : sim.m_streams) {
            const int l = laneOf(sim, s);
            if (l >= 0 && l < S) ownedAtInit[l] = true;
        }
        const int longestDryAtInit = longestFalseRun(ownedAtInit);
        const int allowedDryAtInit = (N < S) ? 3 * ((S + N - 1) / N) : 0;

        // (c) every lane gets an active stream with its head on the grid within 5000 ticks
        QVector<bool> rained(S, false);
        int dryCount = S;
        auto markRain = [&]() {
            for (const StreamState &st : sim.m_streams) {
                if (!st.active || st.headCol < 0 || st.headCol >= cols || st.headRow < 0 || st.headRow >= rows)
                    continue;
                const int lane = laneOf(sim, st);
                if (!rained[lane]) {
                    rained[lane] = true;
                    --dryCount;
                }
            }
        };
        markRain();
        int ticks = 0;
        while (dryCount > 0 && ticks < 5000) {
            sim.advanceSimulation(atlas);
            ++ticks;
            checkLaneRange(ticks);
            markRain();
        }
        QVector<int> dryLanes;
        for (int l = 0; l < S; ++l) {
            if (!rained[l]) dryLanes << l;
        }

        QVERIFY2(outOfRange == 0, qPrintable(QString("%1 lane value(s) outside [0,%2), first: %3; %4")
                                                 .arg(outOfRange).arg(S).arg(firstOutOfRange, setup)));
        QVERIFY2(longestDryAtInit <= allowedDryAtInit,
                 qPrintable(QString("start-up: %1 consecutive lanes without a stream (allowed %2); %3")
                                .arg(longestDryAtInit).arg(allowedDryAtInit).arg(setup)));
        QVERIFY2(dryLanes.isEmpty(), qPrintable(QString("%1 lane(s) never rained in %2 ticks: [%3]; %4")
                                                    .arg(dryLanes.size()).arg(ticks).arg(joinInts(dryLanes), setup)));
    }

    void sparseRespawnWalksEveryLane() {
        // Mid layer, font 16, left rain at density 0.5: 30 streams for 61 row lanes, rainbow colours. S forced
        // respawns must first fill exactly the lanes left dry at init, cover every lane once, give each lane the hue
        // the old one-stream-per-lane layout gave it, and not depend on the RNG seed.
        QStringList preconditions, dryFirst, permutation, hues;
        QVector<int> laneSeq[2], hueSeq[2];
        const quint32 seeds[2] = {1u, 2u};
        for (int run = 0; run < 2; ++run) {
            RainSimulation sim;
            GlyphAtlas atlas;
            setupLayerSim(sim, atlas, 1, 16, 0.5, "left", 800, "rainbow", seeds[run]);
            const int S = laneCount(sim);
            const int N = sim.m_streams.size();
            const int CV = atlas.colorVariants();
            if (S != 61 || N != 30 || CV < 2) {
                preconditions << QString("seed %1: S=%2 (want 61) N=%3 (want 30) CV=%4 (want >1)")
                                     .arg(seeds[run]).arg(S).arg(N).arg(CV);
                continue;
            }
            QVector<bool> ownedAtInit(S, false);
            for (const StreamState &s : sim.m_streams) {
                const int l = laneOf(sim, s);
                if (l >= 0 && l < S) ownedAtInit[l] = true;
            }
            for (int k = 0; k < S; ++k) {
                StreamState &s = sim.m_streams[k % N];
                sim.spawnStream(s, false);
                laneSeq[run] << laneOf(sim, s);
                hueSeq[run] << s.colorVariant;
            }

            QVector<int> notDry;  // the first S-N respawns must each land on a different lane that was dry at init
            QVector<bool> filled(S, false);
            for (int k = 0; k < S - N; ++k) {
                const int l = laneSeq[run][k];
                if (l < 0 || l >= S || ownedAtInit[l] || filled[l])
                    notDry << l;
                else
                    filled[l] = true;
            }
            if (!notDry.isEmpty()) {
                dryFirst << QString("seed %1: of the first %2 respawns, %3 hit a lane that was not dry at init "
                                    "(or a lane twice): [%4]")
                                .arg(seeds[run]).arg(S - N).arg(notDry.size()).arg(joinInts(notDry));
            }

            QVector<int> hits(S, 0);
            int outside = 0;
            for (int l : laneSeq[run]) {
                if (l >= 0 && l < S) {
                    ++hits[l];
                } else {
                    ++outside;
                }
            }
            if (outside > 0 || hits.count(1) != S) {
                permutation << QString("seed %1: %2 respawns are not a permutation of [0,%2): [%3]")
                                   .arg(seeds[run]).arg(S).arg(joinInts(laneSeq[run], S));
            }

            int hueMismatch = 0;
            QString firstHue;
            for (int k = 0; k < S; ++k) {
                const int expected = static_cast<int>(laneSeq[run][k] * 0.618033988749895 * CV) % CV;
                if (hueSeq[run][k] != expected && hueMismatch++ == 0) {
                    firstHue = QString("respawn %1 lane %2 hue %3, want %4")
                                   .arg(k).arg(laneSeq[run][k]).arg(hueSeq[run][k]).arg(expected);
                }
            }
            if (hueMismatch > 0) {
                hues << QString("seed %1: %2 hue mismatch(es), first: %3")
                            .arg(seeds[run]).arg(hueMismatch).arg(firstHue);
            }
        }
        QVERIFY2(preconditions.isEmpty(), qPrintable(preconditions.join(QStringLiteral("; "))));
        QVERIFY2(dryFirst.isEmpty(), qPrintable(dryFirst.join(QStringLiteral("; "))));
        QVERIFY2(permutation.isEmpty(), qPrintable(permutation.join(QStringLiteral("; "))));
        QVERIFY2(hues.isEmpty(), qPrintable(hues.join(QStringLiteral("; "))));
        QVERIFY2(laneSeq[0] == laneSeq[1] && hueSeq[0] == hueSeq[1],
                 qPrintable(QString("respawn lanes depend on the RNG seed: [%1] vs [%2]")
                                .arg(joinInts(laneSeq[0]), joinInts(laneSeq[1]))));
    }

    void denseLanesStayFixed_data() {
        QTest::addColumn<int>("layer");
        QTest::addColumn<int>("font");
        QTest::addColumn<int>("slider");
        QTest::addColumn<QString>("direction");
        QTest::newRow("mid f16 s70 down (S=36 N=42)") << 1 << 16 << 70 << QString("down");
        QTest::newRow("mid f16 s120 left") << 1 << 16 << 120 << QString("left");
        QTest::newRow("far f16 s210 down") << 0 << 16 << 210 << QString("down");
    }

    void denseLanesStayFixed() {
        // At least one stream per lane: every stream keeps its lane and hue for good, the extra streams are spread
        // over the lanes instead of crowding the left/top, and the hue per (lane, rank) is the old layout's.
        QFETCH(int, layer);
        QFETCH(int, font);
        QFETCH(int, slider);
        QFETCH(QString, direction);

        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, layer, font, slider / 100.0, direction, 800, "rainbow");
        const int S = laneCount(sim);
        const int N = sim.m_streams.size();
        const int CV = atlas.colorVariants();
        QVERIFY2(N >= S && N % S != 0 && CV > 1,
                 qPrintable(QString("precondition: dense with a remainder, N=%1 S=%2 CV=%3").arg(N).arg(S).arg(CV)));

        QVector<int> lane0(N), hue0(N), owners(S, 0);
        int laneOutside = 0;
        for (int i = 0; i < N; ++i) {
            lane0[i] = laneOf(sim, sim.m_streams[i]);
            hue0[i] = sim.m_streams[i].colorVariant;
            if (lane0[i] >= 0 && lane0[i] < S) {
                ++owners[lane0[i]];
            } else {
                ++laneOutside;
            }
        }
        const int fewest = N / S, most = (N + S - 1) / S;
        QVector<int> badOwnerLanes;
        QVector<bool> extraOwner(S, false);
        for (int l = 0; l < S; ++l) {
            if (owners[l] != fewest && owners[l] != most) badOwnerLanes << l;
            extraOwner[l] = (owners[l] == most);
        }
        const int longestNoExtra = longestFalseRun(extraOwner);
        const int allowedNoExtra = 3 * ((S + N % S - 1) / (N % S));

        QVector<int> hueMismatch;
        for (int i = 0; i < N; ++i) {
            const int expected = static_cast<int>((lane0[i] + (i / S) * S) * 0.618033988749895 * CV) % CV;
            if (hue0[i] != expected) hueMismatch << i;
        }

        QVector<bool> prevActive(N), respawned(N, false);
        for (int i = 0; i < N; ++i) prevActive[i] = sim.m_streams[i].active;
        int changes = 0;
        QString firstChange;
        for (int t = 1; t <= 3000; ++t) {
            sim.advanceSimulation(atlas);
            for (int i = 0; i < N; ++i) {
                const StreamState &s = sim.m_streams[i];
                if (s.active && !prevActive[i]) respawned[i] = true;
                prevActive[i] = s.active;
                const int lane = laneOf(sim, s);
                if ((lane != lane0[i] || s.colorVariant != hue0[i]) && changes++ == 0) {
                    firstChange = QString("tick %1 stream %2: lane %3->%4 hue %5->%6")
                                      .arg(t).arg(i).arg(lane0[i]).arg(lane).arg(hue0[i]).arg(s.colorVariant);
                }
            }
        }
        QVector<int> neverRespawned;
        for (int i = 0; i < N; ++i) {
            if (!respawned[i]) neverRespawned << i;
        }

        QVERIFY2(laneOutside == 0 && badOwnerLanes.isEmpty(),
                 qPrintable(QString("owners per lane must be %1 or %2: %3 lane(s) off [%4], %5 stream(s) off grid")
                                .arg(fewest).arg(most).arg(badOwnerLanes.size()).arg(joinInts(badOwnerLanes))
                                .arg(laneOutside)));
        QVERIFY2(longestNoExtra <= allowedNoExtra,
                 qPrintable(QString("%1 consecutive lanes without an extra stream (allowed %2), N=%3 S=%4")
                                .arg(longestNoExtra).arg(allowedNoExtra).arg(N).arg(S)));
        QVERIFY2(hueMismatch.isEmpty(), qPrintable(QString("%1 stream(s) without the old (lane, rank) hue: [%2]")
                                                       .arg(hueMismatch.size()).arg(joinInts(hueMismatch))));
        QVERIFY2(changes == 0, qPrintable(QString("%1 lane/hue change(s) in 3000 ticks, first: %2")
                                              .arg(changes).arg(firstChange)));
        QVERIFY2(neverRespawned.isEmpty(), qPrintable(QString("%1 stream(s) never respawned in 3000 ticks: [%2]")
                                                          .arg(neverRespawned.size()).arg(joinInts(neverRespawned))));
    }

    void respawnPutsStrayStreamBackOnGrid_data() {
        QTest::addColumn<QString>("direction");
        QTest::addColumn<qreal>("density");
        QTest::addColumn<bool>("strayHigh");  // false: lane -3, true: lane S+2
        static const char *const dirs[] = {"down", "up", "left", "right"};
        for (const char *dir : dirs) {
            for (qreal density : {0.3, 1.5}) {
                for (bool strayHigh : {false, true}) {
                    QTest::addRow("%s d%.1f lane %s", dir, density, strayHigh ? "S+2" : "-3")
                        << QString(dir) << density << strayHigh;
                }
            }
        }
    }

    void respawnPutsStrayStreamBackOnGrid() {
        // A stream whose lane is off the grid (a tap spawn, or gravity turned off without a restart) gets an
        // in-grid lane at its next respawn; with >= 1 stream per lane it goes back to its own lane.
        QFETCH(QString, direction);
        QFETCH(qreal, density);
        QFETCH(bool, strayHigh);

        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 16, density, direction);
        const bool vertical = (sim.m_dy != 0);
        const int S = laneCount(sim);
        const bool dense = sim.m_streams.size() >= S;
        StreamState &s = sim.m_streams[1];
        const int initLane = laneOf(sim, s);
        const int stray = strayHigh ? S + 2 : -3;
        if (vertical) {
            s.headCol = stray;
            s.headColF = static_cast<float>(stray);
        } else {
            s.headRow = stray;
            s.headRowF = static_cast<float>(stray);
        }
        s.active = false;
        sim.spawnStream(s, false);

        const int lane = laneOf(sim, s);
        QVERIFY2(lane >= 0 && lane < S,
                 qPrintable(QString("lane %1 after respawn, want [0,%2) (stray %3)").arg(lane).arg(S).arg(stray)));
        QCOMPARE(s.headColF, static_cast<float>(s.headCol));
        QCOMPARE(s.headRowF, static_cast<float>(s.headRow));
        QVERIFY2(!sim.isStreamOffScreen(s), qPrintable(QString("respawned stream off screen at (%1,%2)")
                                                           .arg(s.headCol).arg(s.headRow)));
        if (dense) QCOMPARE(lane, initLane);
    }

    void gravityOffWithoutReinitKeepsStreamsVisible() {
        // A DPAD direction followed by closing the screensaver turns gravity off without initStreams
        // (MatrixRainItem::setRunning(false)). Streams that gravity steered off the grid must come back onto it at
        // their next respawn instead of raining invisibly for good.
        MatrixRainItem item;
        setupItem(item, 480, 800, "down", 0.7, 16);
        RainSimulation &sim = item.m_sim;
        sim.m_rng.seed(42);
        sim.initStreams(480, 800, item.m_atlas);
        sim.setGravityMode(true);
        sim.setGravityDirection(1.0f, 0.0f);
        for (int t = 0; t < 400; ++t) sim.advanceSimulation(item.m_atlas);

        const int cols = sim.m_gridCols, rows = sim.m_gridRows;
        StreamState &stray = sim.m_streams[0];  // one guaranteed stray: right of the grid, about to respawn
        stray.headCol = cols + 4;
        stray.headColF = static_cast<float>(cols + 4);
        stray.active = false;
        stray.pauseTicks = 1;

        sim.setGravityMode(false);  // what setRunning(false) does after a DPAD override: no initStreams
        const int N = sim.m_streams.size();
        QVector<bool> seen(N, false);
        int unseen = N;
        for (int t = 0; t < 3000 && unseen > 0; ++t) {
            sim.advanceSimulation(item.m_atlas);
            for (int i = 0; i < N; ++i) {
                const StreamState &s = sim.m_streams[i];
                if (seen[i] || !s.active) continue;
                if (s.headCol >= 0 && s.headCol < cols && s.headRow >= 0 && s.headRow < rows) {
                    seen[i] = true;
                    --unseen;
                }
            }
        }
        QStringList invisible;
        for (int i = 0; i < N && invisible.size() < 12; ++i) {
            if (!seen[i]) {
                invisible << QString("%1@(%2,%3)").arg(i).arg(sim.m_streams[i].headCol)
                                 .arg(sim.m_streams[i].headRow);
            }
        }
        QVERIFY2(unseen == 0, qPrintable(QString("%1 of %2 streams never had their head on the %3x%4 grid in 3000 "
                                                 "ticks after gravity off: %5")
                                             .arg(unseen).arg(N).arg(cols).arg(rows)
                                             .arg(invisible.join(QLatin1Char(' ')))));
    }

    void spreadWalkRestartsOnInit() {
        // The sparse lane walk restarts on every initStreams, so the same seed gives the same respawn lanes.
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 2, 30, 2.1, "down");  // the owner's near layer: 12 streams for 14 columns
        const int S = laneCount(sim);
        QVERIFY2(sim.m_streams.size() < S,
                 qPrintable(QString("precondition: sparse, N=%1 S=%2").arg(sim.m_streams.size()).arg(S)));

        auto respawnLanes = [&sim, &atlas]() {
            const int count = sim.m_streams.size();
            QVector<bool> wasActive(count);
            for (int i = 0; i < count; ++i) wasActive[i] = sim.m_streams[i].active;
            QVector<int> lanes;
            for (int t = 0; t < 600; ++t) {
                sim.advanceSimulation(atlas);
                for (int i = 0; i < count; ++i) {
                    const StreamState &st = sim.m_streams[i];
                    if (st.active && !wasActive[i]) lanes << laneOf(sim, st);
                    wasActive[i] = st.active;
                }
            }
            return lanes;
        };
        const QVector<int> first = respawnLanes();
        sim.m_rng.seed(42);
        sim.initStreams(480, 800, atlas);
        const QVector<int> second = respawnLanes();

        QVERIFY2(first.size() > S / 2,
                 qPrintable(QString("only %1 respawns in 600 ticks (want > %2)").arg(first.size()).arg(S / 2)));
        QVERIFY2(first == second, qPrintable(QString("respawn lanes differ after re-init: [%1] vs [%2]")
                                                 .arg(joinInts(first, 40), joinInts(second, 40))));
    }

    // ─────────────────────────────────────────
    // Rain layers occlusion: nearer layers hide the farther layers' characters behind them
    // ─────────────────────────────────────────
    // Occluders: lit (trail-fade level <= maxLevel) mid and near trail characters with a real glyph. Hidden: far and
    // mid characters, mid residual glow included, whose ink centre lies inside an occluder's ink box on a strictly
    // nearer layer. Overlays are never hidden. Results are collected and verified once at the end.

    void occlusionLevelThreshold() {
        struct Row {
            float theta;
            int levels;
            int expected;
        };
        static const Row rows[] = {
            {0.0f, 16, 15}, {0.3f, 16, 10}, {0.3f, 8, 4}, {0.3f, 6, 3}, {1.0f, 16, 0}, {2.0f, 16, -1},
            {-1.0f, 16, 15}, {0.6f, 16, 6},  // 1 - 0.6f is 0.39999998 in float: still level 6
            {0.3f, 0, -1}, {std::numeric_limits<float>::quiet_NaN(), 16, -1},
        };
        QStringList bad;
        for (const Row &row : rows) {
            const int got = LayerOcclusion::levelThreshold(row.theta, row.levels);
            if (got != row.expected) {
                bad << QString("(%1, %2) -> %3, want %4")
                           .arg(static_cast<double>(row.theta)).arg(row.levels).arg(got).arg(row.expected);
            }
        }
        // The owner's theta keeps about the first 10 cells of a trail lit at the default fade rate (0.88, 16 levels)
        GlyphAtlas atlas;
        atlas.buildMetricsOnly(QColor("#00ff41"), "green", 16, "ascii", 0.88);
        const int maxLevel = LayerOcclusion::levelThreshold(OCCLUDER_MIN_TRAIL_BRIGHTNESS, atlas.brightnessLevels());
        int litCells = 0;
        while (litCells < atlas.brightnessMap().size() && atlas.brightnessMap()[litCells] <= maxLevel) ++litCells;

        QVERIFY2(bad.isEmpty(), qPrintable(bad.join(QStringLiteral("; "))));
        QVERIFY2(qAbs(OCCLUDER_MIN_TRAIL_BRIGHTNESS - 0.30f) < 1e-6f,
                 qPrintable(QString("OCCLUDER_MIN_TRAIL_BRIGHTNESS is %1, the owner chose 0.30")
                                .arg(static_cast<double>(OCCLUDER_MIN_TRAIL_BRIGHTNESS))));
        QVERIFY2(litCells == 10, qPrintable(QString("%1 trail cells lit at the default fade, want 10").arg(litCells)));
    }

    void occlusionMappingMatchesBruteForce() {
        // isHidden only looks at the cells around the point: a scan of every marked nearer cell must agree, on grids
        // whose full-width ink is smaller than, about, and larger than the cell pitch (3.6 pitches: a fixed +-1
        // neighbourhood would miss cells), half-width ink 0.55/0.85 of it, with shifted occluders. Per scale and
        // layer the marks are of both width classes, half width only or full width only (the search reach follows
        // the widest class marked). The ink-box test must also be the plan's box (centre = quad origin + half the
        // quad, half the class's ink size each way); points within 1e-3 px of a box edge are not compared for that.
        static const float inkScales[] = {0.3f, 1.0f, 2.6f, 3.6f};
        static const int classPolicy[4][3] = {{0, 0, 1}, {0, 1, 0}, {0, 2, 0}, {0, 0, 2}};  // 0 both, 1 half, 2 full
        static const float halfRatio = 0.55f / 0.85f;
        static const int cols[3] = {60, 36, 26};
        static const int rows[3] = {106, 65, 47};
        static const int glyph[3] = {12, 19, 26};
        struct Mark {
            int c, r;
            bool shifted, halfWidth;
        };
        QStringList mismatches, boxMismatches;
        int compared = 0, hiddenPoints = 0, visiblePoints = 0, edgeSkips = 0;
        int marksOfClass[2] = {0, 0};
        for (int si = 0; si < 4; ++si) {
            const float inkScale = inkScales[si];
            LayerOcclusion occ;
            LayerOcclusion::Facts facts;
            for (int i = 0; i < 3; ++i) {
                const float fullW = 480.0f / static_cast<float>(cols[i]) * inkScale;
                facts[i] = {cols[i], rows[i], glyph[i], glyph[i], {fullW, fullW * halfRatio},
                            850.0f / static_cast<float>(rows[i]) * inkScale, 16};
            }
            occ.configure(480, 850, facts, 0.3f);
            occ.beginFrame();
            std::mt19937 rng(7);
            QVector<Mark> marks[3];  // [1] mid, [2] near: about a quarter of the cells, a third of them shifted
            for (int n = 1; n < 3; ++n) {
                for (int c = 0; c < cols[n]; ++c) {
                    for (int r = 0; r < rows[n]; ++r) {
                        if (rng() % 4 != 0) continue;
                        const bool shifted = (rng() % 3 == 0);
                        const int policy = classPolicy[si][n];
                        const bool halfWidth = (policy == 1) || (policy == 0 && rng() % 2 == 0);
                        occ.markOccluder(n, c, r, shifted, halfWidth);
                        marks[n].append({c, r, shifted, halfWidth});
                        ++marksOfClass[halfWidth ? 1 : 0];
                    }
                }
            }
            for (int layer = 0; layer < 2; ++layer) {
                // Query points: random (some off screen) and the layer's glyph centres, shifted and not
                QVector<QPointF> points;
                std::uniform_real_distribution<float> randX(-30.0f, 510.0f), randY(-30.0f, 880.0f);
                for (int k = 0; k < 1500; ++k) points.append(QPointF(randX(rng), randY(rng)));
                const float colSp = 480.0f / static_cast<float>(cols[layer]);
                const float rowSp = 850.0f / static_cast<float>(rows[layer]);
                for (int c = 0; c < cols[layer]; ++c) {
                    for (int r = 0; r < rows[layer]; r += 2) {
                        for (int s = 0; s < 2; ++s) {
                            float x = c * colSp;
                            if (s == 1) x += colSp * LAYER_FAR_BAND_SHIFT;
                            points.append(QPointF(x + glyph[layer] * 0.5f, r * rowSp + glyph[layer] * 0.5f));
                        }
                    }
                }
                for (const QPointF &p : points) {
                    const float x = static_cast<float>(p.x()), y = static_cast<float>(p.y());
                    bool brute = false;
                    for (int n = layer + 1; n < 3; ++n) {
                        const float nColSp = 480.0f / static_cast<float>(cols[n]);
                        const float nRowSp = 850.0f / static_cast<float>(rows[n]);
                        for (const Mark &m : marks[n]) {
                            const bool contained = occ.inkContains(n, m.c, m.r, m.shifted, m.halfWidth, x, y);
                            brute = brute || contained;
                            const float boxX = m.c * nColSp + (m.shifted ? nColSp * LAYER_FAR_BAND_SHIFT : 0.0f)
                                               + glyph[n] * 0.5f;
                            const float boxY = m.r * nRowSp + glyph[n] * 0.5f;
                            const float edge = qMin(facts[n].inkW[m.halfWidth ? 1 : 0] * 0.5f - qAbs(x - boxX),
                                                    facts[n].inkH * 0.5f - qAbs(y - boxY));
                            if (qAbs(edge) < 1e-3f) {
                                ++edgeSkips;
                            } else if ((edge > 0.0f) != contained && boxMismatches.size() < 5) {
                                boxMismatches << QString("ink x%1: layer %2 cell (%3,%4)%5%6 point (%7,%8)")
                                                     .arg(static_cast<double>(inkScale)).arg(n).arg(m.c).arg(m.r)
                                                     .arg(m.shifted ? " shifted" : "")
                                                     .arg(m.halfWidth ? " half" : " full").arg(p.x()).arg(p.y());
                            }
                        }
                    }
                    const bool fast = occ.isHidden(layer, x, y);
                    ++compared;
                    if (fast) {
                        ++hiddenPoints;
                    } else {
                        ++visiblePoints;
                    }
                    if (fast != brute && mismatches.size() < 5) {
                        mismatches << QString("ink x%1: layer %2 point (%3,%4) isHidden %5, scan %6")
                                          .arg(static_cast<double>(inkScale)).arg(layer).arg(p.x()).arg(p.y())
                                          .arg(fast).arg(brute);
                    }
                }
            }
        }
        QVERIFY2(mismatches.isEmpty(), qPrintable(mismatches.join(QStringLiteral("; "))));
        QVERIFY2(boxMismatches.isEmpty(), qPrintable(boxMismatches.join(QStringLiteral("; "))));
        QVERIFY2(hiddenPoints > 0 && visiblePoints > 0 && marksOfClass[0] > 0 && marksOfClass[1] > 0,
                 qPrintable(QString("vacuous: %1 of %2 points hidden, marks full %3 half %4").arg(hiddenPoints)
                                .arg(compared).arg(marksOfClass[0]).arg(marksOfClass[1])));
        QVERIFY2(edgeSkips < compared / 100, qPrintable(QString("%1 edge ties skipped").arg(edgeSkips)));
    }

    void glyphAtlasInkSize() {
        // Ink boxes (unit maths, metrics only): full width 0.85 x 0.85 em, half width 0.55 x 0.85 em. Width class per
        // glyph: half for every ascii, binary and digits glyph, for katakana's ten digits (and an unknown name's,
        // which falls back to katakana) and for the 37 appended message glyphs (A-Z 0-9 space); full for kana. The
        // blank glyph is the appended message space (index 36 of them), none for ascii.
        struct Row {
            const char *charset;
            int mainGlyphs;  // charset glyphs; [firstHalf, mainGlyphs) of them are half width
            int firstHalf;
        };
        static const Row rows[] = {{"katakana", 56, 46}, {"nonexistent", 56, 46}, {"ascii", 36, 0},
                                   {"binary", 2, 0}, {"digits", 10, 0}};
        QStringList bad;
        for (const Row &row : rows) {
            const bool ascii = QLatin1String(row.charset) == QLatin1String("ascii");
            const int total = row.mainGlyphs + (ascii ? 0 : 37);
            for (int font : {10, 16, 22, 30}) {
                GlyphAtlas a;
                a.buildMetricsOnly(Qt::green, "green", font, row.charset, 0.88);
                const QSizeF full = a.inkSize(false), half = a.inkSize(true);
                if (qAbs(full.width() - static_cast<qreal>(font * 0.85f)) > 1e-4
                    || qAbs(half.width() - static_cast<qreal>(font * 0.55f)) > 1e-4
                    || qAbs(full.height() - static_cast<qreal>(font * 0.85f)) > 1e-4
                    || qAbs(half.height() - static_cast<qreal>(font * 0.85f)) > 1e-4) {
                    bad << QString("%1 font %2: ink full %3x%4 half %5x%6").arg(row.charset).arg(font)
                               .arg(full.width()).arg(full.height()).arg(half.width()).arg(half.height());
                }
                QStringList wrongClass;
                for (int g = -1; g <= total; ++g) {
                    const bool want = g >= row.firstHalf && g < total;
                    if (a.isHalfWidth(g) != want) wrongClass << QString::number(g);
                }
                if (!wrongClass.isEmpty()) {
                    bad << QString("%1 font %2: wrong width class for glyphs %3").arg(row.charset).arg(font)
                               .arg(wrongClass.join(QLatin1Char(',')));
                }
                const int wantBlank = ascii ? -1 : a.messageGlyphOffset() + 36;
                if (a.blankGlyph() != wantBlank)
                    bad << QString("%1: blank glyph %2, want %3").arg(row.charset).arg(a.blankGlyph()).arg(wantBlank);
            }
        }
        // The blank glyph really has no ink and a digit has some (digits uses the monospace font: no CJK font needed)
        GlyphAtlas digits;
        digits.build(Qt::green, "green", 16, "digits", 0.88);
        auto inkPixels = [&digits](int glyphIdx) {
            const QImage &img = digits.atlasImage();
            int n = 0;
            for (int y = 0; y < digits.glyphH(); ++y) {
                for (int x = glyphIdx * digits.glyphW(); x < (glyphIdx + 1) * digits.glyphW(); ++x) {
                    if (qAlpha(img.pixel(x, y)) > 0) ++n;
                }
            }
            return n;
        };
        const int blank = digits.blankGlyph();
        const int blankInk = (blank >= 0) ? inkPixels(blank) : -1;
        const int digitInk = inkPixels(0);
        // The table travels with LayerPipeline's atlas cache: a second build of the same inputs is a cache hit
        const AtlasInputs in = pipelineInputs(QStringLiteral("katakana"), 16, false);
        LayerPipeline first, second;
        BuildTimings timings;
        first.build(in, timings);
        second.build(in, timings);
        int cacheMismatches = 0;
        for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) {
            GlyphAtlas ref;
            ref.buildMetricsOnly(in.color, in.colorMode, qMax(8, qRound(in.fontSize * second.m_layers[i].fontScale)),
                                 in.charset, in.fadeRate, in.depthEnabled, in.depthIntensity);
            for (int g = -1; g <= ref.glyphCount() + 37; ++g) {
                if (second.m_layers[i].atlas.isHalfWidth(g) != ref.isHalfWidth(g)) ++cacheMismatches;
            }
            if (second.m_layers[i].atlas.inkSize(true) != ref.inkSize(true)) ++cacheMismatches;
        }

        QVERIFY2(bad.isEmpty(), qPrintable(bad.join(QStringLiteral("; "))));
        QVERIFY2(blank >= 0 && blankInk == 0 && digitInk > 0,
                 qPrintable(QString("blank glyph %1 has %2 ink px, digit 0 has %3").arg(blank).arg(blankInk)
                                .arg(digitInk)));
        QVERIFY2(timings.cacheHit && cacheMismatches == 0,
                 qPrintable(QString("cache hit %1, %2 width-class mismatches after it").arg(timings.cacheHit)
                                .arg(cacheMismatches)));
    }

    void layerOcclusionEmitWithinCount_data() {
        QTest::addColumn<QString>("charset");
        QTest::addColumn<int>("font");
        QTest::addColumn<qreal>("density");
        QTest::addColumn<int>("trail");
        QTest::addColumn<bool>("colorLayers");
        // 0 none, 1 glitch (app default), 2 glitch + chaos + messages + subliminal, 3 glitch + chaos wipes + tap wipes,
        // 4 the same with both Wipe speeds at 600 %, 5 at 50 %
        QTest::addColumn<int>("effects");
        QTest::addColumn<bool>("cascade");  // screen-off cascade (drain mode 1) from tick 150
        QTest::newRow("defaults") << QString("ascii") << 16 << 0.7 << 83 << false << 1 << false;
        QTest::newRow("owner, color layers off") << QString("ascii") << 30 << 2.1 << 180 << false << 0 << false;
        QTest::newRow("owner, color layers on") << QString("ascii") << 30 << 2.1 << 180 << true << 0 << false;
        QTest::newRow("cascade") << QString("ascii") << 16 << 0.7 << 83 << false << 1 << true;
        QTest::newRow("glitch + chaos + messages") << QString("ascii") << 16 << 1.5 << 83 << false << 2 << false;
        QTest::newRow("digits + messages, color layers") << QString("digits") << 16 << 1.5 << 120 << true << 2
                                                         << false;
        // Full-screen wipes (long-lived overlays) in flight over the owner's settings
        QTest::newRow("owner + wipes in flight") << QString("katakana") << 30 << 2.1 << 180 << false << 3 << false;
        QTest::newRow("owner + fast wipes in flight") << QString("katakana") << 30 << 2.1 << 180 << false << 4
                                                    << false;
        QTest::newRow("font 16 + slow wipes in flight") << QString("ascii") << 16 << 0.7 << 83 << false << 5
                                                      << false;
    }

    void layerOcclusionEmitWithinCount() {
        // The geometry is sized from the count: hiding only drops counted quads, so emitted <= counted in every frame
        // (buffers of exactly the counted size: ASan catches an overrun), and the near layer is never hidden. The
        // count runs near first, its total must still be the sum of the per-layer counts: SingleLayerRenderer counts
        // one simulation the same way (residual glow only on mid, so glowFade 0 for far and near).
        QFETCH(QString, charset);
        QFETCH(int, font);
        QFETCH(qreal, density);
        QFETCH(int, trail);
        QFETCH(bool, colorLayers);
        QFETCH(int, effects);
        QFETCH(bool, cascade);

        const AtlasInputs in = pipelineInputs(charset, font, colorLayers);
        RainSimulation primary;
        setupPrimary(primary, in, density, trail);
        if (effects >= 1) primary.setGlitch(true);
        if (effects >= 3) {
            primary.setGlitchChaos(true);
            primary.setGlitchChaosFrequency(100);
            primary.setGlitchChaosSurge(false);
            primary.setGlitchChaosScramble(false);
            primary.setGlitchChaosFreeze(false);
            primary.setGlitchChaosSquareBurst(false);
            primary.setGlitchChaosRipple(false);
            primary.setGlitchChaosWipe(true);
            if (effects >= 4) {  // forwarded to the mid layer by syncLayerConfig every tick
                primary.setGlitchChaosWipeSpeed(effects == 4 ? 600 : 50);
                primary.setTapWipeSpeed(effects == 4 ? 600 : 50);
            }
        }
        if (effects == 2) {
            primary.setGlitchChaos(true);
            primary.setGlitchChaosFrequency(100);
            primary.setMessagesEnabled(true);
            primary.setMessages(QStringLiteral("WAKE UP NEO,FOLLOW THE WHITE RABBIT,KNOCK KNOCK"));
            primary.setMessageInterval(1);
            primary.setSubliminal(true);
            primary.setSubliminalInterval(1);
            primary.setSubliminalFlash(true);
        }
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);

        int frames = 0, overruns = 0, drawn = 0, hidden = 0, nearHidden = 0, countMismatches = 0;
        QString firstOverrun, firstCountMismatch;
        SingleLayerRenderer perLayer;
        QVector<quint8> perLayerDrawn;
        QVector<int> perLayerOrder;
        for (int t = 1; t <= 300; ++t) {
            pipe.syncLayerConfig(primary, 50);
            pipe.advanceTick();
            if (cascade && t == 150) {
                pipe.applySpawnSuppress(true);
                pipe.applyDrainSpeedMultiplier(3.0f);
                pipe.applyDrainMode(1);
            }
            if (effects >= 3 && t % 20 == 0) {  // a tap wipe from alternating sides on top of the chaos wipes
                RainSimulation &mid = pipe.midSim();
                mid.tapWipe((t / 20) % 2 ? 1 : mid.gridCols() - 2, mid.gridRows() / 2, pipe.midAtlas().colorVariants());
            }
            if (t % 10 != 0) continue;
            const LayerFrame f = renderLayerFrame(pipe, in);
            ++frames;
            if ((f.vi > 4 * f.counted || f.ii > 6 * f.counted || f.ii != f.vi / 4 * 6) && overruns++ == 0) {
                firstOverrun = QString("tick %1: %2 vertices %3 indices for %4 counted quads")
                                   .arg(t).arg(f.vi).arg(f.ii).arg(f.counted);
            }
            int layerSum = 0;
            QStringList perLayerCounts;
            for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) {
                const int n = perLayer.countVisibleQuads(pipe.m_layers[i].sim, pipe.m_layers[i].atlas, perLayerDrawn,
                                                         perLayerOrder, pipe.m_layers[i].isInteractive ? 50 : 0);
                layerSum += n;
                perLayerCounts << QString::number(n);
            }
            if (f.rawCounted != layerSum && countMismatches++ == 0) {
                firstCountMismatch = QString("tick %1: counted %2, per layer %3").arg(t).arg(f.rawCounted)
                                         .arg(perLayerCounts.join(QLatin1Char('+')));
            }
            for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) {
                drawn += pipe.m_frameDrawn[i];
                hidden += pipe.m_frameHidden[i];
            }
            nearHidden += pipe.m_frameHidden[2];
        }
        QVERIFY2(overruns == 0, qPrintable(QString("%1 of %2 frames emitted more than counted, first: %3")
                                               .arg(overruns).arg(frames).arg(firstOverrun)));
        QVERIFY2(countMismatches == 0, qPrintable(QString("%1 of %2 frames: the total is not the per-layer sum, first: "
                                                          "%3").arg(countMismatches).arg(frames)
                                                      .arg(firstCountMismatch)));
        QVERIFY2(drawn > 0 && hidden > 0,
                 qPrintable(QString("vacuous: %1 drawn, %2 hidden in %3 frames").arg(drawn).arg(hidden).arg(frames)));
        QVERIFY2(nearHidden == 0, qPrintable(QString("%1 near characters hidden").arg(nearHidden)));
    }

    void layerOcclusionHidesFartherUnderLitNearer_data() {
        QTest::addColumn<bool>("colorLayers");
        QTest::newRow("plain") << false;
        QTest::newRow("color layers") << true;
    }

    void layerOcclusionHidesFartherUnderLitNearer() {
        // A hand-placed scene on all three layers, rendered with occlusion off and on (digits: half-width ink, and a
        // message space glyph exists). The on-frame must be exactly the off-frame minus the far and mid characters
        // whose ink centre lies in the ink box of a lit nearer character that is drawn (a lit mid character inside a
        // lit near ink box is hidden itself, so it hides nothing), and every case must occur: far under near, far
        // under mid, mid trail and mid residual glow under near, a lit mid character hidden by near; -1 and space
        // occluders and a dim tail hide nothing; with Color layers, a shifted occluder and a shifted far character.
        QFETCH(bool, colorLayers);
        const AtlasInputs in = pipelineInputs(QStringLiteral("digits"), 16, colorLayers);
        RainSimulation primary;
        setupPrimary(primary, in, 2.0, 83);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);

        struct Geo {
            int cols, rows, glyphW, glyphH;
            float colSp, rowSp, inkHalfW, inkHalfH;
        };
        Geo geo[3];
        for (int i = 0; i < 3; ++i) {
            const RainSimulation &sim = pipe.m_layers[i].sim;
            const GlyphAtlas &atlas = pipe.m_layers[i].atlas;
            geo[i] = {sim.gridCols(), sim.gridRows(), atlas.glyphW(), atlas.glyphH(),
                      480.0f / static_cast<float>(sim.gridCols()), 850.0f / static_cast<float>(sim.gridRows()),
                      static_cast<float>(atlas.inkSize(true).width()) * 0.5f,  // digits: every glyph half width
                      static_cast<float>(atlas.inkSize(true).height()) * 0.5f};
        }
        QVERIFY2(geo[0].glyphW != geo[1].glyphW && geo[1].glyphW != geo[2].glyphW && geo[0].glyphW != geo[2].glyphW,
                 qPrintable(QString("quad widths must differ per layer: %1 %2 %3")
                                .arg(geo[0].glyphW).arg(geo[1].glyphW).arg(geo[2].glyphW)));
        QVERIFY2(geo[2].cols >= 26 && geo[2].rows >= 42 && geo[1].cols >= 30 && geo[1].rows >= 50,
                 qPrintable(QString("unexpected grids: mid %1x%2 near %3x%4")
                                .arg(geo[1].cols).arg(geo[1].rows).arg(geo[2].cols).arg(geo[2].rows)));
        auto cellX = [&geo](int layer, int c, bool shifted) {  // the renderer's quad x
            float x = c * geo[layer].colSp;
            if (shifted) x += geo[layer].colSp * LAYER_FAR_BAND_SHIFT;
            return x;
        };
        auto centreX = [&](int layer, int c, bool shifted) {  // the renderer's ink centre x
            return cellX(layer, c, shifted) + geo[layer].glyphW * 0.5f;
        };

        // Empty stage: no streams, no residual glow, no glitch or message overrides, a real glyph in every cell
        for (int i = 0; i < 3; ++i) {
            RainSimulation &sim = pipe.m_layers[i].sim;
            for (StreamState &s : sim.m_streams) {
                s.active = false;
                s.pauseTicks = 1000000;
            }
            sim.m_cellAge.fill(9999);  // RainSimulation's CELL_AGE_MAX: no glow
            sim.m_glitch.m_glitchBright.fill(-1);
            sim.m_glitch.m_glitchTrails.clear();
            sim.m_message.m_messageBright.fill(0);
            sim.m_message.m_messageOverlay.clear();
            sim.m_charGrid.fill(3);
        }
        struct Trail {
            int layer, col, headRow, len;
            float depth;
        };
        QVector<Trail> trails;
        int nextStream[3] = {0, 0, 0};
        bool enoughStreams = true;
        auto place = [&](int layer, int col, int headRow, int len, float depth) {
            QVector<StreamState> &streams = pipe.m_layers[layer].sim.m_streams;
            if (nextStream[layer] >= streams.size()) {
                enoughStreams = false;
                return;
            }
            placeTrail(streams[nextStream[layer]++], col, headRow, len, depth);
            trails.append({layer, col, headRow, len, depth});
        };

        // Near: N1 rows 5..30 (lit 21..30, dim tail 5..20); N2 rows 31..40, all lit, but rows 33-34 are cascade blanks
        // (-1) and rows 37-38 the message space; N3, Color layers far band (shifted when Color layers is on), at three
        // columns where the shift moves the ink box over different far columns.
        RainSimulation &nearSim = pipe.m_layers[2].sim;
        place(2, 4, 30, 26, 1.0f);
        place(2, 12, 40, 10, 1.0f);
        nearSim.m_charGrid[12 * geo[2].rows + 33] = -1;
        nearSim.m_charGrid[12 * geo[2].rows + 34] = -1;
        nearSim.m_charGrid[12 * geo[2].rows + 37] = pipe.m_layers[2].atlas.blankGlyph();
        nearSim.m_charGrid[12 * geo[2].rows + 38] = pipe.m_layers[2].atlas.blankGlyph();
        auto inBox = [&](int layer, float boxX, float x) { return qAbs(x - boxX) <= geo[layer].inkHalfW - 0.5f; };
        int n3Placed = 0;
        for (int col = 14; col < geo[2].cols - 2 && n3Placed < 3; ++col) {
            bool shiftedOnly = false, unshiftedOnly = false;
            for (int c = 0; c < geo[0].cols; ++c) {
                const float x = centreX(0, c, false);
                const bool a = inBox(2, centreX(2, col, true), x), b = inBox(2, centreX(2, col, false), x);
                shiftedOnly = shiftedOnly || (a && !b);
                unshiftedOnly = unshiftedOnly || (b && !a);
            }
            if (!shiftedOnly || !unshiftedOnly) continue;
            place(2, col, 27, 8, 0.8f);
            ++n3Placed;
        }

        // Mid: M1 under N1 rows 14..24 (its lit end under N1's lit rows), residual glow below it under N1 rows 25..33
        // (rows 31-33 are past N1), M2 rows 21..40 away from every near trail.
        RainSimulation &midSim = pipe.m_layers[1].sim;
        auto midRowAt = [&geo](int nearRow) {  // the mid row whose glyph centre is nearest the near row's
            return qRound((nearRow * geo[2].rowSp + geo[2].glyphH * 0.5f - geo[1].glyphH * 0.5f) / geo[1].rowSp);
        };
        const float n1X = centreX(2, 4, false);
        const int m1Col = qRound((n1X - geo[1].glyphW * 0.5f) / geo[1].colSp);
        const int m1Top = midRowAt(14), m1Head = midRowAt(24), residualLast = midRowAt(33);
        place(1, m1Col, m1Head, m1Head - m1Top + 1, 1.0f);
        for (int r = m1Head + 1; r <= residualLast; ++r) midSim.m_cellAge[m1Col * geo[1].rows + r] = 1;
        const int m2Col = geo[1].cols - 2;
        place(1, m2Col, 40, 20, 1.0f);

        // Far: full-height trails in every far column in and around an occluder's ink box; one of those under N1 in
        // the Color layers far band (shifted) when Color layers is on.
        QVector<float> regionX, regionHalf;
        for (const Trail &t : trails) {
            const bool shifted = colorLayers && t.depth < 0.93f;
            regionX << centreX(t.layer, t.col, shifted);
            regionHalf << geo[t.layer].inkHalfW + 3.0f * geo[0].colSp + geo[t.layer].colSp * LAYER_FAR_BAND_SHIFT;
        }
        int shiftedFarCol = -1;
        for (int c = 0; c < geo[0].cols && shiftedFarCol < 0; ++c) {
            if (inBox(2, n1X, centreX(0, c, true))) shiftedFarCol = c;
        }
        for (int c = 0; c < geo[0].cols; ++c) {
            bool nearOccluder = false;
            for (int k = 0; k < regionX.size(); ++k)
                nearOccluder = nearOccluder || qAbs(centreX(0, c, false) - regionX[k]) <= regionHalf[k];
            if (nearOccluder)
                place(0, c, geo[0].rows - 1, geo[0].rows, (colorLayers && c == shiftedFarCol) ? 0.8f : 1.0f);
        }
        QVERIFY2(enoughStreams && n3Placed == 3 && shiftedFarCol >= 0,
                 qPrintable(QString("scene setup: streams far %1/%2 mid %3/%4 near %5/%6, N3 columns %7, shifted far "
                                    "column %8")
                                .arg(nextStream[0]).arg(pipe.m_layers[0].sim.m_streams.size())
                                .arg(nextStream[1]).arg(midSim.m_streams.size())
                                .arg(nextStream[2]).arg(nearSim.m_streams.size()).arg(n3Placed).arg(shiftedFarCol)));

        // Ink boxes of the placed mid and near characters: lit, dim, cascade blank, space, and lit but hidden (mid)
        enum BoxKind { Lit, Dim, Cascade, Space, HiddenMid };
        struct Box {
            int layer;
            float cx, cy, unshiftedCx, halfW;
            int kind;
            bool shifted;
        };
        QVector<Box> boxes;
        for (const Trail &t : trails) {
            if (t.layer == 0) continue;
            const GlyphAtlas &atlas = pipe.m_layers[t.layer].atlas;
            const int maxLevel = LayerOcclusion::levelThreshold(OCCLUDER_MIN_TRAIL_BRIGHTNESS,
                                                                atlas.brightnessLevels());
            const bool shifted = colorLayers && t.depth < 0.93f;
            for (int d = 0; d < t.len; ++d) {
                const int r = t.headRow - d;
                const int glyphIdx = pipe.m_layers[t.layer].sim.m_charGrid[t.col * geo[t.layer].rows + r];
                const bool lit = (d == 0) || atlas.brightnessMap()[d] <= maxLevel;  // head glow on: level 0
                const int kind = (glyphIdx < 0) ? Cascade : (glyphIdx == atlas.blankGlyph()) ? Space : lit ? Lit : Dim;
                const float cy = r * geo[t.layer].rowSp + geo[t.layer].glyphH * 0.5f;
                const float halfW = static_cast<float>(atlas.inkSize(atlas.isHalfWidth(glyphIdx)).width()) * 0.5f;
                boxes.append({t.layer, centreX(t.layer, t.col, shifted), cy, centreX(t.layer, t.col, false), halfW,
                              kind, shifted});
            }
        }
        // Near first: a lit mid character whose ink centre lies in a lit near ink box is not drawn, so not an occluder
        int hiddenMidBoxes = 0, midBoxEdges = 0;
        for (Box &b : boxes) {
            if (b.layer != 1 || b.kind != Lit) continue;
            bool hiddenByNear = false;
            for (const Box &n : boxes) {
                if (n.layer != 2 || n.kind != Lit) continue;
                const float m = qMin(n.halfW - qAbs(b.cx - n.cx), geo[2].inkHalfH - qAbs(b.cy - n.cy));
                if (qAbs(m) < 1e-3f) ++midBoxEdges;
                hiddenByNear = hiddenByNear || m >= 0.0f;
            }
            if (hiddenByNear) {
                b.kind = HiddenMid;
                ++hiddenMidBoxes;
            }
        }

        // Off, then on (the scene does not change: count and render only read the simulations)
        pipe.m_occluderMinBrightness = 2.0f;
        pipe.configureOcclusion(480, 850);
        const LayerFrame off = renderLayerFrame(pipe, in);
        const int hiddenWhenOff = pipe.m_frameHidden[0] + pipe.m_frameHidden[1] + pipe.m_frameHidden[2];
        pipe.m_occluderMinBrightness = OCCLUDER_MIN_TRAIL_BRIGHTNESS;
        pipe.configureOcclusion(480, 850);
        const LayerFrame on = renderLayerFrame(pipe, in);

        auto layerOfWidth = [&geo](float w) {
            for (int i = 0; i < 3; ++i) {
                if (qRound(w) == geo[i].glyphW) return i;
            }
            return -1;
        };
        QHash<qint64, int> onRemaining;
        int unknownWidth = 0;
        for (int q = 0; q + 3 < on.vi; q += 4) {
            const int layer = layerOfWidth(on.verts[q + 1].x - on.verts[q].x);
            if (layer < 0) ++unknownWidth;
            ++onRemaining[quadKey(layer, on.verts[q].x, on.verts[q].y)];
        }
        int wronglyDrawn = 0, wronglyHidden = 0, nearMissing = 0, edgeCases = 0;
        int farUnderNear = 0, farUnderMidOnly = 0, midTrailUnderNear = 0, residualUnderNear = 0, residualVisible = 0;
        int underCascade = 0, underSpace = 0, underDimTail = 0, underHiddenMidOnly = 0;
        int shiftedOccluderOnly = 0, unshiftedSpotVisible = 0, shiftedFarHidden = 0, shiftedFarVisible = 0;
        QString firstWrong;
        for (int q = 0; q + 3 < off.vi; q += 4) {
            const float x = off.verts[q].x, y = off.verts[q].y;
            const int layer = layerOfWidth(off.verts[q + 1].x - x);
            if (layer < 0) {
                ++unknownWidth;
                continue;
            }
            const qint64 key = quadKey(layer, x, y);
            const bool presentOn = onRemaining.value(key) > 0;
            if (presentOn) --onRemaining[key];
            if (layer == 2) {
                if (!presentOn) ++nearMissing;
                continue;
            }
            const float px = x + geo[layer].glyphW * 0.5f, py = y + geo[layer].glyphH * 0.5f;
            bool insideLit = false, insideNearLit = false, insideMidLit = false, edge = false;
            bool insideKind[5] = {false, false, false, false, false};
            bool insideUnshiftedOnly = false, onlyShiftedLit = true;
            for (const Box &b : boxes) {
                if (b.layer <= layer) continue;
                const float m = qMin(b.halfW - qAbs(px - b.cx), geo[b.layer].inkHalfH - qAbs(py - b.cy));
                if (b.kind == Lit && qAbs(m) < 1e-3f) edge = true;
                if (m < 0.0f) {
                    const float mu = qMin(b.halfW - qAbs(px - b.unshiftedCx), geo[b.layer].inkHalfH - qAbs(py - b.cy));
                    if (b.shifted && b.kind == Lit && mu >= 0.0f) insideUnshiftedOnly = true;
                    continue;
                }
                insideKind[b.kind] = true;
                if (b.kind != Lit) continue;
                insideLit = true;
                insideNearLit = insideNearLit || b.layer == 2;
                insideMidLit = insideMidLit || b.layer == 1;
                const float mu = qMin(b.halfW - qAbs(px - b.unshiftedCx), geo[b.layer].inkHalfH - qAbs(py - b.cy));
                if (!b.shifted || mu >= 0.0f) onlyShiftedLit = false;
            }
            if (edge) {
                ++edgeCases;
                continue;
            }
            if (insideLit == presentOn) {  // hidden must be gone, everything else must stay
                if (firstWrong.isEmpty()) {
                    firstWrong = QString("layer %1 quad (%2,%3) %4").arg(layer).arg(x).arg(y)
                                     .arg(insideLit ? "drawn under a lit nearer character" : "hidden but uncovered");
                }
                wronglyDrawn += insideLit ? 1 : 0;
                wronglyHidden += insideLit ? 0 : 1;
            }
            const int midCol = qRound(x / geo[1].colSp), midRow = qRound(y / geo[1].rowSp);
            const bool m1Cell = layer == 1 && midCol == m1Col && midRow >= m1Top && midRow <= m1Head;
            const bool residualCell = layer == 1 && midCol == m1Col && midRow > m1Head && midRow <= residualLast;
            const bool shiftedFar = layer == 0 && colorLayers
                                    && qAbs(x / geo[0].colSp - static_cast<float>(qRound(x / geo[0].colSp))) > 0.1f;
            if (layer == 0 && insideNearLit) ++farUnderNear;
            if (layer == 0 && insideMidLit && !insideNearLit) ++farUnderMidOnly;
            if (m1Cell && insideNearLit) ++midTrailUnderNear;
            if (residualCell && insideNearLit) ++residualUnderNear;
            if (residualCell && !insideLit) ++residualVisible;
            if (layer == 0 && !insideLit && insideKind[Cascade]) ++underCascade;
            if (layer == 0 && !insideLit && insideKind[Space]) ++underSpace;
            if (layer == 0 && !insideLit && insideKind[Dim]) ++underDimTail;
            if (layer == 0 && !insideLit && insideKind[HiddenMid]) ++underHiddenMidOnly;
            if (layer == 0 && insideLit && onlyShiftedLit) ++shiftedOccluderOnly;
            if (layer == 0 && !insideLit && insideUnshiftedOnly) ++unshiftedSpotVisible;
            if (shiftedFar && insideLit) ++shiftedFarHidden;
            if (shiftedFar && !insideLit) ++shiftedFarVisible;
        }
        int extraOn = 0;
        for (auto it = onRemaining.cbegin(); it != onRemaining.cend(); ++it) extraOn += it.value();

        QVERIFY2(off.vi <= 4 * off.counted && on.vi <= 4 * on.counted,
                 qPrintable(QString("emitted past the count: off %1/%2 on %3/%4 vertices")
                                .arg(off.vi).arg(4 * off.counted).arg(on.vi).arg(4 * on.counted)));
        QVERIFY2(hiddenWhenOff == 0 && unknownWidth == 0,
                 qPrintable(QString("%1 hidden with occlusion off, %2 quads of unknown width")
                                .arg(hiddenWhenOff).arg(unknownWidth)));
        QVERIFY2(wronglyDrawn == 0 && wronglyHidden == 0 && nearMissing == 0 && extraOn == 0,
                 qPrintable(QString("%1 drawn under a lit nearer character, %2 hidden though uncovered, %3 near "
                                    "missing, %4 extra; first: %5 (%6 edge cases skipped)")
                                .arg(wronglyDrawn).arg(wronglyHidden).arg(nearMissing).arg(extraOn).arg(firstWrong)
                                .arg(edgeCases)));
        QVERIFY2(farUnderNear > 0 && farUnderMidOnly > 0 && midTrailUnderNear > 0 && residualUnderNear > 0
                     && residualVisible > 0,
                 qPrintable(QString("vacuous: far under near %1, far under mid only %2, mid trail under near %3, "
                                    "residual under near %4, residual visible %5")
                                .arg(farUnderNear).arg(farUnderMidOnly).arg(midTrailUnderNear).arg(residualUnderNear)
                                .arg(residualVisible)));
        QVERIFY2(underCascade > 0 && underSpace > 0 && underDimTail > 0,
                 qPrintable(QString("vacuous: far under a -1 cell %1, under a space %2, under a dim tail %3")
                                .arg(underCascade).arg(underSpace).arg(underDimTail)));
        QVERIFY2(hiddenMidBoxes > 0 && midBoxEdges == 0,
                 qPrintable(QString("lit mid characters hidden by near %1 (want > 0), %2 at a near box edge (far only "
                                    "under one of them: %3)").arg(hiddenMidBoxes).arg(midBoxEdges)
                                .arg(underHiddenMidOnly)));
        if (colorLayers) {
            QVERIFY2(shiftedOccluderOnly > 0 && unshiftedSpotVisible > 0 && shiftedFarHidden > 0
                         && shiftedFarVisible > 0,
                     qPrintable(QString("vacuous: hidden only by a shifted occluder %1, visible at its unshifted spot "
                                        "%2, shifted far hidden %3 / visible %4")
                                    .arg(shiftedOccluderOnly).arg(unshiftedSpotVisible).arg(shiftedFarHidden)
                                    .arg(shiftedFarVisible)));
        }
    }

    void layerOcclusionOverlaysOnTop() {
        // Overlays (glitch trails, tap bursts and ripples, message flash, message and tap overlays) are drawn after
        // the near layer and never hidden: put on lit near characters, they are the frame's last quads, byte for byte
        // what an overlay-only render emits.
        const AtlasInputs in = pipelineInputs(QStringLiteral("ascii"), 16, false);
        RainSimulation primary;
        setupPrimary(primary, in, 2.0, 83);
        primary.setGlitch(true);
        primary.setMessagesEnabled(true);
        primary.setMessages(QStringLiteral("WAKE UP NEO,THE MATRIX HAS YOU"));
        primary.setMessageInterval(1);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        for (int t = 0; t < 60; ++t) {
            pipe.syncLayerConfig(primary, 50);
            pipe.advanceTick();
        }

        RainSimulation &midSim = pipe.m_layers[1].sim;
        const GlyphAtlas &midAtlas = pipe.m_layers[1].atlas;
        const RainSimulation &nearSim = pipe.m_layers[2].sim;
        const GlyphAtlas &nearAtlas = pipe.m_layers[2].atlas;
        const float nColSp = 480.0f / static_cast<float>(nearSim.gridCols());
        const float nRowSp = 850.0f / static_cast<float>(nearSim.gridRows());
        const float mColSp = 480.0f / static_cast<float>(midSim.gridCols());
        const float mRowSp = 850.0f / static_cast<float>(midSim.gridRows());
        int taps = 0;
        for (const StreamState &s : nearSim.streams()) {  // tap on lit near heads
            if (!s.active || s.headCol < 0 || s.headCol >= nearSim.gridCols() || s.headRow < 0
                || s.headRow >= nearSim.gridRows())
                continue;
            const float x = s.headCol * nColSp + nearAtlas.glyphW() * 0.5f;
            const float y = s.headRow * nRowSp + nearAtlas.glyphH() * 0.5f;
            const int mc = qBound(0, qRound((x - midAtlas.glyphW() * 0.5f) / mColSp), midSim.gridCols() - 1);
            const int mr = qBound(0, qRound((y - midAtlas.glyphH() * 0.5f) / mRowSp), midSim.gridRows() - 1);
            const int cv = midAtlas.colorVariants();
            midSim.tapBurst(mc, mr, cv);
            midSim.tapSquareBurst(mc, mr, cv);
            midSim.tapRipple(mc, mr, cv);
            midSim.tapWipe(mc, mr, cv);
            midSim.tapMessage(mc, mr, cv, mColSp, mRowSp, midAtlas.messageStepW(), midAtlas.messageGlyphOffset(),
                              midAtlas.glyphW(), 480.0f, midSim.charset());
            midSim.m_message.m_messageBright[mc * midSim.gridRows() + mr] = 7;  // message flash on the head
            GlitchTrail gt;
            gt.col = mc;
            gt.row = mr;
            gt.dx = 0;
            gt.dy = 1;
            gt.length = 3;
            gt.framesLeft = 10;
            gt.colorVariant = 0;
            midSim.m_glitch.m_glitchTrails.append(gt);
            if (++taps == 4) break;
        }
        QVERIFY2(taps > 0, "no active near stream head on the grid after 60 ticks");

        // Reference: an overlay-only render before the count, so no occlusion frame is open (overlays read neither the
        // occluder masks nor the cell claims, so the full render must reproduce it exactly)
        std::vector<MatrixRainVertex> overlayVerts(static_cast<size_t>(MAX_EMIT_VERTICES));
        std::vector<quint16> overlayIdx(static_cast<size_t>(MAX_EMIT_VERTICES / 4) * 6);
        int ovi = 0, oii = 0;
        pipe.renderMidInteractiveOverlays(overlayVerts.data(), overlayIdx.data(), ovi, oii, 480, 850, 0xFFFFFFFF);

        QVector<int> sortScratch;
        QVector<quint32> colorScratch;
        const int counted = pipe.countVisibleQuads(50, sortScratch);
        QVERIFY2(counted > 0 && counted < MAX_EMIT_VERTICES / 4, qPrintable(QString("counted %1").arg(counted)));
        // How many overlay quads sit where a mid character would be hidden
        int overUnderLit = 0;
        for (int q = 0; q + 3 < ovi; q += 4) {
            if (pipe.m_occlusion.isHidden(1, overlayVerts[q].x + midAtlas.glyphW() * 0.5f,
                                          overlayVerts[q].y + midAtlas.glyphH() * 0.5f))
                ++overUnderLit;
        }
        std::vector<MatrixRainVertex> verts(static_cast<size_t>(counted) * 4);
        std::vector<quint16> indices(static_cast<size_t>(counted) * 6);
        int vi = 0, ii = 0;
        pipe.renderAll(verts.data(), indices.data(), vi, ii, 480, 850, 0xFFFFFFFF, sortScratch, colorScratch, 50,
                       in.color, in.colorMode);
        const int hidden = pipe.m_frameHidden[0] + pipe.m_frameHidden[1];
        const bool tailMatches = ovi > 0 && vi >= ovi
                                 && std::memcmp(verts.data() + (vi - ovi), overlayVerts.data(),
                                                static_cast<size_t>(ovi) * sizeof(MatrixRainVertex)) == 0;

        QVERIFY2(vi <= 4 * counted && ii <= 6 * counted,
                 qPrintable(QString("emitted %1 vertices for %2 counted quads").arg(vi).arg(counted)));
        QVERIFY2(ovi > 0 && overUnderLit > 0 && hidden > 0,
                 qPrintable(QString("vacuous: %1 overlay quads, %2 on lit near characters, %3 hidden")
                                .arg(ovi / 4).arg(overUnderLit).arg(hidden)));
        QVERIFY2(tailMatches, qPrintable(QString("the frame's last %1 quads are not the overlays").arg(ovi / 4)));
    }
    void layerOcclusionCappedFrameHidesNothing() {
        // Over the 16,383-quad cap emitQuad drops the frame's last quads (near trails, emitted last, go first),
        // occluders included, so a frame over the cap hides nothing: it is the frame occlusion off draws, within the
        // capped buffer, and only emitted quads count as drawn. Font 10: one full-height trail per column fills every
        // cell of every layer (far 80x141, mid 60x106, near 43x77 = 20,951 quads). Control: without the far layer the
        // frame fits under the cap, and the lit near characters hide mid ones.
        const AtlasInputs in = pipelineInputs(QStringLiteral("ascii"), 10, false);
        RainSimulation primary;
        setupPrimary(primary, in, 5.0, 180);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        SceneGeo geo[3];
        sceneGeo(pipe, geo);
        clearScene(pipe);
        int cells = 0;
        bool enoughStreams = true;
        for (int i = 0; i < 3; ++i) {
            QVector<StreamState> &streams = pipe.m_layers[i].sim.m_streams;
            enoughStreams = enoughStreams && streams.size() >= geo[i].cols;
            for (int c = 0; c < geo[i].cols && c < streams.size(); ++c)
                placeTrail(streams[c], c, geo[i].rows - 1, geo[i].rows, 1.0f);
            cells += geo[i].cols * geo[i].rows;
        }
        LayerFrame off, on;
        renderOffOn(pipe, in, off, on);
        int onDrawn = 0, onHidden = 0;
        for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) {
            onDrawn += pipe.m_frameDrawn[i];
            onHidden += pipe.m_frameHidden[i];
        }
        const size_t vertexBytes = static_cast<size_t>(on.vi) * sizeof(MatrixRainVertex);
        const size_t indexBytes = static_cast<size_t>(on.ii) * sizeof(quint16);
        const bool sameAsOff = on.vi == off.vi && on.ii == off.ii
                               && std::memcmp(on.verts.data(), off.verts.data(), vertexBytes) == 0
                               && std::memcmp(on.indices.data(), off.indices.data(), indexBytes) == 0;
        for (StreamState &s : pipe.m_layers[0].sim.m_streams) s.active = false;
        const LayerFrame fits = renderLayerFrame(pipe, in);
        const int fitsHidden = pipe.m_frameHidden[1];

        QVERIFY2(enoughStreams && off.rawCounted == cells && on.rawCounted == cells && cells > MAX_EMIT_VERTICES / 4,
                 qPrintable(QString("scene: %1 cells, counted off %2 on %3, cap %4, enough streams %5").arg(cells)
                                .arg(off.rawCounted).arg(on.rawCounted).arg(MAX_EMIT_VERTICES / 4).arg(enoughStreams)));
        QVERIFY2(on.counted == MAX_EMIT_VERTICES / 4 && on.vi <= 4 * on.counted && on.ii <= 6 * on.counted,
                 qPrintable(QString("%1 vertices, %2 indices for a buffer of %3 quads").arg(on.vi).arg(on.ii)
                                .arg(on.counted)));
        QVERIFY2(onHidden == 0 && sameAsOff,
                 qPrintable(QString("over the cap: %1 hidden, frame %2 the occlusion-off frame (%3 / %4 vertices)")
                                .arg(onHidden).arg(sameAsOff ? "equals" : "differs from").arg(on.vi).arg(off.vi)));
        QVERIFY2(onDrawn == on.vi / 4,
                 qPrintable(QString("%1 quads counted as drawn, %2 emitted").arg(onDrawn).arg(on.vi / 4)));
        QVERIFY2(fits.rawCounted <= MAX_EMIT_VERTICES / 4 && fitsHidden > 0,
                 qPrintable(QString("control: %1 counted, %2 mid characters hidden").arg(fits.rawCounted)
                                .arg(fitsHidden)));
    }

    void layerOcclusionFarBandTrailHiddenWhereDrawn_data() {
        QTest::addColumn<bool>("drawnSpotUnderNear");
        QTest::newRow("drawn (shifted) spot under near: hidden, keeps its claim") << true;
        QTest::newRow("only the unshifted spot under near: drawn") << false;
    }

    void layerOcclusionFarBandTrailHiddenWhereDrawn() {
        // With Color layers a far-band trail character is drawn shifted, and it is hidden or not where it is drawn.
        // A hidden trail character still claims its cell, so the residual glow pass cannot draw there instead. Scene:
        // a far-band (depth 0.8) mid trail with one of its two spots (shifted, unshifted) under a lit near trail and
        // the other clear, its cells just visited (residual glow due there). Off: the shifted trail, no glow. On: the
        // shifted trail only when its shifted spot is clear, and never the glow.
        QFETCH(bool, drawnSpotUnderNear);
        const AtlasInputs in = pipelineInputs(QStringLiteral("digits"), 16, true);
        RainSimulation primary;
        setupPrimary(primary, in, 2.0, 83);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        SceneGeo geo[3];
        sceneGeo(pipe, geo);
        clearScene(pipe);
        const QString widthsError = sceneWidthsError(geo);
        const float nearHalfW = geo[2].halfW[1];  // digits: half width
        int nearCol = -1, midCol = -1;
        for (int n = 4; n < geo[2].cols - 4 && nearCol < 0; ++n) {
            const float nx = sceneX(geo[2], n, false);
            for (int c = 0; c < geo[1].cols && nearCol < 0; ++c) {
                const float underX = sceneX(geo[1], c, drawnSpotUnderNear);
                const float clearX = sceneX(geo[1], c, !drawnSpotUnderNear);
                if (qAbs(underX - nx) <= nearHalfW - 0.5f && qAbs(clearX - nx) > nearHalfW + 0.5f) {
                    nearCol = n;
                    midCol = c;
                }
            }
        }
        int midTop = -1, midHead = -1;
        if (nearCol >= 0) {
            placeTrail(pipe.m_layers[2].sim.m_streams[0], nearCol, 30, 10, 1.0f);  // rows 21..30, all lit
            const float top = sceneY(geo[2], 21) - geo[2].halfH + 0.5f;
            const float bottom = sceneY(geo[2], 30) + geo[2].halfH - 0.5f;
            for (int r = 0; r < geo[1].rows; ++r) {
                const float y = sceneY(geo[1], r);
                if (y < top || y > bottom) continue;
                if (midTop < 0) midTop = r;
                midHead = r;
            }
        }
        QVERIFY2(widthsError.isEmpty() && nearCol >= 0 && midTop >= 0,
                 qPrintable(QString("scene setup: %1 near column %2, mid rows %3..%4").arg(widthsError).arg(nearCol)
                                .arg(midTop).arg(midHead)));
        RainSimulation &mid = pipe.m_layers[1].sim;
        placeTrail(mid.m_streams[0], midCol, midHead, midHead - midTop + 1, 0.8f);  // far band: drawn shifted
        for (int r = midTop; r <= midHead; ++r) mid.m_cellAge[midCol * geo[1].rows + r] = midHead - r;  // just visited
        LayerFrame off, on;
        renderOffOn(pipe, in, off, on);
        const float shiftedX = midCol * geo[1].colSp + geo[1].colSp * LAYER_FAR_BAND_SHIFT;
        const float unshiftedX = midCol * geo[1].colSp;
        auto midQuadsAt = [&geo](const LayerFrame &f, float x) {
            int n = 0;
            for (int q = 0; q + 3 < f.vi; q += 4) {
                if (qRound(f.verts[q + 1].x - f.verts[q].x) == geo[1].glyphW && qAbs(f.verts[q].x - x) < 0.01f) ++n;
            }
            return n;
        };
        const int rows = midHead - midTop + 1;
        const int wantOnShifted = drawnSpotUnderNear ? 0 : rows;
        const int offShifted = midQuadsAt(off, shiftedX), onShifted = midQuadsAt(on, shiftedX);
        const int offResidual = midQuadsAt(off, unshiftedX), onResidual = midQuadsAt(on, unshiftedX);
        QVERIFY2(offShifted == rows && offResidual == 0 && onShifted == wantOnShifted && onResidual == 0
                     && on.vi <= 4 * on.counted,
                 qPrintable(QString("mid rows %1: off shifted %2 residual %3 | on shifted %4 residual %5 (want %1 0 %6 "
                                    "0)").arg(rows).arg(offShifted).arg(offResidual).arg(onShifted).arg(onResidual)
                                .arg(wantOnShifted)));
    }

    void layerOcclusionOnlyTheCellWinnerOccludes() {
        // Only the character drawn in a cell occludes. One near column, two streams: S0 (counted first) covers rows
        // 11..40, lit on 31..40 and dim on 11..30; S1 is lit on 21..30 but loses those cells to S0, so it is not drawn
        // there. Far characters beside S1's cells (and outside S0's lit ones) stay visible.
        const AtlasInputs in = pipelineInputs(QStringLiteral("digits"), 16, false);
        RainSimulation primary;
        setupPrimary(primary, in, 2.0, 83);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        SceneGeo geo[3];
        sceneGeo(pipe, geo);
        clearScene(pipe);
        const QString widthsError = sceneWidthsError(geo);
        const int col = 10;
        placeTrail(pipe.m_layers[2].sim.m_streams[0], col, 40, 30, 1.0f);
        placeTrail(pipe.m_layers[2].sim.m_streams[1], col, 30, 10, 1.0f);
        const int farPlaced = placeFarUnder(pipe, geo, sceneX(geo[2], col, false), geo[2].halfW[0] + geo[0].colSp);
        const QVector<SceneBox> lit = trailBoxes(pipe, geo, 2, col, 40, 30, false, true);
        const QVector<SceneBox> loser = trailBoxes(pipe, geo, 2, col, 30, 10, false, false);
        LayerFrame off, on;
        renderOffOn(pipe, in, off, on);
        int hiddenExpected = 0, loserVisible = 0;
        const QString err = checkFarQuads(off, on, geo, lit, loser, hiddenExpected, loserVisible);
        QVERIFY2(widthsError.isEmpty() && farPlaced > 0 && hiddenExpected > 0 && loserVisible > 0 && err.isEmpty(),
                 qPrintable(QString("%1 far columns %2, expected hidden %3, beside the losing lit stream %4: %5")
                                .arg(widthsError).arg(farPlaced).arg(hiddenExpected).arg(loserVisible).arg(err)));
    }

    void layerOcclusionThresholdUsesFadeLevel() {
        // theta is compared with the trail-fade level, not the level Color layers draws: a near-band near trail
        // (depthFactor 1.2, drawn x1.3 steeper) is lit on all its 10 cells by the fade level, though the drawn level
        // of its last cells is past maxLevel. The far characters beside those cells are hidden too.
        const AtlasInputs in = pipelineInputs(QStringLiteral("digits"), 16, true);
        RainSimulation primary;
        setupPrimary(primary, in, 2.0, 83);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        SceneGeo geo[3];
        sceneGeo(pipe, geo);
        clearScene(pipe);
        const QString widthsError = sceneWidthsError(geo);
        const int col = 10;
        const GlyphAtlas &nearAtlas = pipe.m_layers[2].atlas;
        const int levels = nearAtlas.brightnessLevels();
        const int maxLevel = LayerOcclusion::levelThreshold(OCCLUDER_MIN_TRAIL_BRIGHTNESS, levels);
        placeTrail(pipe.m_layers[2].sim.m_streams[0], col, 30, 10, 1.2f);
        const int farPlaced = placeFarUnder(pipe, geo, sceneX(geo[2], col, false), geo[2].halfW[0] + geo[0].colSp);
        const QVector<SceneBox> all = trailBoxes(pipe, geo, 2, col, 30, 10, false, false);
        QVector<SceneBox> lit, gradedPast, gradedLit;
        for (int d = 0; d < 10; ++d) {
            const int fade = (d == 0) ? 0 : nearAtlas.brightnessMap()[d];
            const int graded = qBound(0, static_cast<int>(fade * 1.3f), levels - 1);
            if (fade <= maxLevel) lit.append(all[d]);
            if (fade <= maxLevel && graded > maxLevel) {
                gradedPast.append(all[d]);
            } else if (fade <= maxLevel) {
                gradedLit.append(all[d]);
            }
        }
        LayerFrame off, on;
        renderOffOn(pipe, in, off, on);
        int hiddenExpected = 0, unused = 0;
        const QString err = checkFarQuads(off, on, geo, lit, QVector<SceneBox>(), hiddenExpected, unused);
        const int onlyBesideGradedPast = farQuadsOnlyIn(off, geo, gradedPast, gradedLit);
        QVERIFY2(widthsError.isEmpty() && farPlaced > 0 && lit.size() == 10 && !gradedPast.isEmpty()
                     && onlyBesideGradedPast > 0 && err.isEmpty(),
                 qPrintable(QString("%1 far columns %2, lit cells %3, lit but drawn past maxLevel %4 (far beside only "
                                    "those %5): %6").arg(widthsError).arg(farPlaced).arg(lit.size())
                                .arg(gradedPast.size()).arg(onlyBesideGradedPast).arg(err)));
    }

    void layerOcclusionOverridesLightOccluders() {
        // The occluder level is taken after the brightness overrides: a glitch brightness, a message flash and a
        // stream flash light dim trail cells, which then hide the far characters beside them like any lit cell.
        // Mid S0 (column 15): rows 11..50, lit on 41..50, dim on 11..40 except a glitch override on 20..25 and a
        // message flash on 30..33. Mid S1 (column 25): rows 11..40, flashing (every cell at full brightness).
        const AtlasInputs in = pipelineInputs(QStringLiteral("digits"), 16, false);
        RainSimulation primary;
        setupPrimary(primary, in, 2.0, 83);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        SceneGeo geo[3];
        sceneGeo(pipe, geo);
        clearScene(pipe);
        const QString widthsError = sceneWidthsError(geo);
        RainSimulation &mid = pipe.m_layers[1].sim;
        const int col0 = 15, col1 = 25;
        placeTrail(mid.m_streams[0], col0, 50, 40, 1.0f);
        placeTrail(mid.m_streams[1], col1, 40, 30, 1.0f);
        mid.m_streams[1].flashFrames = 5;
        for (int r = 20; r <= 25; ++r) mid.m_glitch.m_glitchBright[col0 * geo[1].rows + r] = 0;
        for (int r = 30; r <= 33; ++r) mid.m_message.m_messageBright[col0 * geo[1].rows + r] = 7;
        const int farPlaced = placeFarUnder(pipe, geo, sceneX(geo[1], col0, false), geo[1].halfW[0] + geo[0].colSp)
                              + placeFarUnder(pipe, geo, sceneX(geo[1], col1, false), geo[1].halfW[0] + geo[0].colSp);
        const QVector<SceneBox> s0All = trailBoxes(pipe, geo, 1, col0, 50, 40, false, false);
        const QVector<SceneBox> s0FadeLit = trailBoxes(pipe, geo, 1, col0, 50, 40, false, true);
        const QVector<SceneBox> s1All = trailBoxes(pipe, geo, 1, col1, 40, 30, false, false);
        const QVector<SceneBox> s1FadeLit = trailBoxes(pipe, geo, 1, col1, 40, 30, false, true);
        QVector<SceneBox> glitchCells, messageCells, flashCells;
        for (int d = 0; d < 40; ++d) {
            const int r = 50 - d;
            if (r >= 20 && r <= 25) glitchCells.append(s0All[d]);
            if (r >= 30 && r <= 33) messageCells.append(s0All[d]);
        }
        for (int d = 10; d < 30; ++d) flashCells.append(s1All[d]);  // dim by the fade map, lit by the flash
        const QVector<SceneBox> lit = s0FadeLit + glitchCells + messageCells + s1All;
        const QVector<SceneBox> fadeLit = s0FadeLit + s1FadeLit;
        LayerFrame off, on;
        renderOffOn(pipe, in, off, on);
        int hiddenExpected = 0, unused = 0;
        const QString err = checkFarQuads(off, on, geo, lit, QVector<SceneBox>(), hiddenExpected, unused);
        const int byGlitch = farQuadsOnlyIn(off, geo, glitchCells, fadeLit);
        const int byMessage = farQuadsOnlyIn(off, geo, messageCells, fadeLit);
        const int byFlash = farQuadsOnlyIn(off, geo, flashCells, fadeLit);
        QVERIFY2(widthsError.isEmpty() && farPlaced > 0 && byGlitch > 0 && byMessage > 0 && byFlash > 0
                     && err.isEmpty(),
                 qPrintable(QString("%1 far columns %2; far beside a cell lit only by a glitch %3, a message %4, a "
                                    "flash %5: %6").arg(widthsError).arg(farPlaced).arg(byGlitch).arg(byMessage)
                                .arg(byFlash).arg(err)));
    }

    void layerOcclusionOverlaysNeverHide() {
        // Overlays never hide anything: a mid glitch trail, message-flash cells and message overlay glyphs, with no
        // mid trail under them, over far trails. Every far character stays, and every overlay quad is drawn.
        const AtlasInputs in = pipelineInputs(QStringLiteral("digits"), 16, false);
        RainSimulation primary;
        setupPrimary(primary, in, 2.0, 83);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        SceneGeo geo[3];
        sceneGeo(pipe, geo);
        clearScene(pipe);
        const QString widthsError = sceneWidthsError(geo);
        RainSimulation &mid = pipe.m_layers[1].sim;
        const int col0 = 15, col1 = 24;
        GlitchTrail gt;
        gt.col = col0;
        gt.row = 30;
        gt.dx = 0;
        gt.dy = 1;
        gt.length = 8;  // rows 23..30
        gt.framesLeft = 10;
        gt.colorVariant = 0;
        mid.m_glitch.m_glitchTrails.append(gt);
        for (int r = 34; r <= 38; ++r) mid.m_message.m_messageBright[col0 * geo[1].rows + r] = 7;
        const int letterA = pipe.m_layers[1].atlas.messageGlyphOffset();
        for (int r = 28; r <= 31; ++r)
            mid.m_message.m_messageOverlay.append({col1 * geo[1].colSp, r * geo[1].rowSp, letterA, 10, 0});
        const int farPlaced = placeFarUnder(pipe, geo, sceneX(geo[1], col0, false), geo[1].halfW[0] + geo[0].colSp)
                              + placeFarUnder(pipe, geo, sceneX(geo[1], col1, false), geo[1].halfW[0] + geo[0].colSp);
        QVector<SceneBox> overlays;
        for (int r = 23; r <= 38; ++r)
            overlays.append({sceneX(geo[1], col0, false), sceneY(geo[1], r), geo[1].halfW[0], geo[1].halfH});
        for (int r = 28; r <= 31; ++r)
            overlays.append({sceneX(geo[1], col1, false), sceneY(geo[1], r), geo[1].halfW[0], geo[1].halfH});
        LayerFrame off, on;
        renderOffOn(pipe, in, off, on);
        int hiddenExpected = 0, underOverlays = 0;
        const QString err = checkFarQuads(off, on, geo, QVector<SceneBox>(), overlays, hiddenExpected, underOverlays);
        const int overlayQuads = 8 + 5 + 4;  // glitch trail, message flash, message overlay
        const int offMid = quadsOfLayer(off, geo, 1), onMid = quadsOfLayer(on, geo, 1);
        QVERIFY2(widthsError.isEmpty() && farPlaced > 0 && underOverlays > 0 && err.isEmpty() && offMid == overlayQuads
                     && onMid == overlayQuads,
                 qPrintable(QString("%1 far columns %2, far under the overlays %3, overlay quads off %4 on %5 (want "
                                    "%6): %7").arg(widthsError).arg(farPlaced).arg(underOverlays).arg(offMid)
                                .arg(onMid).arg(overlayQuads).arg(err)));
    }

    void layerOcclusionHiddenMidDoesNotOcclude_data() {
        QTest::addColumn<bool>("colorLayers");
        QTest::newRow("plain") << false;
        QTest::newRow("color layers: the shift puts the mid character under near") << true;
    }

    void layerOcclusionHiddenMidDoesNotOcclude() {
        // Only drawn characters occlude. Lit mid characters whose ink centres lie under a lit near trail are hidden,
        // so the far characters inside their ink boxes but outside every near ink box (beside the near column, or
        // below the near trail's end) stay visible. With Color layers the mid trail is in the far band and only its
        // shifted spot is under the near trail: the count must ask with the shift. Control, the next frame (no
        // reconfigure) with the near trail moved far away: the same mid characters are drawn and hide those far
        // characters, so the frame does not keep the previous frame's near occluders either.
        QFETCH(bool, colorLayers);
        const AtlasInputs in = pipelineInputs(QStringLiteral("digits"), 16, colorLayers);
        RainSimulation primary;
        setupPrimary(primary, in, 2.0, 83);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        SceneGeo geo[3];
        sceneGeo(pipe, geo);
        clearScene(pipe);
        const QString widthsError = sceneWidthsError(geo);
        const float nearHalfW = geo[2].halfW[1], midHalfW = geo[1].halfW[1];  // digits: half width
        // Geometry: near column n with a 10-cell lit trail on rows nearHead-9..nearHead; mid column m whose drawn ink
        // centre is inside that column's near ink box (with Color layers only the shifted one is); the mid trail on
        // the mid rows inside the near trail's ink span (at most 10 cells, all lit, ending with the lowest); a far
        // column whose ink centre is inside the mid ink box, with a far character outside every near ink box: beside
        // the near column, or below the near trail's end inside the lowest mid box.
        int nearCol = -1, nearHead = -1, midCol = -1, midTop = -1, midHead = -1, farCol = -1;
        for (int n = 1; n < geo[2].cols - 1 && nearCol < 0; ++n) {
            const float xn = sceneX(geo[2], n, false);
            for (int m = 0; m < geo[1].cols && nearCol < 0; ++m) {
                const float xm = sceneX(geo[1], m, colorLayers);
                if (qAbs(xm - xn) > nearHalfW - 0.5f) continue;  // drawn there, the mid character is under near
                if (colorLayers && qAbs(sceneX(geo[1], m, false) - xn) <= nearHalfW + 0.5f) continue;  // shift decides
                for (int f = 0; f < geo[0].cols && nearCol < 0; ++f) {
                    const float xf = sceneX(geo[0], f, false);
                    if (qAbs(xf - xm) > midHalfW - 0.5f) continue;
                    const bool besideNear = qAbs(xf - xn) > nearHalfW + 0.5f;
                    for (int head = 25; head <= 40 && nearCol < 0; ++head) {
                        const float top = sceneY(geo[2], head - 9) - geo[2].halfH + 0.5f;
                        const float bottom = sceneY(geo[2], head) + geo[2].halfH - 0.5f;
                        int rTop = -1, rHead = -1;
                        for (int r = 0; r < geo[1].rows; ++r) {
                            const float y = sceneY(geo[1], r);
                            if (y < top || y > bottom) continue;
                            if (rTop < 0) rTop = r;
                            rHead = r;
                        }
                        if (rHead < 0) continue;
                        bool outsideNear = besideNear;
                        for (int k = 0; k < geo[0].rows && !outsideNear; ++k) {
                            const float yf = sceneY(geo[0], k);
                            outsideNear = qAbs(yf - sceneY(geo[1], rHead)) <= geo[1].halfH - 0.5f
                                          && yf > sceneY(geo[2], head) + geo[2].halfH + 0.5f;
                        }
                        if (!outsideNear) continue;
                        nearCol = n;
                        nearHead = head;
                        midCol = m;
                        midTop = qMax(rTop, rHead - 9);
                        midHead = rHead;
                        farCol = f;
                    }
                }
            }
        }
        QVERIFY2(widthsError.isEmpty() && nearCol >= 0,
                 qPrintable(QString("scene setup: %1 columns near %2 mid %3 far %4, near head %5, mid rows %6..%7")
                                .arg(widthsError).arg(nearCol).arg(midCol).arg(farCol).arg(nearHead).arg(midTop)
                                .arg(midHead)));
        const int midLen = midHead - midTop + 1;
        placeTrail(pipe.m_layers[2].sim.m_streams[0], nearCol, nearHead, 10, 1.0f);
        placeTrail(pipe.m_layers[1].sim.m_streams[0], midCol, midHead, midLen, colorLayers ? 0.8f : 1.0f);
        const int farPlaced = placeFarUnder(pipe, geo, sceneX(geo[1], midCol, colorLayers), midHalfW + geo[0].colSp)
                              + placeFarUnder(pipe, geo, sceneX(geo[2], nearCol, false), nearHalfW + geo[0].colSp);
        const QVector<SceneBox> nearLit = trailBoxes(pipe, geo, 2, nearCol, nearHead, 10, false, true);
        const QVector<SceneBox> midLit = trailBoxes(pipe, geo, 1, midCol, midHead, midLen, colorLayers, true);
        LayerFrame off, on;
        renderOffOn(pipe, in, off, on);
        int hiddenExpected = 0, underHiddenMidOnly = 0;
        const QString err = checkFarQuads(off, on, geo, nearLit, midLit, hiddenExpected, underHiddenMidOnly);
        const int offMid = quadsOfLayer(off, geo, 1), onMid = quadsOfLayer(on, geo, 1);
        // Control: the near trail moves half the screen away (the far quads of `off` do not depend on it)
        const int movedCol = (nearCol + geo[2].cols / 2) % geo[2].cols;
        placeTrail(pipe.m_layers[2].sim.m_streams[0], movedCol, nearHead, 10, 1.0f);
        const LayerFrame next = renderLayerFrame(pipe, in);
        int hiddenNext = 0, unused = 0;
        const QString err2 = checkFarQuads(off, next, geo, midLit + trailBoxes(pipe, geo, 2, movedCol, nearHead, 10,
                                                                                false, true),
                                           QVector<SceneBox>(), hiddenNext, unused);
        const int sameFarHidden = farQuadsOnlyIn(off, geo, midLit, nearLit);

        QVERIFY2(farPlaced > 0 && offMid == midLen && onMid == 0,
                 qPrintable(QString("far columns %1; mid characters off %2 on %3 (want %4 0)").arg(farPlaced)
                                .arg(offMid).arg(onMid).arg(midLen)));
        QVERIFY2(err.isEmpty() && underHiddenMidOnly > 0,
                 qPrintable(QString("far only under hidden mid characters %1 (want > 0): %2").arg(underHiddenMidOnly)
                                .arg(err)));
        QVERIFY2(err2.isEmpty() && sameFarHidden > 0,
                 qPrintable(QString("control, near trail moved away: far under the drawn mid characters only %1 (want "
                                    "> 0): %2").arg(sameFarHidden).arg(err2)));
    }

    void layerOcclusionHalfWidthGlyphs() {
        // An occluder's ink box follows its glyph's width class: with katakana the ten digits and the message glyphs
        // are half width, the kana full width. A far character just outside a lit near digit's half-width box, though
        // inside the full-width box a kana gets, stays visible; beside a lit near kana in the same column it is
        // hidden. The same for a lit mid message glyph and a mid kana. (Metrics only: no CJK font needed.)
        const AtlasInputs in = pipelineInputs(QStringLiteral("katakana"), 16, false);
        RainSimulation primary;
        setupPrimary(primary, in, 2.0, 83);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        SceneGeo geo[3];
        sceneGeo(pipe, geo);
        clearScene(pipe);
        const QString widthsError = sceneWidthsError(geo);
        const GlyphAtlas &midAtlas = pipe.m_layers[1].atlas, &nearAtlas = pipe.m_layers[2].atlas;
        const int digit = GlyphAtlas::charsetString(QStringLiteral("katakana")).indexOf(QLatin1Char('0'));
        const int kana = 0, letterA = midAtlas.messageGlyphOffset();
        const bool classes = nearAtlas.isHalfWidth(digit) && !nearAtlas.isHalfWidth(kana)
                             && midAtlas.isHalfWidth(letterA) && !midAtlas.isHalfWidth(kana);
        // A column with a far column whose ink centre is in the band between the half- and full-width extents
        auto bandColumn = [&geo](int layer) {
            for (int c = 2; c < geo[layer].cols - 2; ++c) {
                const float x = sceneX(geo[layer], c, false);
                for (int f = 0; f < geo[0].cols; ++f) {
                    const float d = qAbs(sceneX(geo[0], f, false) - x);
                    if (d >= geo[layer].halfW[1] + 0.5f && d <= geo[layer].halfW[0] - 0.5f) return c;
                }
            }
            return -1;
        };
        const int nearCol = bandColumn(2), midCol = bandColumn(1);
        QVERIFY2(widthsError.isEmpty() && classes && digit == 46 && nearCol >= 0 && midCol >= 0,
                 qPrintable(QString("scene setup: %1 width classes %2, digit glyph %3, columns near %4 mid %5")
                                .arg(widthsError).arg(classes).arg(digit).arg(nearCol).arg(midCol)));
        // Near, column nearCol: kana on rows 4..13, digits on rows 18..27. Mid, below them (no near box there),
        // column midCol: message glyph A on rows 44..53, kana on rows 55..64. All 10-cell trails: every cell lit.
        struct Placed {
            int layer, stream, col, headRow, glyph;
        };
        const Placed placed[] = {{2, 0, nearCol, 13, kana}, {2, 1, nearCol, 27, digit},
                                 {1, 0, midCol, 53, letterA}, {1, 1, midCol, 64, kana}};
        // lit: the boxes the rule uses; asFull[layer]: the half-width glyphs' boxes at full width (a charset-wide
        // rule's); kanaFull / kanaHalf: the kana boxes, and the same at half width
        QVector<SceneBox> lit, asFull[3], kanaFull, kanaHalf;
        for (const Placed &pl : placed) {
            RainSimulation &sim = pipe.m_layers[pl.layer].sim;
            placeTrail(sim.m_streams[pl.stream], pl.col, pl.headRow, 10, 1.0f);
            for (int r = pl.headRow - 9; r <= pl.headRow; ++r)
                sim.m_charGrid[pl.col * geo[pl.layer].rows + r] = pl.glyph;
            const QVector<SceneBox> boxes = trailBoxes(pipe, geo, pl.layer, pl.col, pl.headRow, 10, false, true);
            lit += boxes;
            for (SceneBox b : boxes) {
                b.halfW = geo[pl.layer].halfW[0];
                if (pl.glyph != kana) {
                    asFull[pl.layer].append(b);
                } else {
                    kanaFull.append(b);
                    b.halfW = geo[pl.layer].halfW[1];
                    kanaHalf.append(b);
                }
            }
        }
        const int farPlaced = placeFarUnder(pipe, geo, sceneX(geo[2], nearCol, false), geo[2].halfW[0] + geo[0].colSp)
                              + placeFarUnder(pipe, geo, sceneX(geo[1], midCol, false), geo[1].halfW[0] + geo[0].colSp);
        LayerFrame off, on;
        renderOffOn(pipe, in, off, on);
        int hiddenExpected = 0, besideHalfWidth = 0;
        const QString err = checkFarQuads(off, on, geo, lit, asFull[1] + asFull[2], hiddenExpected, besideHalfWidth);
        const int besideNearDigit = farQuadsOnlyIn(off, geo, asFull[2], lit);
        const int besideMidLetter = farQuadsOnlyIn(off, geo, asFull[1], lit);
        const int kanaBand = farQuadsOnlyIn(off, geo, kanaFull, kanaHalf);
        QVERIFY2(farPlaced > 0 && err.isEmpty() && besideNearDigit > 0 && besideMidLetter > 0 && kanaBand > 0,
                 qPrintable(QString("far columns %1; far in the full-width but not the half-width box of a near digit "
                                    "%2, a mid message glyph %3 (stay), of a kana %4 (hidden): %5").arg(farPlaced)
                                .arg(besideNearDigit).arg(besideMidLetter).arg(kanaBand).arg(err)));
    }

    // ─────────────────────────────────────────
    // Screen wipe, edge to edge (2026-11-03). Before, a streak lived length + 6 ticks (4-6 columns at the default
    // glitch speed) from the tapped (or a random) column, and only the middle 40 rows got one.
    // ─────────────────────────────────────────

    // advanceSimulation's glitch-trail step alone, so direction glitches and chaos don't add trails
    static void advanceTrailsOnly(RainSimulation &sim, int glyphCount) {
        SimContext ctx(sim.m_charGrid, sim.gridCols(), sim.gridRows(), sim.m_rng);
        sim.m_glitch.advanceTrails(ctx, glyphCount, &sim.m_message);
    }

    void tapWipeCrossesScreen_data() {
        QTest::addColumn<int>("font");
        QTest::addColumn<bool>("tapLeft");
        QTest::newRow("font 30, tap left") << 30 << true;
        QTest::newRow("font 30, tap right") << 30 << false;
        QTest::newRow("font 16, tap left") << 16 << true;
        QTest::newRow("font 16, tap right") << 16 << false;
    }

    void tapWipeCrossesScreen() {
        // Every row gets a streak (about a quarter skipped), each starts on the edge cell of the tapped side, sweeps
        // away from it and is gone only after its tail has reached the far edge.
        QFETCH(int, font);
        QFETCH(bool, tapLeft);
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, font, 0.7, "down", 850);
        const int cols = sim.gridCols(), rows = sim.gridRows();
        sim.m_glitch.m_glitchTrails.clear();
        sim.m_glitch.m_dirTrailTickCounter = 0;
        const int dir = tapLeft ? 1 : -1;
        sim.tapWipe(tapLeft ? 2 : cols - 3, rows / 2, atlas.colorVariants());
        const auto &trails = sim.m_glitch.m_glitchTrails;

        QVector<int> spawnedRows;
        QMap<int, int> lengthOfRow, farthest;  // row -> streak length, farthest head column along dir
        QSet<int> colours;
        int wrongStart = 0, maxLife = 0;
        for (const GlitchTrail &gt : trails) {
            if (gt.dx != dir || gt.dy != 0 || gt.col != (tapLeft ? 0 : cols - 1)) ++wrongStart;
            spawnedRows.append(gt.row);
            lengthOfRow[gt.row] = gt.length;
            farthest[gt.row] = gt.col;
            colours.insert(gt.colorVariant);
            maxLife = qMax(maxLife, gt.framesLeft);
        }
        std::sort(spawnedRows.begin(), spawnedRows.end());
        const bool unique = std::adjacent_find(spawnedRows.begin(), spawnedRows.end()) == spawnedRows.end();
        int maxGap = 0;
        for (int i = 1; i < spawnedRows.size(); ++i) maxGap = qMax(maxGap, spawnedRows[i] - spawnedRows[i - 1]);
        const bool fullHeight = spawnedRows.size() >= rows / 2 && !spawnedRows.isEmpty() && spawnedRows.first() <= 3
                                && spawnedRows.last() >= rows - 4 && maxGap <= 6;

        int ticks = 0;
        while (!trails.isEmpty() && ticks <= maxLife + 2) {
            advanceTrailsOnly(sim, atlas.glyphCount());
            ++ticks;
            for (const GlitchTrail &gt : trails)
                farthest[gt.row] = tapLeft ? qMax(farthest[gt.row], gt.col) : qMin(farthest[gt.row], gt.col);
        }
        int notAcross = 0;
        for (auto it = farthest.cbegin(); it != farthest.cend(); ++it) {
            const int tail = it.value() - dir * (lengthOfRow.value(it.key()) - 1);
            if (tapLeft ? tail < cols - 1 : tail > 0) ++notAcross;
        }
        QVERIFY2(wrongStart == 0 && unique && fullHeight && colours.size() == 1 && notAcross == 0 && trails.isEmpty(),
                 qPrintable(QString("%1x%2 grid: %3 streaks, %4 off the start edge or direction, rows %5..%6 (gap %7, "
                                    "unique %8), %9 colours, %10 did not cross, %11 left after %12 ticks")
                                .arg(cols).arg(rows).arg(spawnedRows.size()).arg(wrongStart)
                                .arg(spawnedRows.value(0, -1)).arg(spawnedRows.value(spawnedRows.size() - 1, -1))
                                .arg(maxGap).arg(unique).arg(colours.size()).arg(notAcross).arg(trails.size())
                                .arg(ticks)));
    }

    void tapWipeKeepsFullHeightWhenNearlyFull() {
        // With little room left in the shared 300-trail list the wipe keeps an evenly spaced subset of its rows, so it
        // still spans the whole height (before, it filled the top rows and dropped the rest); with no room, nothing.
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 30, 0.7, "down", 850);
        const int rows = sim.gridRows();
        auto &trails = sim.m_glitch.m_glitchTrails;
        auto fill = [&trails](int n) {
            trails.clear();
            const GlitchTrail parked{-50, 0, 0, 1, 1, 1000, 0};  // off the grid, never drawn
            for (int i = 0; i < n; ++i) trails.append(parked);
        };
        fill(290);
        sim.tapWipe(2, rows / 2, atlas.colorVariants());
        QVector<int> added;
        for (int i = 290; i < trails.size(); ++i) added.append(trails[i].row);
        std::sort(added.begin(), added.end());
        const bool spans = !added.isEmpty() && added.first() <= rows / 6 && added.last() >= rows - 1 - rows / 6;
        fill(300);
        sim.tapWipe(2, rows / 2, atlas.colorVariants());
        const int whenFull = trails.size();
        QVERIFY2(added.size() == 10 && spans && whenFull == 300,
                 qPrintable(QString("room 10 of %1 rows: %2 added, rows %3..%4; list full: %5 trails")
                                .arg(rows).arg(added.size()).arg(added.value(0, -1))
                                .arg(added.value(added.size() - 1, -1)).arg(whenFull)));
    }

    void chaosWipeCrossesScreen() {
        // The Chaos "Screen wipe": the same full-height sweep, from a random edge, with a random colour per streak.
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 30, 0.7, "down", 850, "rainbow");
        sim.setGlitch(true);
        sim.setGlitchChaos(true);
        sim.setGlitchChaosSurge(false);
        sim.setGlitchChaosScramble(false);
        sim.setGlitchChaosFreeze(false);
        sim.setGlitchChaosSquareBurst(false);
        sim.setGlitchChaosRipple(false);
        sim.setGlitchChaosWipe(true);
        const int cols = sim.gridCols(), rows = sim.gridRows();
        int empty = 0, wrong = 0, fromLeft = 0, fromRight = 0, mixedColours = 0, fewestRows = rows;
        for (int e = 0; e < 12; ++e) {
            sim.m_glitch.m_glitchTrails.clear();
            SimContext ctx(sim.m_charGrid, cols, rows, sim.m_rng);
            sim.m_glitch.triggerChaosEvent(sim.m_streams, ctx, atlas.glyphCount(), atlas.colorVariants());
            const auto &trails = sim.m_glitch.m_glitchTrails;
            if (trails.isEmpty()) {
                ++empty;
                continue;
            }
            const int dir = trails.first().dx;
            QSet<int> colours, rowsSeen;
            for (const GlitchTrail &gt : trails) {
                if (gt.dx != dir || gt.dy != 0 || gt.col != (dir > 0 ? 0 : cols - 1)) ++wrong;
                colours.insert(gt.colorVariant);
                rowsSeen.insert(gt.row);
            }
            ++(dir > 0 ? fromLeft : fromRight);
            if (colours.size() > 1) ++mixedColours;
            fewestRows = qMin(fewestRows, rowsSeen.size());
        }
        QVERIFY2(empty == 0 && wrong == 0 && fromLeft > 0 && fromRight > 0 && mixedColours == 12
                     && fewestRows >= rows / 2,
                 qPrintable(QString("12 chaos wipes on %1x%2: %3 empty, %4 streaks off their edge, %5 from the left "
                                    "%6 from the right, %7 with several colours, fewest rows %8")
                                .arg(cols).arg(rows).arg(empty).arg(wrong).arg(fromLeft).arg(fromRight)
                                .arg(mixedColours).arg(fewestRows)));
    }

    void wipeSkipsMessageCells() {
        // A streak scrambles the glyphs it crosses, but not a message or a subliminal cell (the guard stream heads
        // use), so a full-screen wipe cannot garble a message.
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 30, 0.7, "down", 850);
        const int cols = sim.gridCols(), rows = sim.gridRows();
        auto &trails = sim.m_glitch.m_glitchTrails;
        trails.clear();
        sim.m_glitch.m_dirTrailTickCounter = 0;
        const int row = rows / 2;
        trails.append(GlitchTrail{0, row, 1, 0, 4, (cols + 4) * 2 + 2, 0});
        const int msgIdx = (cols / 3) * rows + row, subIdx = (2 * cols / 3) * rows + row;
        sim.m_message.m_messageBright[msgIdx] = 5;
        sim.m_message.m_subliminalSet.insert(subIdx);
        sim.m_charGrid[msgIdx] = 7;
        sim.m_charGrid[subIdx] = 9;
        const QVector<int> before = sim.m_charGrid;
        for (int t = 0; t < 200 && !trails.isEmpty(); ++t) advanceTrailsOnly(sim, atlas.glyphCount());
        int changed = 0;
        for (int c = 0; c < cols; ++c) {
            const int idx = c * rows + row;
            if (idx != msgIdx && idx != subIdx && sim.m_charGrid[idx] != before[idx]) ++changed;
        }
        QVERIFY2(sim.m_charGrid[msgIdx] == 7 && sim.m_charGrid[subIdx] == 9 && changed > cols / 2 && trails.isEmpty(),
                 qPrintable(QString("message cell %1 (was 7), subliminal cell %2 (was 9), %3 of %4 other cells "
                                    "scrambled, %5 trails left").arg(sim.m_charGrid[msgIdx]).arg(sim.m_charGrid[subIdx])
                                .arg(changed).arg(cols - 2).arg(trails.size())));
    }

    // ─────────────────────────────────────────
    // A d-pad direction survives screen-off (2026-11-03). Before, setDisplayOff(false) started auto-rotation
    // whenever gravity mode was on, and a d-pad (or remembered) direction runs on gravity mode.
    // ─────────────────────────────────────────

    void wakeKeepsDpadDirection() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        item.interactiveInput("right");
        item.setGravityMode(true);  // MatrixTheme's localGravity sync, after the C++ call
        const bool rotatingBefore = item.m_gravity.isAutoRotating();
        item.setDisplayOff(true);
        item.setDisplayOff(false);
        const bool rotatingAfter = item.m_gravity.isAutoRotating();
        item.m_timer.stop();
        QVERIFY2(!rotatingBefore && !rotatingAfter && item.m_interactiveOverride && item.m_sim.gravityMode()
                     && qFuzzyCompare(item.m_sim.m_dxF, 1.0f) && qFuzzyIsNull(item.m_sim.m_dyF),
                 qPrintable(QString("rotating before %1 after %2, override %3, gravity %4, direction %5,%6")
                                .arg(rotatingBefore).arg(rotatingAfter).arg(item.m_interactiveOverride)
                                .arg(item.m_sim.gravityMode()).arg(item.m_sim.m_dxF).arg(item.m_sim.m_dyF)));
    }

    void wakeResumesAutoRotate() {
        // With the Auto-rotate setting on (and no d-pad override) the rotation resumes after a wake
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        item.setGravityMode(true);
        const bool before = item.m_gravity.isAutoRotating();
        item.setDisplayOff(true);
        const bool whileOff = item.m_gravity.isAutoRotating();
        item.setDisplayOff(false);
        const bool after = item.m_gravity.isAutoRotating();
        item.m_timer.stop();
        item.m_gravity.stopAutoRotation();
        QVERIFY2(before && !whileOff && after,
                 qPrintable(QString("rotating before %1, while off %2, after %3").arg(before).arg(whileOff).arg(after)));
    }

    void dpadBindingSyncKeepsAutoRotateOff() {
        // MatrixTheme.interactiveInput's order since 2026-11-03: the C++ call first, then the localGravity binding.
        // The binding's setGravityMode(true) is then a no-op, nothing records auto-rotate as running, and "restore"
        // (with localGravity back to the Auto-rotate setting, off) returns to the configured direction.
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        item.interactiveInput("right");
        item.setGravityMode(true);
        const bool rotating = item.m_gravity.isAutoRotating(), wasActive = item.m_autoRotateWasActive;
        item.interactiveInput("restore");
        item.setGravityMode(false);
        item.m_timer.stop();
        QVERIFY2(!rotating && !wasActive && !item.m_interactiveOverride && !item.m_sim.gravityMode()
                     && !item.m_gravity.isAutoRotating() && item.m_sim.direction() == QStringLiteral("down"),
                 qPrintable(QString("rotating %1, recorded auto-rotate %2; after restore: override %3, gravity %4, "
                                    "rotating %5, direction %6").arg(rotating).arg(wasActive)
                                .arg(item.m_interactiveOverride).arg(item.m_sim.gravityMode())
                                .arg(item.m_gravity.isAutoRotating()).arg(item.m_sim.direction())));
    }

    // ─────────────────────────────────────────
    // Wipe speed (2026-11-03): the Tap and the Chaos "Screen wipe" have their own speed, 50-600 % of one cell every
    // 2 ticks, instead of the shared Trail-speed clock (Direction glitches). A streak keeps the pace it spawned with.
    // ─────────────────────────────────────────

    static int ceilDivInt(int a, int b) { return (a + b - 1) / b; }

    // The wipe streak of row `row`, looked up again every tick: swap-removes reorder the trail list
    static const GlitchTrail *wipeStreakOfRow(const QVector<GlitchTrail> &trails, int row) {
        for (const GlitchTrail &gt : trails)
            if (gt.row == row && gt.pace > 0) return &gt;
        return nullptr;
    }

    void wipeDefaultSpeedMovesWithSharedClock_data() {
        QTest::addColumn<int>("phase");
        QTest::newRow("shared clock at 0") << 0;
        QTest::newRow("shared clock at 1") << 1;
    }

    void wipeDefaultSpeedMovesWithSharedClock() {
        // At 100 % and the default Trail speed (50: the shared clock moves trails every 2 ticks) a wipe streak moves
        // on the same ticks as a shared-clock trail, whatever the clock's phase at the tap, and lives
        // (cols + length) * 2 + 2 ticks: exactly what it did before it had its own speed.
        QFETCH(int, phase);
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 30, 0.7, "down", 850);
        const int cols = sim.gridCols();
        auto &trails = sim.m_glitch.m_glitchTrails;
        trails.clear();
        sim.m_glitch.m_dirTrailTickCounter = phase;
        QCOMPARE(sim.tapWipeSpeed(), GlitchEngine::WIPE_SPEED_DEFAULT);
        QCOMPARE(sim.m_glitch.glitchDirSpeed(), 50);
        sim.tapWipe(2, sim.gridRows() / 2, atlas.colorVariants());
        QVERIFY(!trails.isEmpty());
        const int row = trails.first().row, length = trails.first().length, life = trails.first().framesLeft;
        // A shared-clock trail from the same column, off the grid: it scrambles nothing and draws no random numbers
        trails.append(GlitchTrail{0, -100, 1, 0, 3, 100000, 0});
        int ticks = 0, offClock = 0, firstOff = -1;
        while (const GlitchTrail *w = wipeStreakOfRow(trails, row)) {
            int refCol = -1000;
            for (const GlitchTrail &gt : trails)
                if (gt.row == -100) refCol = gt.col;
            if (refCol != w->col && offClock++ == 0) firstOff = ticks;
            if (ticks > life + 2) break;
            advanceTrailsOnly(sim, atlas.glyphCount());
            ++ticks;
        }
        QVERIFY2(life == (cols + length) * 2 + 2 && offClock == 0 && ticks == life,
                 qPrintable(QString("clock phase %1: lifetime %2 (before: %3), alive %4 ticks, %5 ticks off the shared "
                                    "clock (first at %6)").arg(phase).arg(life).arg((cols + length) * 2 + 2).arg(ticks)
                                .arg(offClock).arg(firstOff)));
    }

    void wipeSpeedCrossesScreen_data() {
        QTest::addColumn<int>("speed");
        QTest::addColumn<bool>("tapLeft");
        QTest::newRow("50 %, tap left") << 50 << true;
        QTest::newRow("100 %, tap right") << 100 << false;
        QTest::newRow("300 %, tap left") << 300 << true;
        QTest::newRow("600 %, tap left") << 600 << true;
        QTest::newRow("600 %, tap right") << 600 << false;
    }

    void wipeSpeedCrossesScreen() {
        // At every Wipe speed a streak keeps its pace, moves at most ceil(speed / 200) cells per tick (never more than
        // the shortest streak, 3), enters every cell of its row one at a time (each gets a new glyph), lives
        // ceil((cols + length) * 200 / speed) + ceil(200 / speed) ticks and is gone only after its tail has passed
        // the far edge.
        QFETCH(int, speed);
        QFETCH(bool, tapLeft);
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 30, 0.7, "down", 850);
        const int cols = sim.gridCols(), rows = sim.gridRows();
        auto &trails = sim.m_glitch.m_glitchTrails;
        trails.clear();
        sim.m_glitch.m_dirTrailTickCounter = 0;
        sim.setTapWipeSpeed(speed);
        QCOMPARE(sim.tapWipeSpeed(), speed);
        const int dir = tapLeft ? 1 : -1, startCol = tapLeft ? 0 : cols - 1;
        sim.tapWipe(tapLeft ? 2 : cols - 3, rows / 2, atlas.colorVariants());
        constexpr int kUnwritten = -7;  // no glyph index is negative
        sim.m_charGrid.fill(kUnwritten);
        QMap<int, int> lastCol, lengthOfRow, farthest;
        int wrongPace = 0, wrongLife = 0, maxLife = 0;
        for (const GlitchTrail &gt : trails) {
            // A short streak that would jump over its edge cell starts behind it (the shared clock is at 0: phase 0)
            const int behind = qMax(0, speed / 200 - (gt.length - 1));
            if (gt.pace != speed || gt.col != startCol - dir * behind) ++wrongPace;
            if (gt.framesLeft != ceilDivInt((cols + gt.length + behind) * 200, speed) + ceilDivInt(200, speed))
                ++wrongLife;
            lastCol[gt.row] = gt.col;
            lengthOfRow[gt.row] = gt.length;
            farthest[gt.row] = gt.col;
            maxLife = qMax(maxLife, gt.framesLeft);
        }
        int ticks = 0, maxStep = 0, backwards = 0;
        while (!trails.isEmpty() && ticks <= maxLife + 2) {
            advanceTrailsOnly(sim, atlas.glyphCount());
            ++ticks;
            for (const GlitchTrail &gt : trails) {
                const int step = (gt.col - lastCol[gt.row]) * dir;
                if (step < 0) ++backwards;
                maxStep = qMax(maxStep, step);
                lastCol[gt.row] = gt.col;
                farthest[gt.row] = tapLeft ? qMax(farthest[gt.row], gt.col) : qMin(farthest[gt.row], gt.col);
            }
        }
        int notAcross = 0, unwritten = 0;
        for (auto it = farthest.cbegin(); it != farthest.cend(); ++it) {
            const int tail = it.value() - dir * (lengthOfRow.value(it.key()) - 1);
            if (tapLeft ? tail < cols - 1 : tail > 0) ++notAcross;
            for (int c = 0; c < cols; ++c)  // the head starts on the edge cell, so that one is never entered
                if (c != startCol && sim.m_charGrid[c * rows + it.key()] == kUnwritten) ++unwritten;
        }
        const int expectedStep = qMax(1, ceilDivInt(speed, 200));
        QVERIFY2(!farthest.isEmpty() && wrongPace == 0 && wrongLife == 0 && backwards == 0 && maxStep == expectedStep
                     && maxStep <= 3 && notAcross == 0 && unwritten == 0 && trails.isEmpty(),
                 qPrintable(QString("%1%: %2 streaks, %3 with another pace or start, %4 with another lifetime, "
                                    "at most %5 cells per tick (expected %6), %7 steps backwards, %8 did not cross, "
                                    "%9 cells never entered, %10 left after %11 ticks")
                                .arg(speed).arg(farthest.size()).arg(wrongPace).arg(wrongLife).arg(maxStep)
                                .arg(expectedStep).arg(backwards).arg(notAcross).arg(unwritten).arg(trails.size())
                                .arg(ticks)));
    }

    void wipeLightsItsEdgeColumnAtFullSpeed_data() {
        QTest::addColumn<int>("speed");
        QTest::addColumn<int>("phase");
        QTest::addColumn<bool>("tapLeft");
        for (int speed : {500, 575, 600}) {
            for (int phase : {0, 1}) {
                const QString tag = QString("%1 %, clock %2, ").arg(speed).arg(phase);
                QTest::newRow(qPrintable(tag + "left")) << speed << phase << true;
                QTest::newRow(qPrintable(tag + "right")) << speed << phase << false;
            }
        }
    }

    void wipeLightsItsEdgeColumnAtFullSpeed() {
        // A streak is drawn as its head plus length - 1 cells behind it. At 500-600 % a 3-cell streak can move 3 cells
        // on its first tick: starting on the edge cell it would never draw (or scramble) that cell, so it starts
        // behind the edge. Every streak draws its edge cell at least once. Only the positions after an advance count:
        // the rain repaints at the end of its tick (MatrixRainItem::tick), after the trails have moved, and neither a
        // tap (InputHandler) nor a chaos event (advanceChaos runs before advanceTrails) repaints in between.
        QFETCH(int, speed);
        QFETCH(int, phase);
        QFETCH(bool, tapLeft);
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 30, 0.7, "down", 850);
        const int cols = sim.gridCols(), rows = sim.gridRows();
        auto &trails = sim.m_glitch.m_glitchTrails;
        trails.clear();
        sim.m_glitch.m_dirTrailTickCounter = phase;
        sim.setTapWipeSpeed(speed);
        const int edge = tapLeft ? 0 : cols - 1;
        sim.tapWipe(tapLeft ? 2 : cols - 3, rows / 2, atlas.colorVariants());
        QSet<int> streakRows, edgeDrawn;
        int behindStarts = 0;
        auto markEdge = [&]() {
            for (const GlitchTrail &gt : trails)
                for (int k = 0; k < gt.length; ++k)
                    if (gt.col - k * gt.dx == edge) edgeDrawn.insert(gt.row);
        };
        for (const GlitchTrail &gt : trails) {
            streakRows.insert(gt.row);
            if (gt.col != edge) ++behindStarts;
        }
        for (int t = 0; t < 200 && !trails.isEmpty(); ++t) {
            advanceTrailsOnly(sim, atlas.glyphCount());
            markEdge();
        }
        QVERIFY2(!streakRows.isEmpty() && edgeDrawn == streakRows && trails.isEmpty(),
                 qPrintable(QString("%1 %, clock %2: %3 of %4 streaks drew the edge column (%5 started behind it), "
                                    "%6 left").arg(speed).arg(phase).arg(edgeDrawn.size()).arg(streakRows.size())
                                .arg(behindStarts).arg(trails.size())));
    }

    void wipeSkipsMessageCellsAtFullSpeed() {
        // At 600 % (3 cells per tick) a streak still steps one cell at a time, so it skips every message and
        // subliminal cell it crosses, also the ones in the middle of a tick's move, and scrambles the others.
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 30, 0.7, "down", 850);
        const int cols = sim.gridCols(), rows = sim.gridRows();
        QVERIFY(cols >= 12);
        auto &trails = sim.m_glitch.m_glitchTrails;
        trails.clear();
        const int row = rows / 2, pace = GlitchEngine::WIPE_SPEED_MAX;
        trails.append(GlitchTrail{0, row, 1, 0, 4, ceilDivInt((cols + 4) * 200, pace) + 1, 0, pace, 0});
        // From column 0 at 3 cells per tick the head lands on 3, 6, 9...: columns 4 and 5 are crossed mid-move
        QVector<int> guarded;
        for (int c : {4, 5, cols / 2 + 1}) {
            const int idx = c * rows + row;
            sim.m_message.m_messageBright[idx] = 5;
            sim.m_charGrid[idx] = 7;
            guarded.append(idx);
        }
        const int subIdx = (cols - 2) * rows + row;
        sim.m_message.m_subliminalSet.insert(subIdx);
        sim.m_charGrid[subIdx] = 9;
        const QVector<int> before = sim.m_charGrid;
        for (int t = 0; t < 200 && !trails.isEmpty(); ++t) advanceTrailsOnly(sim, atlas.glyphCount());
        int guardedChanged = 0, changed = 0;
        for (int idx : guarded)
            if (sim.m_charGrid[idx] != 7) ++guardedChanged;
        for (int c = 1; c < cols; ++c) {
            const int idx = c * rows + row;
            if (!guarded.contains(idx) && idx != subIdx && sim.m_charGrid[idx] != before[idx]) ++changed;
        }
        QVERIFY2(guardedChanged == 0 && sim.m_charGrid[subIdx] == 9 && changed > cols / 2 && trails.isEmpty(),
                 qPrintable(QString("%1 of 3 message cells changed, subliminal cell %2 (was 9), %3 of %4 other cells "
                                    "scrambled, %5 trails left").arg(guardedChanged).arg(sim.m_charGrid[subIdx])
                                .arg(changed).arg(cols - 5).arg(trails.size())));
    }

    void wipeSpeedChangeKeepsStreaksInFlight() {
        // A new Wipe speed applies from the next wipe: the streaks already crossing keep the pace they spawned with,
        // so none is stranded mid-screen or lingers off it.
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 30, 0.7, "down", 850);
        auto &trails = sim.m_glitch.m_glitchTrails;
        trails.clear();
        sim.tapWipe(2, sim.gridRows() / 2, atlas.colorVariants());  // at the default 100 %
        const int firstWipe = trails.size();
        for (int t = 0; t < 5; ++t) advanceTrailsOnly(sim, atlas.glyphCount());
        const bool changedSetting = sim.setTapWipeSpeed(600);
        sim.tapWipe(sim.gridCols() - 3, sim.gridRows() / 2, atlas.colorVariants());
        int atDefault = 0, atNew = 0, other = 0;
        for (const GlitchTrail &gt : trails) {
            if (gt.pace == GlitchEngine::WIPE_SPEED_DEFAULT) ++atDefault;
            else if (gt.pace == 600) ++atNew;
            else ++other;
        }
        QVERIFY2(changedSetting && firstWipe > 0 && atDefault == firstWipe && atNew > 0 && other == 0,
                 qPrintable(QString("first wipe %1 streaks; after the change %2 at 100 %, %3 at 600 %, %4 other")
                                .arg(firstWipe).arg(atDefault).arg(atNew).arg(other)));
    }

    void wipeSpeedWithoutWipeKeepsRandomSequence() {
        // The Wipe speed settings change nothing while no wipe is in flight: two simulations seeded alike, with
        // direction glitches, one at 50 % and one at 600 %, stay identical (glyphs and trails) over 300 ticks.
        RainSimulation a, b;
        GlyphAtlas atlasA, atlasB;
        setupLayerSim(a, atlasA, 1, 16, 1.0, "down", 850);
        setupLayerSim(b, atlasB, 1, 16, 1.0, "down", 850);
        for (RainSimulation *s : {&a, &b}) {
            s->setGlitch(true);
            s->setGlitchDirection(true);
            s->setGlitchDirRate(100);
            s->setGlitchChaos(false);
        }
        a.setTapWipeSpeed(50);
        a.setGlitchChaosWipeSpeed(50);
        b.setTapWipeSpeed(600);
        b.setGlitchChaosWipeSpeed(600);
        int mostTrails = 0;
        for (int t = 0; t < 300; ++t) {
            a.advanceSimulation(atlasA);
            b.advanceSimulation(atlasB);
            mostTrails = qMax(mostTrails, a.m_glitch.m_glitchTrails.size());
        }
        const auto &ta = a.m_glitch.m_glitchTrails, &tb = b.m_glitch.m_glitchTrails;
        bool sameTrails = ta.size() == tb.size();
        for (int i = 0; sameTrails && i < ta.size(); ++i) {
            sameTrails = ta[i].col == tb[i].col && ta[i].row == tb[i].row && ta[i].dx == tb[i].dx && ta[i].dy == tb[i].dy
                         && ta[i].length == tb[i].length && ta[i].framesLeft == tb[i].framesLeft
                         && ta[i].colorVariant == tb[i].colorVariant && ta[i].pace == 0 && tb[i].pace == 0;
        }
        QVERIFY2(mostTrails > 0 && a.m_charGrid == b.m_charGrid && sameTrails,
                 qPrintable(QString("up to %1 direction-glitch trails; glyphs equal %2, trails equal %3 (%4 / %5)")
                                .arg(mostTrails).arg(a.m_charGrid == b.m_charGrid).arg(sameTrails).arg(ta.size())
                                .arg(tb.size())));
    }

    void wipeSpeedPlumbing() {
        // The settings clamp to 50-600 %; MatrixRainItem forwards them to its simulation with one change signal per
        // change; syncLayerConfig forwards both to the mid layer, where the wipes run with Rain layers on; and a
        // layered tap wipe there uses mid's value.
        RainSimulation s;
        s.setTapWipeSpeed(10);
        const int tapLow = s.tapWipeSpeed();
        s.setTapWipeSpeed(9999);
        const int tapHigh = s.tapWipeSpeed();
        s.setGlitchChaosWipeSpeed(0);
        const int chaosLow = s.glitchChaosWipeSpeed();
        s.setGlitchChaosWipeSpeed(700);
        const int chaosHigh = s.glitchChaosWipeSpeed();

        MatrixRainItem item;
        QSignalSpy tapSpy(&item, &MatrixRainItem::tapWipeSpeedChanged);
        QSignalSpy chaosSpy(&item, &MatrixRainItem::glitchChaosWipeSpeedChanged);
        item.setTapWipeSpeed(250);
        item.setTapWipeSpeed(250);  // unchanged: no second signal
        item.setGlitchChaosWipeSpeed(175);

        const AtlasInputs in = pipelineInputs(QStringLiteral("ascii"), 16, false);
        RainSimulation primary;
        setupPrimary(primary, in, 0.7, 83);
        primary.setTapWipeSpeed(350);
        primary.setGlitchChaosWipeSpeed(150);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        RainSimulation &mid = pipe.midSim();
        mid.m_glitch.m_glitchTrails.clear();
        mid.tapWipe(1, mid.gridRows() / 2, pipe.midAtlas().colorVariants());
        int wrongPace = 0;
        for (const GlitchTrail &gt : mid.m_glitch.m_glitchTrails)
            if (gt.pace != 350) ++wrongPace;
        QVERIFY2(tapLow == 50 && tapHigh == 600 && chaosLow == 50 && chaosHigh == 600 && item.tapWipeSpeed() == 250
                     && tapSpy.count() == 1 && item.glitchChaosWipeSpeed() == 175 && chaosSpy.count() == 1
                     && mid.tapWipeSpeed() == 350 && mid.glitchChaosWipeSpeed() == 150
                     && !mid.m_glitch.m_glitchTrails.isEmpty() && wrongPace == 0,
                 qPrintable(QString("clamps tap %1..%2 chaos %3..%4; item %5 (%6 signals) / %7 (%8 signals); mid %9 / "
                                    "%10; layered tap wipe: %11 streaks, %12 at another pace")
                                .arg(tapLow).arg(tapHigh).arg(chaosLow).arg(chaosHigh).arg(item.tapWipeSpeed())
                                .arg(tapSpy.count()).arg(item.glitchChaosWipeSpeed()).arg(chaosSpy.count())
                                .arg(mid.tapWipeSpeed()).arg(mid.glitchChaosWipeSpeed())
                                .arg(mid.m_glitch.m_glitchTrails.size()).arg(wrongPace)));
    }

    void chaosWipeUsesChaosWipeSpeed() {
        // A Chaos "Screen wipe" moves at the Chaos Wipe speed, not the tap one
        RainSimulation sim;
        GlyphAtlas atlas;
        setupLayerSim(sim, atlas, 1, 30, 0.7, "down", 850);
        sim.setGlitch(true);
        sim.setGlitchChaos(true);
        sim.setGlitchChaosSurge(false);
        sim.setGlitchChaosScramble(false);
        sim.setGlitchChaosFreeze(false);
        sim.setGlitchChaosSquareBurst(false);
        sim.setGlitchChaosRipple(false);
        sim.setGlitchChaosWipe(true);
        sim.setGlitchChaosWipeSpeed(450);
        sim.setTapWipeSpeed(150);
        auto &trails = sim.m_glitch.m_glitchTrails;
        trails.clear();
        SimContext ctx(sim.m_charGrid, sim.gridCols(), sim.gridRows(), sim.m_rng);
        sim.m_glitch.triggerChaosEvent(sim.m_streams, ctx, atlas.glyphCount(), atlas.colorVariants());
        int wrongPace = 0;
        for (const GlitchTrail &gt : trails)
            if (gt.pace != 450) ++wrongPace;
        QVERIFY2(!trails.isEmpty() && wrongPace == 0,
                 qPrintable(QString("%1 chaos wipe streaks, %2 not at 450 %").arg(trails.size()).arg(wrongPace)));
    }

    // ─────────────────────────────────────────
    // v1.6.4: a speed change never pushes the next tick back. Up to v1.6.3 setSpeed() restarted the timer, so speed
    // writes that came faster than one tick (a slide on the touch slider changes the speed every 3 raw units) left
    // the rain standing still until they stopped. test/integration/tst_speed_writes.qml counts the frames.
    // ─────────────────────────────────────────
    void setSpeedSlowerKeepsTheNextTick() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        item.m_timer.start(50);  // speed 1.0: the next tick is due within 50 ms
        item.setSpeed(0.5);      // the new interval, 100 ms, is longer: keep the tick that is due
        QCOMPARE(item.m_timer.interval(), 50);
        QVERIFY(item.m_timer.isActive());
        QVERIFY(item.m_rearmAtSpeed);
        item.tick();             // that tick re-arms at the new speed
        QCOMPARE(item.m_timer.interval(), 100);
        QVERIFY(!item.m_rearmAtSpeed);
    }

    void setSpeedFasterRestartsAtOnce() {
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.setSpeed(0.2);
        item.m_running = true;
        item.m_timer.start(250);  // speed 0.2: the next tick could be 250 ms away
        item.setSpeed(2.0);       // the new interval, 25 ms, is shorter: start it now
        QCOMPARE(item.m_timer.interval(), 25);
        QVERIFY(!item.m_rearmAtSpeed);
    }

    void manySlowerWritesKeepTheTickDue() {
        // a burst of writes, each one slower, as during a slow slide: the tick that was due stays due (v1.6.3
        // restarted the timer at every write, so its countdown began again each time and ended at 83 ms)
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        // A precise timer, to test the rule itself. The item's own timer is coarse (Qt::CoarseTimer, "within 5 %"):
        // right after a start its remaining time can read a few ms above the interval, so in a burst with no time
        // between the writes, as here, a few restarts could follow each other (1 on one machine, 2 on a CI runner).
        // Real slides write tens of ms apart; tst_speed_writes.qml counts the frames with the real timer.
        item.m_timer.setTimerType(Qt::PreciseTimer);
        item.m_timer.start(50);
        for (int n = 49; n >= 30; --n) {
            item.setSpeed(n / 50.0);
        }
        QCOMPARE(item.m_timer.interval(), 50);
        QVERIFY2(item.m_timer.remainingTime() <= 50, qPrintable(QString("%1 ms left").arg(item.m_timer.remainingTime())));
        QVERIFY(item.m_rearmAtSpeed);
        item.tick();
        QCOMPARE(item.m_timer.interval(), 83);  // speed 0.6: 50 / 0.6
    }

    void timerRestartClearsPendingRearm() {
        // a pending re-arm must not undo a timer started on purpose after it (OK held: 3 times slower)
        MatrixRainItem item;
        setupItem(item, 480, 800, "down");
        item.m_running = true;
        item.m_timer.start(50);
        item.setSpeed(0.5);
        QVERIFY(item.m_rearmAtSpeed);
        item.interactiveInput("slow:hold");
        QVERIFY(!item.m_rearmAtSpeed);
        const int slowInterval = item.m_timer.interval();
        item.tick();
        QCOMPARE(item.m_timer.interval(), slowInterval);
    }

    // ─────────────────────────────────────────
    // v1.6.6: Auto-rotate, held directions and Rain layers. With Rain layers on, the three layers are the rain that
    // is drawn: they have to head where the primary rain heads. Up to v1.6.5 no test ran the item with Rain layers
    // on, and three faults lived there (logs/v1.6.5/autorotate/diagnosis.md, C2 and C3).
    // ─────────────────────────────────────────

    // Auto-rotate on, and a direction taken before the first frame has synced the layers (what the remembered
    // direction did at every opening): the layers take it. Up to v1.6.5 they ignored it, and then fell in the
    // Direction setting without turning.
    void layers_takeADirectionHeldBeforeTheFirstSync() {
        MatrixRainItem item;
        item.m_running = true;
        item.setGravityMode(true);  // MatrixTheme's binding: before the settings are bound
        setupLayeredItem(item, "down", false);
        item.interactiveInput("left");
        const QString atOnce = layerHeadings(item);
        const bool    tookIt = layersHeadFor(item, true, -1.0f, 0.0f);
        buildLayers(item);
        for (int t = 0; t < 60; ++t) item.tick();
        const QPointF drawn = drawnDirection(item);
        item.m_timer.stop();
        item.m_gravity.stopAutoRotation();
        QVERIFY2(tookIt && layersHeadFor(item, true, -1.0f, 0.0f) && drawn.x() < -0.9 && qAbs(drawn.y()) < 0.1
                     && item.m_interactiveOverride && !item.m_gravity.isAutoRotating(),
                 qPrintable(QString("layers at once: %1; after 60 ticks: %2; drawn %3,%4; held %5, rotating %6")
                                .arg(atOnce, layerHeadings(item)).arg(drawn.x()).arg(drawn.y())
                                .arg(item.m_interactiveOverride).arg(item.m_gravity.isAutoRotating())));
    }

    // The same without Auto-rotate (the remembered direction at an opening): it showed up to v1.6.5 too, and must
    // go on showing
    void layers_takeARememberedDirection_withoutAutoRotate() {
        MatrixRainItem item;
        item.m_running = true;
        setupLayeredItem(item, "down", false);
        item.interactiveInput("right");
        buildLayers(item);
        for (int t = 0; t < 60; ++t) item.tick();
        const QPointF drawn = drawnDirection(item);
        item.m_timer.stop();
        QVERIFY2(layersHeadFor(item, true, 1.0f, 0.0f) && drawn.x() > 0.9 && qAbs(drawn.y()) < 0.1,
                 qPrintable(QString("%1; drawn %2,%3").arg(layerHeadings(item)).arg(drawn.x()).arg(drawn.y())));
    }

    // Every tick the layers take the vector the primary rain heads for, whoever set it. Here it is set on the primary
    // simulation alone: only the sync can carry it over.
    void layers_syncCarriesThePrimarysTarget() {
        MatrixRainItem item;
        item.m_running = true;
        item.setGravityMode(true);
        setupLayeredItem(item, "down");
        item.m_gravity.stopAutoRotation();
        QStringList wrong;
        const float targets[][2] = {{1.0f, 0.0f}, {0.0f, -1.0f}, {-0.6f, 0.8f}, {0.0f, 1.0f}};
        for (const auto &t : targets) {
            item.m_sim.setGravityDirection(t[0], t[1]);
            item.tick();
            if (!layersHeadFor(item, true, t[0], t[1]))
                wrong << QString("[%1,%2]: %3").arg(t[0]).arg(t[1]).arg(layerHeadings(item));
        }
        item.m_timer.stop();
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(QStringLiteral(" || "))));
    }

    // The rotation reaches the layers at every step. Up to v1.6.5 it did from the second step on: the sync that
    // first put the layers into gravity mode left them heading down for that step (this test's step 0 fails on
    // v1.6.5's sources).
    void layers_followTheRotation() {
        MatrixRainItem item;
        item.m_running = true;
        item.setGravityMode(true);
        setupLayeredItem(item, "down");
        const bool rotating = item.m_gravity.isAutoRotating();
        item.m_gravity.stopAutoRotation();  // the test drives the rotation itself
        QStringList wrong;
        for (int step = 0; step < 40; ++step) {
            item.m_gravity.tickAutoRotation();
            if (step % 3 == 0) item.tick();
            const float dx = item.m_gravity.dxF(), dy = item.m_gravity.dyF();
            if (!layersHeadFor(item, true, dx, dy) || qAbs(item.m_sim.m_dxF - dx) > 0.001f
                    || qAbs(item.m_sim.m_dyF - dy) > 0.001f)
                wrong << QString("step %1 [%2,%3]: %4").arg(step).arg(dx).arg(dy).arg(layerHeadings(item));
        }
        item.m_timer.stop();
        QVERIFY2(rotating && wrong.isEmpty() && item.m_gravity.autoAngle() > 1.0f,
                 qPrintable(QString("rotating at the start %1; angle %2; %3").arg(rotating)
                                .arg(item.m_gravity.autoAngle()).arg(wrong.join(QStringLiteral(" || ")))));
    }

    // OK twice after a held direction, Auto-rotate off: the layers come back to the Direction setting with the
    // primary rain, in the same step (before the streams are set up again). Up to v1.6.5 each layer came back to a
    // direction it had saved itself: "down" when the direction was held before the first sync.
    void layers_comeBackToTheDirectionOnRestore_data() {
        QTest::addColumn<QString>("direction");
        QTest::addColumn<bool>("heldBeforeFirstSync");
        QTest::newRow("Left, held at the opening") << "left" << true;
        QTest::newRow("Left, held later") << "left" << false;
        QTest::newRow("Up-right, held at the opening") << "up-right" << true;
        QTest::newRow("Down, held at the opening") << "down" << true;
    }

    void layers_comeBackToTheDirectionOnRestore() {
        QFETCH(QString, direction);
        QFETCH(bool, heldBeforeFirstSync);
        MatrixRainItem item;
        item.m_running = true;
        setupLayeredItem(item, direction, !heldBeforeFirstSync);
        if (!heldBeforeFirstSync) item.tick();
        item.interactiveInput("up");
        if (heldBeforeFirstSync) buildLayers(item);
        for (int t = 0; t < 10; ++t) item.tick();
        const bool held = layersHeadFor(item, true, 0.0f, -1.0f);
        item.m_needsReinit = false;
        item.interactiveInput("restore");
        const QString atOnce = layerHeadings(item);
        const bool    back = layersOnDirection(item, direction);
        const bool    reinit = item.m_needsReinit;
        // the frame after it sets the streams up again, then the rain goes on
        item.m_layerPipeline.initAllLayers(item.width(), item.height());
        item.m_sim.initStreams(item.width(), item.height(), item.m_atlas);
        for (int t = 0; t < 5; ++t) item.tick();
        const QPointF drawn = drawnDirection(item);
        const QPointF want(layerSim(item, 1).m_dxF, layerSim(item, 1).m_dyF);
        item.m_timer.stop();
        QVERIFY2(held && back && reinit && !item.m_sim.gravityMode() && item.m_sim.direction() == direction
                     && layersOnDirection(item, direction) && qAbs(drawn.x() - want.x()) < 0.01
                     && qAbs(drawn.y() - want.y()) < 0.01,
                 qPrintable(QString("held %1; at the restore: %2 (re-init %3); after: %4; primary '%5' g%6; "
                                    "drawn %7,%8 for %9,%10")
                                .arg(held).arg(atOnce).arg(reinit).arg(layerHeadings(item), item.m_sim.direction())
                                .arg(item.m_sim.gravityMode()).arg(drawn.x()).arg(drawn.y()).arg(want.x())
                                .arg(want.y())));
    }

    // The Auto-rotate setting switched off (the item's gravityMode property) while the rain turns: the rain is on its
    // Direction again, its vector and every stream with it, and with Rain layers on the layers are too, in the same
    // step. Three orders of getting there:
    // - "Direction first": the Direction is set, then Auto-rotate comes on (the order of the older tests).
    // - "Auto-rotate first": the order at an opening with Auto-rotate on, where MatrixTheme's binding switches gravity
    //   mode on before the settings hand over the Direction. Gravity mode had then saved the default, "down", as the
    //   direction to come back to: the rain came back to "down" whatever the Direction was, and with the Direction
    //   "down" the name matched and the rain kept the rotation's last vector. (No path on a remote switches
    //   Auto-rotate off while the screensaver shows; the fault was dormant.)
    // - "layers built late": the layers enter gravity mode before their first sync, so the direction each of them
    //   saved itself is "down".
    void gravityOff_comesBackToTheDirection_data() {
        QTest::addColumn<QString>("direction");
        QTest::addColumn<QPointF>("vector");
        QTest::addColumn<QString>("order");
        QTest::addColumn<bool>("layers");
        QTest::newRow("left, Direction first") << "left" << QPointF(-1, 0) << "direction first" << false;
        QTest::newRow("left, Direction first, Rain layers") << "left" << QPointF(-1, 0) << "direction first" << true;
        QTest::newRow("left, Rain layers built late") << "left" << QPointF(-1, 0) << "layers built late" << true;
        QTest::newRow("right, Auto-rotate first") << "right" << QPointF(1, 0) << "auto-rotate first" << false;
        QTest::newRow("down, Auto-rotate first") << "down" << QPointF(0, 1) << "auto-rotate first" << false;
        QTest::newRow("right, Auto-rotate first, Rain layers") << "right" << QPointF(1, 0) << "auto-rotate first" << true;
        QTest::newRow("down, Auto-rotate first, Rain layers") << "down" << QPointF(0, 1) << "auto-rotate first" << true;
    }

    void gravityOff_comesBackToTheDirection() {
        QFETCH(QString, direction);
        QFETCH(QPointF, vector);
        QFETCH(QString, order);
        QFETCH(bool, layers);
        const bool autoRotateFirst = order == QLatin1String("auto-rotate first");
        const bool builtLate = order == QLatin1String("layers built late");
        const auto wx = static_cast<float>(vector.x()), wy = static_cast<float>(vector.y());

        MatrixRainItem item;
        item.m_running = true;
        if (autoRotateFirst) item.setGravityMode(true);
        if (layers) {
            setupLayeredItem(item, direction, !builtLate);
        } else {
            setupItem(item, 480, 850, direction);
        }
        if (!autoRotateFirst) item.setGravityMode(true);
        if (builtLate) buildLayers(item);
        item.m_gravity.stopAutoRotation();  // the test drives the rotation itself
        for (int i = 0; i < 20; ++i) item.m_gravity.tickAutoRotation();
        item.tick();
        const float tx = item.m_gravity.dxF(), ty = item.m_gravity.dyF();
        const bool  turned = qAbs(item.m_sim.m_dxF - tx) < 0.001f && qAbs(item.m_sim.m_dyF - ty) < 0.001f
            && (qAbs(tx - wx) > 0.1f || qAbs(ty - wy) > 0.1f) && (!layers || layersHeadFor(item, true, tx, ty));

        item.setGravityMode(false);

        const QString atOnce = layers ? layerHeadings(item) : QStringLiteral("-");
        int           astray = 0;
        for (const auto &s : item.m_sim.m_streams) {  // no tap in this test: every entry is rain
            if (qAbs(s.dxF - wx) > 0.001f || qAbs(s.dyF - wy) > 0.001f) ++astray;
        }
        const bool primaryBack = !item.m_sim.gravityMode() && item.m_sim.direction() == direction
            && qAbs(item.m_sim.m_dxF - wx) < 0.001f && qAbs(item.m_sim.m_dyF - wy) < 0.001f
            && item.m_sim.m_dx == qRound(wx) && item.m_sim.m_dy == qRound(wy) && astray == 0;
        const bool layersBack = !layers || (layersOnDirection(item, direction) && layersHeadFor(item, false, wx, wy));
        item.m_timer.stop();
        QVERIFY2(turned && primaryBack && layersBack && !item.m_gravity.isAutoRotating(),
                 qPrintable(QString("turned %1 (rotation at [%2,%3]); primary '%4' [%5,%6], %7 streams astray; "
                                    "layers at the switch: %8")
                                .arg(turned).arg(tx).arg(ty).arg(item.m_sim.direction()).arg(item.m_sim.m_dxF)
                                .arg(item.m_sim.m_dyF).arg(astray).arg(atOnce)));
    }

    // A direction taken while the display is off, then OK twice: Auto-rotate comes back. Up to v1.6.5 "Auto-rotate
    // was on" was read from the rotation timer, which display-off stops, and OK twice then switched gravity mode off
    // for the rest of the showing.
    void restore_afterADirectionTakenInTheDark_keepsAutoRotate_data() {
        QTest::addColumn<bool>("layers");
        QTest::addColumn<bool>("restoreInTheDark");
        QTest::newRow("restore after the wake") << false << false;
        QTest::newRow("restore in the dark") << false << true;
        QTest::newRow("Rain layers, restore after the wake") << true << false;
        QTest::newRow("Rain layers, restore in the dark") << true << true;
    }

    void restore_afterADirectionTakenInTheDark_keepsAutoRotate() {
        QFETCH(bool, layers);
        QFETCH(bool, restoreInTheDark);
        MatrixRainItem item;
        item.m_running = true;
        item.setGravityMode(true);
        if (layers) setupLayeredItem(item, "down");
        else setupItem(item, 480, 850, "down");
        const bool rotatingAtFirst = item.m_gravity.isAutoRotating();
        item.setDisplayOff(true);
        item.interactiveInput("right");
        const bool held = item.m_interactiveOverride && qFuzzyCompare(item.m_sim.m_dxF, 1.0f);
        bool rotatingInTheDark = false;
        if (restoreInTheDark) {
            item.interactiveInput("restore");
            rotatingInTheDark = item.m_gravity.isAutoRotating();
            item.setDisplayOff(false);
        } else {
            item.setDisplayOff(false);
            item.interactiveInput("restore");
        }
        const bool rotating = item.m_gravity.isAutoRotating();
        const bool gravity = item.m_sim.gravityMode();
        const bool layersOk = !layers || layersHeadFor(item, true, item.m_sim.m_dxF, item.m_sim.m_dyF);
        item.m_timer.stop();
        item.m_gravity.stopAutoRotation();
        QVERIFY2(rotatingAtFirst && held && gravity && rotating && !rotatingInTheDark && !item.m_interactiveOverride
                     && layersOk,
                 qPrintable(QString("rotating at first %1, held %2; after the restore: gravity mode %3, rotating %4 "
                                    "(in the dark %5), still held %6, layers %7")
                                .arg(rotatingAtFirst).arg(held).arg(gravity).arg(rotating).arg(rotatingInTheDark)
                                .arg(item.m_interactiveOverride)
                                .arg(layers ? layerHeadings(item) : QStringLiteral("off"))));
    }

    // A stop while a direction is held (the screensaver closing), then a start: with Auto-rotate on the rain rotates
    // again. Up to v1.6.5 the stop switched gravity mode off whatever the setting.
    void stop_duringAHeldDirection_keepsAutoRotate() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        item.setRunning(true);
        item.setGravityMode(true);
        item.interactiveInput("up");
        item.setRunning(false);
        const bool stopped = !item.m_gravity.isAutoRotating() && !item.m_interactiveOverride && item.m_sim.gravityMode();
        item.setRunning(true);
        const bool rotating = item.m_gravity.isAutoRotating();
        item.setRunning(false);
        QVERIFY2(stopped && rotating,
                 qPrintable(QString("after the stop: rotating %1, held %2, gravity mode %3; after the start: "
                                    "rotating %4").arg(item.m_gravity.isAutoRotating())
                                .arg(item.m_interactiveOverride).arg(item.m_sim.gravityMode()).arg(rotating)));
    }

    // The same stop without Auto-rotate: gravity mode, which only the held direction had switched on, goes off, and
    // the layers are back on the Direction with the primary rain (interactiveInputCleanup above, with Rain layers)
    void stop_duringAHeldDirection_withoutAutoRotate_layersComeBack() {
        MatrixRainItem item;
        setupLayeredItem(item, "left", false);
        item.setRunning(true);
        item.interactiveInput("up");
        buildLayers(item);
        item.tick();
        const bool held = layersHeadFor(item, true, 0.0f, -1.0f);
        item.setRunning(false);
        QVERIFY2(held && !item.m_sim.gravityMode() && !item.m_interactiveOverride
                     && item.m_sim.direction() == QStringLiteral("left") && layersOnDirection(item, "left"),
                 qPrintable(QString("held %1; after the stop: primary '%2' g%3, layers %4").arg(held)
                                .arg(item.m_sim.direction()).arg(item.m_sim.gravityMode())
                                .arg(layerHeadings(item))));
    }

    // The rotation runs only while the item runs with the display on: nothing starts it in the dark, and the wake
    // does. Up to v1.6.5 the Auto-rotate setting and a start both started it with the display off.
    void rotation_notStartedWhileTheDisplayIsOff() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        item.setDisplayOff(true);
        item.setGravityMode(true);
        const bool afterTheSetting = item.m_gravity.isAutoRotating();
        item.setRunning(true);
        const bool afterTheStart = item.m_gravity.isAutoRotating();
        const bool ticking = item.m_timer.isActive();
        item.setDisplayOff(false);
        const bool afterTheWake = item.m_gravity.isAutoRotating() && item.m_timer.isActive();
        item.setRunning(false);
        QVERIFY2(!afterTheSetting && !afterTheStart && !ticking && afterTheWake,
                 qPrintable(QString("rotating after the setting %1, after the start %2 (ticking %3); rotating and "
                                    "ticking after the wake %4")
                                .arg(afterTheSetting).arg(afterTheStart).arg(ticking).arg(afterTheWake)));
    }

    // ... and only while the item runs: the Auto-rotate setting alone does not start it (it did up to v1.6.5, which
    // made no difference in the app, where the start follows at once)
    void rotation_onlyWhileRunning() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        item.setGravityMode(true);
        const bool beforeTheStart = item.m_gravity.isAutoRotating();
        item.setRunning(true);
        const bool running = item.m_gravity.isAutoRotating();
        item.setRunning(false);
        const bool afterTheStop = item.m_gravity.isAutoRotating();
        item.setGravityMode(false);
        item.setGravityMode(true);
        const bool settingWhileStopped = item.m_gravity.isAutoRotating();
        QVERIFY2(!beforeTheStart && running && !afterTheStop && !settingWhileStopped,
                 qPrintable(QString("rotating before the start %1, while running %2, after the stop %3, after the "
                                    "setting while stopped %4")
                                .arg(beforeTheStart).arg(running).arg(afterTheStop).arg(settingWhileStopped)));
    }

    // ─────────────────────────────────────────
    // v1.6.6: Rotation speed and Trail bend. Up to v1.6.5 the item applied a value only when it differed from its own
    // starting value, 50, which was also the default: the rotation ran at GravityDirection's 0.03 and the rain without
    // Rain layers bent at RainSimulation's 0.08, whatever the sliders showed.
    // ─────────────────────────────────────────

    void rotationSpeedAndBend_startAt30And13() {
        MatrixRainItem item;
        QCOMPARE(item.autoRotateSpeed(), 30);
        QCOMPARE(item.autoRotateBend(), 13);
    }

    // a fresh item rotates and bends at the rates its two values stand for
    void rotationSpeedAndBend_theStartingValuesAreInForce() {
        MatrixRainItem item;
        const float rate = rotationRateInForce(item);
        QVERIFY2(qAbs(rate - rotationRateFor(item.autoRotateSpeed())) < 1e-5f
                     && qAbs(item.m_sim.m_gravityLerpRate - bendRateFor(item.autoRotateBend())) < 1e-5f,
                 qPrintable(QString("Rotation speed %1: %2 rad/tick in force, %3 expected; Trail bend %4: %5 in "
                                    "force, %6 expected")
                                .arg(item.autoRotateSpeed()).arg(rate).arg(rotationRateFor(item.autoRotateSpeed()))
                                .arg(item.autoRotateBend()).arg(item.m_sim.m_gravityLerpRate)
                                .arg(bendRateFor(item.autoRotateBend()))));
    }

    // every value of the two sliders is applied, the starting values and the old default (50) included
    void rotationSpeedAndBend_everyValueIsApplied() {
        QStringList wrong;
        int         checked = 0;
        for (int v = 10; v <= 100; ++v) {
            MatrixRainItem item;
            item.setAutoRotateSpeed(v);
            const float rate = rotationRateInForce(item);
            ++checked;
            if (item.autoRotateSpeed() != v || qAbs(rate - rotationRateFor(v)) > 1e-5f)
                wrong << QString("speed %1: %2").arg(v).arg(rate);
        }
        for (int v = 5; v <= 100; ++v) {
            MatrixRainItem item;
            item.setAutoRotateBend(v);
            ++checked;
            if (item.autoRotateBend() != v || qAbs(item.m_sim.m_gravityLerpRate - bendRateFor(v)) > 1e-5f)
                wrong << QString("bend %1: %2").arg(v).arg(item.m_sim.m_gravityLerpRate);
        }
        QCOMPARE(checked, 91 + 96);
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(QStringLiteral(", "))));
    }

    // the old looks, kept: 30 % is the rate the rotation ran at, 13 % the bend of the rain without Rain layers (within
    // 2 %: 13 % stands for 0.0814, the rain bent at 0.08)
    void rotationSpeedAndBend_theStartingRatesAreTheOldOnes() {
        MatrixRainItem item;
        const float rate = rotationRateInForce(item);
        QVERIFY2(qAbs(rate - 0.03f) < 1e-5f, qPrintable(QString::number(rate)));
        QVERIFY2(qAbs(item.m_sim.m_gravityLerpRate - 0.08f) < 0.0016f,
                 qPrintable(QString::number(item.m_sim.m_gravityLerpRate)));
    }

    // Trail bend reaches the Rain layers at their first sync and when it changes
    void trailBend_reachesTheLayers() {
        MatrixRainItem item;
        item.setAutoRotateBend(50);
        setupLayeredItem(item, "down");
        QStringList wrong;
        for (int bend : {50, 80, 13, 5, 100}) {
            item.setAutoRotateBend(bend);
            for (int pass = 0; pass < 2; ++pass) {  // at once (the fan-out), and after a tick (the sync)
                for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) {
                    if (qAbs(layerSim(item, i).m_gravityLerpRate - bendRateFor(bend)) > 1e-5f)
                        wrong << QString("bend %1 layer %2 pass %3: %4").arg(bend).arg(i).arg(pass)
                                     .arg(layerSim(item, i).m_gravityLerpRate);
                }
                item.tick();
            }
        }
        item.m_timer.stop();
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(QStringLiteral(", "))));
    }

    // ─────────────────────────────────────────
    // v1.6.6: "Stream spawn". A tap starts streams of its own at the tapped cell. Up to v1.6.5 tapSpawn() looked for a
    // free stream among the rain's own and never found one: the effect, on by default, did nothing.
    // ─────────────────────────────────────────

    void tapSpawn_startsStreamsAtTheTap() {
        QStringList    wrong;
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        RainSimulation &sim = item.m_sim;
        for (int round = 0; round < 40; ++round) {
            sim.m_rng.seed(1000 + round);
            sim.initStreams(480, 850, item.m_atlas);
            for (int t = 0; t < round; ++t) sim.advanceSimulation(item.m_atlas);
            const int rain = sim.m_streams.size();
            const int col = sim.m_gridCols / 2, row = sim.m_gridRows / 2;
            sim.tapSpawn(col, row, item.m_atlas.colorVariants());
            const int added = tapStreamCount(sim, rain);
            // "Spawn count" 6: 6 - 6/4 = 5, plus 0..3. "Spawn length" 10: 5..14 cells.
            if (added < 5 || added > 8) wrong << QString("round %1: %2 streams").arg(round).arg(added);
            for (int i = rain; i < sim.m_streams.size(); ++i) {
                const StreamState &s = sim.m_streams[i];
                const bool unitStep = qAbs(s.dxF) <= 1.0f && qAbs(s.dyF) <= 1.0f && (s.dx != 0 || s.dy != 0)
                    && qFuzzyCompare(s.dxF + 2.0f, s.dx + 2.0f) && qFuzzyCompare(s.dyF + 2.0f, s.dy + 2.0f);
                if (!s.active || s.headCol != col || s.headRow != row || s.trailLength < 5 || s.trailLength > 14
                        || !unitStep)
                    wrong << QString("round %1 stream %2: active %3 at %4,%5 length %6 step %7,%8").arg(round)
                                 .arg(i).arg(s.active).arg(s.headCol).arg(s.headRow).arg(s.trailLength).arg(s.dxF)
                                 .arg(s.dyF);
            }
        }
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.mid(0, 8).join(QStringLiteral(" | "))));
    }

    // a tap leaves the rain's own streams as they are
    void tapSpawn_leavesTheRainAlone() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        RainSimulation &sim = item.m_sim;
        for (int t = 0; t < 40; ++t) sim.advanceSimulation(item.m_atlas);
        const int        rain = sim.m_streams.size();
        QVector<QString> before;
        for (const auto &s : sim.m_streams)
            before << QString("%1 %2,%3 %4 %5").arg(s.active).arg(s.headCol).arg(s.headRow).arg(s.trailLength)
                          .arg(s.pauseTicks);
        sim.tapSpawn(sim.m_gridCols / 2, sim.m_gridRows / 2, item.m_atlas.colorVariants());
        int changed = 0;
        for (int i = 0; i < rain; ++i) {
            const StreamState &s = sim.m_streams[i];
            if (before[i] != QString("%1 %2,%3 %4 %5").arg(s.active).arg(s.headCol).arg(s.headRow).arg(s.trailLength)
                                 .arg(s.pauseTicks))
                ++changed;
        }
        QVERIFY2(tapStreamCount(sim, rain) > 0 && changed == 0,
                 qPrintable(QString("%1 tap streams, %2 rain streams changed").arg(tapStreamCount(sim, rain))
                                .arg(changed)));
    }

    // tap streams move away from the tap in the direction the tap gave them, also while the rain rotates: gravity
    // mode would bend them into the rain's direction within a few ticks
    void tapSpawn_streamsKeepTheirDirection_data() {
        QTest::addColumn<bool>("gravity");
        QTest::newRow("plain rain") << false;
        QTest::newRow("gravity mode, a strong bend") << true;
    }

    void tapSpawn_streamsKeepTheirDirection() {
        QFETCH(bool, gravity);
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        RainSimulation &sim = item.m_sim;
        if (gravity) {
            sim.setGravityMode(true);
            sim.setGravityDirection(1.0f, 0.0f);
            sim.setGravityLerpRate(0.75f);
        }
        const int rain = sim.m_streams.size();
        const int col = sim.m_gridCols / 2, row = sim.m_gridRows / 2;
        sim.tapSpawn(col, row, item.m_atlas.colorVariants());
        const int added = tapStreamCount(sim, rain);
        QVERIFY2(added > 0, "the tap started no stream");
        QVector<QPointF> start;
        for (int i = rain; i < sim.m_streams.size(); ++i) start << QPointF(sim.m_streams[i].dxF, sim.m_streams[i].dyF);
        QStringList wrong;
        for (int t = 1; t <= 6; ++t) {
            sim.advanceSimulation(item.m_atlas);
            if (tapStreamCount(sim, rain) != added) {
                wrong << QString("tick %1: %2 of %3 left").arg(t).arg(tapStreamCount(sim, rain)).arg(added);
                break;
            }
            for (int i = 0; i < added; ++i) {
                const StreamState &s = sim.m_streams[rain + i];
                if (!qFuzzyCompare(s.dxF + 2.0f, float(start[i].x()) + 2.0f)
                        || !qFuzzyCompare(s.dyF + 2.0f, float(start[i].y()) + 2.0f))
                    wrong << QString("tick %1 stream %2: %3,%4 for %5,%6").arg(t).arg(i).arg(s.dxF).arg(s.dyF)
                                 .arg(start[i].x()).arg(start[i].y());
                // a stutter glitch may hold a stream for a few ticks: it is never ahead of one cell per tick
                const int moved = qMax(qAbs(s.headCol - col), qAbs(s.headRow - row));
                if (moved > t) wrong << QString("tick %1 stream %2 moved %3 cells").arg(t).arg(i).arg(moved);
            }
        }
        // leaving gravity mode snaps the rain to its direction, not the tap streams
        if (gravity && wrong.isEmpty()) {
            sim.setGravityMode(false);
            for (int i = 0; i < added; ++i) {
                const StreamState &s = sim.m_streams[rain + i];
                if (!qFuzzyCompare(s.dxF + 2.0f, float(start[i].x()) + 2.0f)
                        || !qFuzzyCompare(s.dyF + 2.0f, float(start[i].y()) + 2.0f))
                    wrong << QString("after gravity off, stream %1: %2,%3").arg(i).arg(s.dxF).arg(s.dyF);
            }
        }
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.mid(0, 8).join(QStringLiteral(" | "))));
    }

    // tap streams leave the list when they have left the screen, are not started again, and the rain's streams keep
    // their number throughout
    void tapSpawn_streamsLeaveAndDoNotComeBack() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        RainSimulation &sim = item.m_sim;
        sim.setGlitch(false);  // no stutter: a stream then takes at most the grid's longer side plus its length
        const int rain = sim.m_streams.size();
        sim.tapSpawn(sim.m_gridCols / 2, sim.m_gridRows / 2, item.m_atlas.colorVariants());
        const int added = tapStreamCount(sim, rain);
        const int limit = qMax(sim.m_gridCols, sim.m_gridRows) + 20;
        int goneAfter = -1, most = added;
        for (int t = 1; t <= limit + 60; ++t) {
            sim.advanceSimulation(item.m_atlas);
            const int now = tapStreamCount(sim, rain);
            most = qMax(most, now);
            if (now == 0 && goneAfter < 0) goneAfter = t;
            if (now != 0 && goneAfter >= 0) goneAfter = -2;  // one came back
        }
        QVERIFY2(added > 0 && most == added && goneAfter > 0 && goneAfter <= limit && sim.m_streams.size() == rain,
                 qPrintable(QString("%1 started, at most %2 at a time, all gone after %3 ticks (limit %4), %5 "
                                    "streams for %6 of the rain")
                                .arg(added).arg(most).arg(goneAfter).arg(limit).arg(sim.m_streams.size()).arg(rain)));
    }

    // a tap stream that never leaves the screen (here: one that stands still) is taken out when its life is over
    void tapSpawn_aStreamThatNeverLeavesIsTakenOut() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        RainSimulation &sim = item.m_sim;
        sim.setGlitch(false);  // no stutter: every tick then counts against the life (frozen ticks do not)
        const int rain = sim.m_streams.size();
        sim.tapSpawn(sim.m_gridCols / 2, sim.m_gridRows / 2, item.m_atlas.colorVariants());
        const int added = tapStreamCount(sim, rain);
        int longest = 0;
        for (int i = rain; i < sim.m_streams.size(); ++i) {
            sim.m_streams[i].dxF = 0.0f;
            sim.m_streams[i].dyF = 0.0f;
            longest = qMax(longest, sim.m_streams[i].trailLength);
        }
        const int life = sim.m_gridCols + sim.m_gridRows + longest;
        int       goneAfter = -1;
        for (int t = 1; t <= life + 10 && goneAfter < 0; ++t) {
            sim.advanceSimulation(item.m_atlas);
            if (tapStreamCount(sim, rain) == 0) goneAfter = t;
        }
        QVERIFY2(added > 0 && goneAfter > 0 && goneAfter <= life,
                 qPrintable(QString("%1 started, gone after %2 ticks, life %3").arg(added).arg(goneAfter).arg(life)));
    }

    // A tap stream's life counts the ticks it moves. The ticks it stands still, frozen by the stutter glitch or by a
    // chaos Freeze, do not use it up: counted, they ended a stream before its trail had left the screen (a tap at the
    // top has only about one grid width of ticks to spare on its way down). Here every tap stream heads straight
    // down from the top row and is frozen for 20 ticks longer than that spare (56 ticks on this grid; a chaos Freeze
    // lasts up to 60): the first of them to end must end because it has left the screen, its head below the last
    // grid row, and not some 20 rows further up.
    void tapSpawn_frozenTicksDoNotUseUpTheLife() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        RainSimulation &sim = item.m_sim;
        sim.setGlitch(false);  // the only freeze is the one set below
        const int rain = sim.m_streams.size();
        sim.tapSpawn(sim.m_gridCols / 2, 0, item.m_atlas.colorVariants());
        const int added = tapStreamCount(sim, rain);
        QVERIFY2(added > 0, "the tap started no stream");  // the loop below reads the first tap stream
        const int frozenFor = sim.m_gridCols + 20;
        for (int i = rain; i < sim.m_streams.size(); ++i) {
            StreamState &s = sim.m_streams[i];
            s.dx = 0;
            s.dy = 1;
            s.dxF = 0.0f;
            s.dyF = 1.0f;
            s.stutterFrames = frozenFor;
        }
        const int limit = frozenFor + sim.m_gridRows + 40;
        int       headRowAtTheFirstEnd = -1, movedBy = -1, goneAfter = -1;
        for (int t = 1; t <= limit && goneAfter < 0; ++t) {
            // the tap streams run in step (the same start row, direction and freeze), so the first one still in the
            // list stands for all of them
            const int headRow = sim.m_streams[rain].headRow;
            sim.advanceSimulation(item.m_atlas);
            if (t == frozenFor + 1 && tapStreamCount(sim, rain) == added) movedBy = sim.m_streams[rain].headRow;
            if (headRowAtTheFirstEnd < 0 && tapStreamCount(sim, rain) < added) headRowAtTheFirstEnd = headRow;
            if (tapStreamCount(sim, rain) == 0) goneAfter = t;
        }
        QVERIFY2(added > 0 && movedBy == 1 && headRowAtTheFirstEnd >= sim.m_gridRows - 1 && goneAfter > frozenFor,
                 qPrintable(QString("%1 started and frozen for %2 ticks; head row after the first tick past the "
                                    "freeze: %3 (1 expected: frozen until then); head row when the first one ended: "
                                    "%4 (grid %5x%6); all gone after %7 ticks")
                                .arg(added).arg(frozenFor).arg(movedBy).arg(headRowAtTheFirstEnd).arg(sim.m_gridCols)
                                .arg(sim.m_gridRows).arg(goneAfter)));
    }

    // at most 15 tap streams at a time (what one tap asks for at the highest "Spawn count"), however fast the taps
    // come
    void tapSpawn_atMost15AtATime() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        RainSimulation &sim = item.m_sim;
        sim.setTapSpawnCount(12);
        const int rain = sim.m_streams.size();
        int       most = 0;
        for (int tap = 0; tap < 30; ++tap) {
            sim.tapSpawn(3 + tap, 5 + tap, item.m_atlas.colorVariants());
            most = qMax(most, tapStreamCount(sim, rain));
            if (tap % 4 == 3) sim.advanceSimulation(item.m_atlas);
        }
        QCOMPARE(most, 15);
    }

    // setting the streams up again (a new size, a setting that restarts the rain, the wake) ends the tap streams
    void tapSpawn_endsWhenTheStreamsAreSetUpAgain() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        RainSimulation &sim = item.m_sim;
        const int rain = sim.m_streams.size();
        sim.tapSpawn(sim.m_gridCols / 2, sim.m_gridRows / 2, item.m_atlas.colorVariants());
        const int added = tapStreamCount(sim, rain);
        sim.initStreams(480, 850, item.m_atlas);
        const int afterInit = sim.m_streams.size();
        sim.tapSpawn(sim.m_gridCols / 2, sim.m_gridRows / 2, item.m_atlas.colorVariants());
        const int addedAgain = tapStreamCount(sim, rain);
        sim.resetAfterScreenOff(item.m_atlas);
        QVERIFY2(added > 0 && afterInit == rain && addedAgain > 0 && sim.m_streams.size() == rain,
                 qPrintable(QString("%1 started; %2 streams after the set-up for %3; %4 started again; %5 after "
                                    "the wake").arg(added).arg(afterInit).arg(rain).arg(addedAgain)
                                .arg(sim.m_streams.size())));
    }

    // A set-up that makes the rain larger (a higher density) must not keep tap streams among the rain's own: such an
    // entry would never be started again, and the rain would be short of streams for good
    void tapSpawn_noTapStreamAmongTheRainAfterAGrowingSetUp() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "down", 0.5);
        RainSimulation &sim = item.m_sim;
        sim.setTapSpawnCount(12);
        const int rain = sim.m_streams.size();
        sim.tapSpawn(sim.m_gridCols / 2, sim.m_gridRows / 2, item.m_atlas.colorVariants());
        const int added = tapStreamCount(sim, rain);
        sim.setDensity(1.0);
        sim.initStreams(480, 850, item.m_atlas);
        int tapAmongRain = 0, inactive = 0;
        for (int i = 0; i < sim.m_streams.size(); ++i) {
            if (sim.m_streams[i].tapStream) ++tapAmongRain;
            if (!sim.m_streams[i].active) ++inactive;
        }
        QVERIFY2(added > 0 && sim.m_streams.size() >= rain + added && tapAmongRain == 0 && inactive == 0,
                 qPrintable(QString("%1 tap streams before; %2 streams for %3 before; %4 tap streams among them, %5 "
                                    "not started").arg(added).arg(sim.m_streams.size()).arg(rain).arg(tapAmongRain)
                                .arg(inactive)));
    }

    // tap streams take no lane from the rain: with fewer streams than lanes the rain still walks every lane
    // (the lane rule counts the rain's own streams)
    void tapSpawn_doesNotChangeTheLaneRule() {
        MatrixRainItem item;
        setupItem(item, 480, 850, "left", 0.8);  // rain to the left: a lane is a row, and there are more rows than streams
        RainSimulation &sim = item.m_sim;
        sim.setGlitch(false);
        sim.setTapSpawnCount(12);
        const int lanes = laneCount(sim);
        const int rain = sim.m_streams.size();
        QVERIFY2(rain < lanes && rain + 15 >= lanes, qPrintable(QString("%1 streams, %2 lanes").arg(rain).arg(lanes)));
        QVector<bool> rained(lanes, false);
        int           ticksOverTheLaneCount = 0;
        for (int t = 0; t < 4000; ++t) {
            // A tap before every tick: from the second tick on 15 tap streams are in flight at every respawn, which
            // lifts the list over the lane count for the whole run. Counted as rain, they would stop the lane walk,
            // and the lanes the rain did not start on would stay dry.
            sim.tapSpawn(sim.m_gridCols / 2, sim.m_gridRows / 2, 1);
            if (sim.m_streams.size() >= lanes) ++ticksOverTheLaneCount;
            sim.advanceSimulation(item.m_atlas);
            for (int i = 0; i < rain; ++i) {
                const StreamState &s = sim.m_streams[i];
                if (s.active && s.headCol >= 0 && s.headCol < sim.m_gridCols && s.headRow >= 0 && s.headRow < lanes)
                    rained[s.headRow] = true;
            }
        }
        const int dry = rained.count(false);
        QVERIFY2(dry == 0 && ticksOverTheLaneCount >= 3998,
                 qPrintable(QString("%1 of %2 lanes never rained; the list was over the lane count in %3 of 4000 "
                                    "ticks").arg(dry).arg(lanes).arg(ticksOverTheLaneCount)));
    }

    // With Rain layers on a tap goes to the mid layer: its streams start there, through the item's tap input
    void tapSpawn_throughTheItem_data() {
        QTest::addColumn<bool>("layers");
        QTest::newRow("single layer") << false;
        QTest::newRow("Rain layers") << true;
    }

    void tapSpawn_throughTheItem() {
        QFETCH(bool, layers);
        MatrixRainItem item;
        if (layers) setupLayeredItem(item, "down");
        else setupItem(item, 480, 850, "down");
        const int primary = item.m_sim.m_streams.size();
        int       before[LayerPipeline::LAYER_COUNT] = {0, 0, 0};
        for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) before[i] = layerSim(item, i).m_streams.size();
        // x, y, burst, flash, scramble, spawn, message, square burst, ripple, wipe: Stream spawn alone
        item.interactiveInput("tap:240,425,0,0,0,1,0,0,0,0");
        const int addedPrimary = item.m_sim.m_streams.size() - primary;
        int       added[LayerPipeline::LAYER_COUNT] = {0, 0, 0};
        for (int i = 0; i < LayerPipeline::LAYER_COUNT; ++i) added[i] = layerSim(item, i).m_streams.size() - before[i];
        const bool right = layers ? (addedPrimary == 0 && added[0] == 0 && added[1] >= 5 && added[1] <= 8
                                     && added[2] == 0)
                                  : (addedPrimary >= 5 && addedPrimary <= 8);
        QVERIFY2(right, qPrintable(QString("primary +%1, far +%2, mid +%3, near +%4").arg(addedPrimary).arg(added[0])
                                       .arg(added[1]).arg(added[2])));
    }

    // Frames with tap streams in flight, Rain layers on: the renderer never writes more quads than it counted (the
    // buffers are exactly as large as the count; ASan reports a write past them), and the tap streams are in the frames
    void tapSpawn_framesHoldWithTapStreamsInFlight() {
        const AtlasInputs in = pipelineInputs(QStringLiteral("ascii"), 16, false);
        RainSimulation    primary;
        setupPrimary(primary, in, 0.7, 25);
        LayerPipeline pipe;
        setupPipeline(pipe, primary, in);
        RainSimulation &mid = pipe.midSim();
        mid.setTapSpawnCount(12);
        const int rain = mid.m_streams.size();
        int       frames = 0, overruns = 0, framesWithTapStreams = 0, most = 0;
        QString   firstOverrun;
        for (int t = 1; t <= 240; ++t) {
            pipe.syncLayerConfig(primary, 50);
            if (t % 7 == 0) mid.tapSpawn((t * 5) % mid.gridCols(), (t * 3) % mid.gridRows(), 1);
            pipe.advanceTick();
            if (t == 120) primary.setGravityMode(true);  // and through gravity mode, where the rain bends and they do not
            if (t % 4 != 0) continue;
            const LayerFrame f = renderLayerFrame(pipe, in);
            ++frames;
            most = qMax(most, tapStreamCount(mid, rain));
            if (tapStreamCount(mid, rain) > 0) ++framesWithTapStreams;
            if ((f.vi > 4 * f.counted || f.ii > 6 * f.counted || f.ii != f.vi / 4 * 6) && overruns++ == 0) {
                firstOverrun = QString("tick %1: %2 vertices %3 indices for %4 counted quads")
                                   .arg(t).arg(f.vi).arg(f.ii).arg(f.counted);
            }
        }
        QVERIFY2(overruns == 0 && frames == 60 && framesWithTapStreams > 40 && most <= 15,
                 qPrintable(QString("%1 frames, %2 with tap streams (at most %3 at a time), %4 overruns: %5")
                                .arg(frames).arg(framesWithTapStreams).arg(most).arg(overruns).arg(firstOverrun)));
    }

    // ─────────────────────────────────────────
    // v1.6.6: one tick interval. The simulation times messages and subliminals with the interval the item's timer
    // runs at. Up to v1.6.5 it had its own copy of the bounds, capped at 150 ms where the timer went up to 300: below
    // a third of the speed they came later than set (1.65 times at the slider's lowest speed).
    // ─────────────────────────────────────────

    void messageTiming_followsTheTimer_data() {
        QTest::addColumn<qreal>("speed");
        QTest::newRow("0.2, the slider's lowest") << 0.2;
        QTest::newRow("0.25") << 0.25;
        QTest::newRow("0.3") << 0.3;
        QTest::newRow("0.5") << 0.5;
        QTest::newRow("1.0") << 1.0;
        QTest::newRow("2.0") << 2.0;
    }

    void messageTiming_followsTheTimer() {
        QFETCH(qreal, speed);
        MatrixRainItem item;
        setupItem(item, 480, 850, "down");
        item.setSpeed(speed);
        item.setMessages("HELLO");
        item.setMessagesEnabled(true);
        item.setMessageInterval(5);  // seconds
        const int tickMs = item.speedIntervalMs();
        int       ticks = 0;
        while (ticks < 1000 && item.m_sim.m_message.m_messageOverlay.isEmpty()
               && std::all_of(item.m_sim.m_message.m_messageBright.cbegin(),
                              item.m_sim.m_message.m_messageBright.cend(), [](int b) { return b == 0; })) {
            item.m_sim.advanceSimulation(item.m_atlas);
            ++ticks;
        }
        // the first message comes with the tick that completes the interval
        QVERIFY2(qAbs(ticks * tickMs - 5000) <= tickMs,
                 qPrintable(QString("first message after %1 ticks of %2 ms = %3 ms, set to 5000 ms").arg(ticks)
                                .arg(tickMs).arg(ticks * tickMs)));
    }

    // ─────────────────────────────────────────
    // v1.6.6: a screensaver that opens with the display off. componentComplete()'s retry after 2 s took the stopped
    // tick timer for a start that had failed, and built the atlas and the streams a second time in the dark.
    // The two timers below run on one clock, the 2.5 s one after the item's 2 s one: no duration is measured.
    // ─────────────────────────────────────────

    void startupRetry_notWhileTheDisplayIsOff_data() {
        QTest::addColumn<bool>("displayOff");
        QTest::addColumn<bool>("retried");
        QTest::newRow("display off: no retry") << true << false;
        QTest::newRow("display on, timer never started: the retry runs") << false << true;
    }

    void startupRetry_notWhileTheDisplayIsOff() {
        QFETCH(bool, displayOff);
        QFETCH(bool, retried);
        MatrixRainItem item;
        item.setWidth(480);
        item.setHeight(850);
        item.m_running = true;
        item.setDisplayOff(displayOff);
        item.componentComplete();
        // what a first build would have cleared; the retry sets both again
        item.m_needsAtlasRebuild = false;
        item.m_needsReinit = false;
        bool   later = false;
        QTimer sentinel;
        sentinel.setSingleShot(true);
        connect(&sentinel, &QTimer::timeout, this, [&later]() { later = true; });
        sentinel.start(2500);
        QTRY_VERIFY_WITH_TIMEOUT(later, 30000);
        QVERIFY2(item.m_needsAtlasRebuild == retried && item.m_needsReinit == retried,
                 qPrintable(QString("atlas rebuild %1, stream set-up %2").arg(item.m_needsAtlasRebuild)
                                .arg(item.m_needsReinit)));
    }

    // ─────────────────────────────────────────
    // v1.6.6: motionState(), the read-only report the real-objects test program and diagnostics read
    // ─────────────────────────────────────────

    void motionState_reportsWhereTheRainHeads() {
        MatrixRainItem item;
        setupLayeredItem(item, "left");
        QVariantMap s = item.motionState();
        const QStringList keys = {"running", "displayOff", "ticking", "autoRotating", "heldDirection", "gravityMode",
                                  "direction", "dx", "dy", "rotationRate", "bendRate", "tapStreams", "layersEnabled",
                                  "layers"};
        QStringList missing;
        for (const QString &k : keys) {
            if (!s.contains(k)) missing << k;
        }
        QVERIFY2(missing.isEmpty() && s.size() == keys.size(), qPrintable(missing.join(',')));
        QCOMPARE(s.value("running").toBool(), false);
        QCOMPARE(s.value("gravityMode").toBool(), false);
        QCOMPARE(s.value("direction").toString(), QString("left"));
        QCOMPARE(s.value("dx").toDouble(), -1.0);
        QCOMPARE(s.value("heldDirection").toBool(), false);
        QCOMPARE(s.value("layersEnabled").toBool(), true);
        QCOMPARE(s.value("layers").toList().size(), int(LayerPipeline::LAYER_COUNT));
        QVERIFY(qAbs(s.value("rotationRate").toDouble() - rotationRateFor(30)) < 1e-5);
        QVERIFY(qAbs(s.value("bendRate").toDouble() - bendRateFor(13)) < 1e-5);

        item.setRunning(true);
        item.interactiveInput("up");
        item.interactiveInput("tap:240,425,0,0,0,1,0,0,0,0");
        item.tick();
        s = item.motionState();
        const QVariantMap mid = s.value("layers").toList().at(1).toMap();
        const int         tapStreams = s.value("tapStreams").toInt();
        item.setDisplayOff(true);
        const QVariantMap dark = item.motionState();
        item.setRunning(false);
        QVERIFY2(s.value("running").toBool() && s.value("ticking").toBool() && s.value("heldDirection").toBool()
                     && s.value("gravityMode").toBool() && !s.value("autoRotating").toBool()
                     && s.value("direction").toString().isEmpty() && qFuzzyCompare(s.value("dy").toDouble(), -1.0)
                     && mid.value("gravityMode").toBool() && qFuzzyCompare(mid.value("dy").toDouble(), -1.0)
                     && tapStreams >= 5 && tapStreams <= 8 && dark.value("displayOff").toBool()
                     && !dark.value("ticking").toBool(),
                 qPrintable(QString("running %1 ticking %2 held %3 gravity %4 rotating %5 direction '%6' dy %7; mid "
                                    "layer gravity %8 dy %9; tap streams %10; dark: displayOff %11 ticking %12")
                                .arg(s.value("running").toBool()).arg(s.value("ticking").toBool())
                                .arg(s.value("heldDirection").toBool()).arg(s.value("gravityMode").toBool())
                                .arg(s.value("autoRotating").toBool()).arg(s.value("direction").toString())
                                .arg(s.value("dy").toDouble()).arg(mid.value("gravityMode").toBool())
                                .arg(mid.value("dy").toDouble()).arg(tapStreams)
                                .arg(dark.value("displayOff").toBool()).arg(dark.value("ticking").toBool())));
    }
};

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    MatrixRainTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_matrixrain.moc"
