#include "ShaktiChakraGraphics.h"

#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>
#include <QtMath>

#include "LayoutData.h"
#include "ApplicationData.h"
#include "Options.h"

static qreal shaktiChakraGlobalOpacityValue = 1.0;

static inline double shaktiChakraNormalizeDegree0To360(const double degreeValue)
{
    double normalizedDegreeValue = degreeValue;
    while (normalizedDegreeValue < 0.0)
        normalizedDegreeValue += 360.0;
    while (normalizedDegreeValue >= 360.0)
        normalizedDegreeValue -= 360.0;
    return normalizedDegreeValue;
}

// 0° at North, clockwise positive (matches chakra-wheel-prototype.html)
static inline QPointF shaktiChakraGetPointOnCircleByDegree(const QPointF &shaktiChakraCenterPoint,
                                                           const double degreeValue,
                                                           const double radiusValue)
{
    const double angleRadianValue = qDegreesToRadians(degreeValue);
    return QPointF(shaktiChakraCenterPoint.x() + qSin(angleRadianValue) * radiusValue,
                   shaktiChakraCenterPoint.y() - qCos(angleRadianValue) * radiusValue);
}

// Donut sector path for ANY radii
static QPainterPath shaktiChakraCreateDonutSectorPath(const QPointF &shaktiChakraCenterPoint,
                                                      const double innerRadiusValue,
                                                      const double outerRadiusValue,
                                                      double startDegreeValue,
                                                      double endDegreeValue)
{
    startDegreeValue = shaktiChakraNormalizeDegree0To360(startDegreeValue);
    endDegreeValue = shaktiChakraNormalizeDegree0To360(endDegreeValue);

    if (endDegreeValue <= startDegreeValue)
        endDegreeValue += 360.0;

    const double spanDegreeValue = endDegreeValue - startDegreeValue;
    const int segmentCount = qMax(12, (int)qCeil(spanDegreeValue / 3.0)); // ~3° segments
    const double segmentStepDegreeValue = spanDegreeValue / segmentCount;

    QPainterPath painterPath;
    painterPath.moveTo(shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint, startDegreeValue, outerRadiusValue));

    for (int segmentIndex = 1; segmentIndex <= segmentCount; ++segmentIndex)
    {
        painterPath.lineTo(shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                                startDegreeValue + segmentIndex * segmentStepDegreeValue,
                                                                outerRadiusValue));
    }

    for (int segmentIndex = segmentCount; segmentIndex >= 0; --segmentIndex)
    {
        painterPath.lineTo(shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                                startDegreeValue + segmentIndex * segmentStepDegreeValue,
                                                                innerRadiusValue));
    }

    painterPath.closeSubpath();
    return painterPath;
}

static QColor shaktiChakraChooseTextColorForFill(const QColor &fillColorValue)
{
    // simple luminance heuristic
    const int luminanceValue = int(0.299 * fillColorValue.red() + 0.587 * fillColorValue.green() + 0.114 * fillColorValue.blue());
    return (luminanceValue < 140) ? QColor(255, 255, 255) : QColor(0, 0, 0);
}

static QString shaktiChakraGetRing5SectorLabelText(const int sectorIndex1To32)
{
    // sector 1..4: N5..N8
    if (sectorIndex1To32 >= 1 && sectorIndex1To32 <= 4)
        return QString("N%1").arg(sectorIndex1To32 + 4); // 1->N5 ... 4->N8

    // sector 5..12: E1..E8
    if (sectorIndex1To32 >= 5 && sectorIndex1To32 <= 12)
        return QString("E%1").arg(sectorIndex1To32 - 4); // 5->E1 ... 12->E8

    // sector 13..20: S1..S8
    if (sectorIndex1To32 >= 13 && sectorIndex1To32 <= 20)
        return QString("S%1").arg(sectorIndex1To32 - 12); // 13->S1 ... 20->S8

    // sector 21..28: W1..W8
    if (sectorIndex1To32 >= 21 && sectorIndex1To32 <= 28)
        return QString("W%1").arg(sectorIndex1To32 - 20); // 21->W1 ... 28->W8

    // sector 29..32: N1..N4
    if (sectorIndex1To32 >= 29 && sectorIndex1To32 <= 32)
        return QString("N%1").arg(sectorIndex1To32 - 28); // 29->N1 ... 32->N4

    return QString();
}

static QColor shaktiChakraGetRing5SectorFillColor(const int sectorIndex1To32,
                                                  const QColor &mergeRedColor,
                                                  const QColor &mergeYellowColor,
                                                  const QColor &mergeLimeGreenColor,
                                                  const QColor &mergeSkyBlueColor,
                                                  const QColor &mergeWhiteColor)
{
    // Must match the colors used in Step A (same sector order 65..96 == sector 1..32)
    switch (sectorIndex1To32)
    {
    case 1:
        return mergeLimeGreenColor; // 65 N5
    case 2:
        return mergeWhiteColor; // 66 N6
    case 3:
        return mergeSkyBlueColor; // 67 N7
    case 4:
        return mergeSkyBlueColor; // 68 N8

    case 5:
        return mergeLimeGreenColor; // 69 E1
    case 6:
        return mergeSkyBlueColor; // 70 E2
    case 7:
        return mergeSkyBlueColor; // 71 E3
    case 8:
        return mergeRedColor; // 72 E4
    case 9:
        return mergeLimeGreenColor; // 73 E5
    case 10:
        return mergeYellowColor; // 74 E6
    case 11:
        return mergeRedColor; // 75 E7
    case 12:
        return mergeRedColor; // 76 E8

    case 13:
        return mergeRedColor; // 77 S1
    case 14:
        return mergeLimeGreenColor; // 78 S2
    case 15:
        return mergeYellowColor; // 79 (spec typo says E3; color is Yellow)
    case 16:
        return mergeYellowColor; // 80 S4
    case 17:
        return mergeYellowColor; // 81 S5
    case 18:
        return mergeWhiteColor; // 82 S6
    case 19:
        return mergeRedColor; // 83 S7
    case 20:
        return mergeRedColor; // 84 S8

    case 21:
        return mergeWhiteColor; // 85 W1
    case 22:
        return mergeWhiteColor; // 86 W2
    case 23:
        return mergeYellowColor; // 87 W3
    case 24:
        return mergeWhiteColor; // 88 W4
    case 25:
        return mergeYellowColor; // 89 W5
    case 26:
        return mergeYellowColor; // 90 W6
    case 27:
        return mergeWhiteColor; // 91 W7
    case 28:
        return mergeSkyBlueColor; // 92 W8

    case 29:
        return mergeWhiteColor; // 93 N1
    case 30:
        return mergeWhiteColor; // 94 N2
    case 31:
        return mergeWhiteColor; // 95 N3
    case 32:
        return mergeWhiteColor; // 96 N4
    default:
        return mergeWhiteColor;
    }
}

static inline double shaktiChakraDegreesToRadians(const double degreeValue)
{
    return degreeValue * M_PI / 180.0;
}

// Draw one continuous phrase around a near-full circle while keeping each glyph upright.
static void shaktiChakraDrawCenterBadgeCircularText(QPainter &painter,
                                                    const QPointF &shaktiChakraCenterPoint,
                                                    const double shaktiChakraTextRadiusValue,
                                                    double startDegreeValue,
                                                    double endDegreeValue,
                                                    const QString &singleLineTextValue,
                                                    const QFont &textFont,
                                                    double targetFillRatio = 0.97)
{
    if (singleLineTextValue.trimmed().isEmpty())
        return;

    startDegreeValue = shaktiChakraNormalizeDegree0To360(startDegreeValue);
    endDegreeValue = shaktiChakraNormalizeDegree0To360(endDegreeValue);
    if (endDegreeValue <= startDegreeValue)
        endDegreeValue += 360.0;

    const double spanDegreeValue = endDegreeValue - startDegreeValue;
    if (spanDegreeValue <= 0.1)
        return;

    painter.save();
    QFont fittedCenterBadgeFont = textFont;
    painter.setFont(fittedCenterBadgeFont);

    QFontMetricsF shaktiChakraFontMetricsValue(fittedCenterBadgeFont);
    const double arcLengthValue = std::abs(shaktiChakraDegreesToRadians(spanDegreeValue) * shaktiChakraTextRadiusValue);
    if (arcLengthValue <= 1.0)
    {
        painter.restore();
        return;
    }

    double textWidthValue = shaktiChakraFontMetricsValue.horizontalAdvance(singleLineTextValue);
    if (textWidthValue <= 0.5)
    {
        painter.restore();
        return;
    }

    const double usableArcLengthValue = arcLengthValue * 0.98;
    if (textWidthValue > usableArcLengthValue)
    {
        const double fitRatioValue = usableArcLengthValue / textWidthValue;
        if (fitRatioValue > 0.0 && fitRatioValue < 1.0)
        {
            const double currentPointSizeValue = fittedCenterBadgeFont.pointSizeF();
            if (currentPointSizeValue > 0.0)
            {
                fittedCenterBadgeFont.setPointSizeF(qMax(3.0, currentPointSizeValue * fitRatioValue));
            }
            else
            {
                const int currentPixelSizeValue = fittedCenterBadgeFont.pixelSize();
                if (currentPixelSizeValue > 0)
                    fittedCenterBadgeFont.setPixelSize(qMax(3, (int)qRound(currentPixelSizeValue * fitRatioValue)));
            }
            painter.setFont(fittedCenterBadgeFont);
            shaktiChakraFontMetricsValue = QFontMetricsF(fittedCenterBadgeFont);
            textWidthValue = shaktiChakraFontMetricsValue.horizontalAdvance(singleLineTextValue);
        }
    }

    double totalGlyphSpanDegreeValue = 0.0;
    for (int charIndex = 0; charIndex < singleLineTextValue.size(); ++charIndex)
    {
        const QString glyphTextValue = singleLineTextValue.mid(charIndex, 1);
        const double glyphWidthValue = qMax(0.8, shaktiChakraFontMetricsValue.horizontalAdvance(glyphTextValue));
        totalGlyphSpanDegreeValue += (glyphWidthValue / shaktiChakraTextRadiusValue) * (180.0 / M_PI);
    }

    const double clampedTargetFillRatioValue = qMax(0.0, qMin(1.0, targetFillRatio));
    const double targetFillSpanDegreeValue = spanDegreeValue * clampedTargetFillRatioValue;
    const double usedSpanDegreeValue = qMax(totalGlyphSpanDegreeValue, targetFillSpanDegreeValue);
    const double extraSpacingPerGapDegreeValue =
        (singleLineTextValue.size() > 1)
            ? qMax(0.0, (usedSpanDegreeValue - totalGlyphSpanDegreeValue) / (singleLineTextValue.size() - 1))
            : 0.0;

    double drawDegreeValue = startDegreeValue + (spanDegreeValue - usedSpanDegreeValue) * 0.5;

    for (int charIndex = 0; charIndex < singleLineTextValue.size(); ++charIndex)
    {
        const QString glyphTextValue = singleLineTextValue.mid(charIndex, 1);
        const double glyphWidthValue = qMax(0.8, shaktiChakraFontMetricsValue.horizontalAdvance(glyphTextValue));
        const double glyphSpanDegreeValue = (glyphWidthValue / shaktiChakraTextRadiusValue) * (180.0 / M_PI);
        const double glyphMidDegreeValue = drawDegreeValue + glyphSpanDegreeValue * 0.5;

        const QPointF glyphPointValue =
            shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint, glyphMidDegreeValue, shaktiChakraTextRadiusValue);

        painter.save();
        painter.translate(glyphPointValue);
        painter.rotate(glyphMidDegreeValue);
        painter.drawText(QPointF(-glyphWidthValue * 0.5, 0.0), glyphTextValue);
        painter.restore();

        drawDegreeValue += glyphSpanDegreeValue + extraSpacingPerGapDegreeValue;
    }

    painter.restore();
}

// Ring-2 label helper: arc-following text with stable orientation (no auto flip)
// and compact spacing to mimic HTML textPath behavior.
static void shaktiChakraDrawRing2TextOnArc(QPainter &painter,
                                           const QPointF &shaktiChakraCenterPoint,
                                           const double shaktiChakraTextRadiusValue,
                                           double startDegreeValue,
                                           double endDegreeValue,
                                           const QString &singleLineTextValue,
                                           const QFont &textFont)
{
    if (singleLineTextValue.trimmed().isEmpty())
        return;

    while (startDegreeValue < 0.0)
        startDegreeValue += 360.0;
    while (startDegreeValue >= 360.0)
        startDegreeValue -= 360.0;
    while (endDegreeValue < 0.0)
        endDegreeValue += 360.0;
    while (endDegreeValue >= 360.0)
        endDegreeValue -= 360.0;

    double spanDegreeValue = endDegreeValue - startDegreeValue;
    if (spanDegreeValue <= 0.0)
        spanDegreeValue += 360.0;
    if (spanDegreeValue <= 0.1)
        return;

    painter.save();
    painter.setFont(textFont);

    QFontMetricsF shaktiChakraFontMetricsValue(textFont);
    double totalGlyphSpanDegreeValue = 0.0;
    for (int charIndex = 0; charIndex < singleLineTextValue.size(); ++charIndex)
    {
        const QString glyphTextValue = singleLineTextValue.mid(charIndex, 1);
        const double glyphWidthValue = qMax(0.8, shaktiChakraFontMetricsValue.horizontalAdvance(glyphTextValue));
        totalGlyphSpanDegreeValue += (glyphWidthValue / shaktiChakraTextRadiusValue) * (180.0 / M_PI);
    }

    // Keep glyphs tightly packed and center the full text span inside the arc.
    const double usedSpanDegreeValue = totalGlyphSpanDegreeValue;
    double drawDegreeValue = startDegreeValue + (spanDegreeValue - usedSpanDegreeValue) * 0.5;

    for (int charIndex = 0; charIndex < singleLineTextValue.size(); ++charIndex)
    {
        const QString glyphTextValue = singleLineTextValue.mid(charIndex, 1);
        const double glyphWidthValue = qMax(0.8, shaktiChakraFontMetricsValue.horizontalAdvance(glyphTextValue));
        const double glyphSpanDegreeValue = (glyphWidthValue / shaktiChakraTextRadiusValue) * (180.0 / M_PI);
        const double glyphMidDegreeValue = drawDegreeValue + glyphSpanDegreeValue * 0.5;

        const QPointF glyphPointValue =
            shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint, glyphMidDegreeValue, shaktiChakraTextRadiusValue);

        painter.save();
        painter.translate(glyphPointValue);
        painter.rotate(glyphMidDegreeValue);
        painter.drawText(QPointF(-glyphWidthValue * 0.5, 0.0), glyphTextValue);
        painter.restore();

        drawDegreeValue += glyphSpanDegreeValue;
    }

    painter.restore();
}

static void shaktiChakraDrawRadialUprightMultilineTextCenteredAtOrigin(QPainter &painter,
                                                                       const QString &multilineTextValue)
{
    const QStringList shaktiChakraTextLinesValue = multilineTextValue.split('\n', Qt::KeepEmptyParts);
    if (shaktiChakraTextLinesValue.isEmpty())
        return;

    const QFontMetrics shaktiChakraFontMetricsValue(painter.font());

    const int shaktiChakraLineHeightValue = shaktiChakraFontMetricsValue.height();
    const int shaktiChakraLineGapValue = qMax(0, (int)qRound(shaktiChakraLineHeightValue * 0.10));
    const int shaktiChakraTotalHeightValue =
        (shaktiChakraTextLinesValue.size() * shaktiChakraLineHeightValue) + ((shaktiChakraTextLinesValue.size() - 1) * shaktiChakraLineGapValue);

    for (int lineIndexValue = 0; lineIndexValue < shaktiChakraTextLinesValue.size(); ++lineIndexValue)
    {
        const QString shaktiChakraLineTextValue = shaktiChakraTextLinesValue.at(lineIndexValue).trimmed();
        if (shaktiChakraLineTextValue.isEmpty())
            continue;

        const QRect shaktiChakraTightRectValue = shaktiChakraFontMetricsValue.tightBoundingRect(shaktiChakraLineTextValue);

        const double xValue = -shaktiChakraTightRectValue.center().x();
        const double yTopValue =
            -shaktiChakraTotalHeightValue / 2.0 + lineIndexValue * (shaktiChakraLineHeightValue + shaktiChakraLineGapValue);

        const double yBaselineValue = yTopValue + shaktiChakraFontMetricsValue.ascent();

        painter.drawText(QPointF(xValue, yBaselineValue), shaktiChakraLineTextValue);
    }
}

static void shaktiChakraDrawRadialUprightLabelAtPoint(QPainter &painter,
                                                      const QPointF &labelPointValue,
                                                      const double midDegreeValue,
                                                      const QString &multilineTextValue)
{
    painter.save();
    painter.translate(labelPointValue);

    // Keep one continuous reading direction around the wheel.
    painter.rotate(midDegreeValue);

    // IMPORTANT: no mirroring/scaling here
    shaktiChakraDrawRadialUprightMultilineTextCenteredAtOrigin(painter, multilineTextValue);

    painter.restore();
}

static void shaktiChakraDrawSingleTangentialLabelAtAngle(QPainter &painter,
                                                         const QPointF &shaktiChakraCenterPoint,
                                                         const double shaktiChakraTextRadiusValue,
                                                         const double shaktiChakraMidDegreeValue,
                                                         const QString &multilineTextValue)
{
    if (multilineTextValue.trimmed().isEmpty())
        return;

    painter.save();

    const QPointF shaktiChakraLabelPointValue =
        shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                             shaktiChakraMidDegreeValue,
                                             shaktiChakraTextRadiusValue);

    painter.translate(shaktiChakraLabelPointValue);

    // Tangent direction at angle θ is θ + 90° (0° is North, clockwise positive)
    painter.rotate(shaktiChakraMidDegreeValue + 90.0);

    // Multiline: split on '\n' and draw line-by-line (still one rotation for the whole block)
    const QStringList shaktiChakraTextLinesValue =
        multilineTextValue.split('\n', Qt::KeepEmptyParts);

    const QFontMetricsF shaktiChakraFontMetricsValue(painter.font());
    const double shaktiChakraLineHeightValue = shaktiChakraFontMetricsValue.height();
    const double shaktiChakraLineGapValue = qMax(0.0, shaktiChakraLineHeightValue * 0.10);

    const double shaktiChakraTotalHeightValue =
        (shaktiChakraTextLinesValue.size() * shaktiChakraLineHeightValue) +
        ((shaktiChakraTextLinesValue.size() - 1) * shaktiChakraLineGapValue);

    for (int shaktiChakraLineIndexValue = 0; shaktiChakraLineIndexValue < shaktiChakraTextLinesValue.size(); ++shaktiChakraLineIndexValue)
    {
        const QString shaktiChakraLineTextValue = shaktiChakraTextLinesValue.at(shaktiChakraLineIndexValue).trimmed();
        if (shaktiChakraLineTextValue.isEmpty())
            continue;

        const QRectF shaktiChakraLineTightRectValue =
            shaktiChakraFontMetricsValue.tightBoundingRect(shaktiChakraLineTextValue);

        const double shaktiChakraLineXValue = -shaktiChakraLineTightRectValue.center().x();

        const double shaktiChakraLineTopYValue =
            (-shaktiChakraTotalHeightValue / 2.0) +
            (shaktiChakraLineIndexValue * (shaktiChakraLineHeightValue + shaktiChakraLineGapValue));

        const double shaktiChakraLineBaselineYValue = shaktiChakraLineTopYValue + shaktiChakraFontMetricsValue.ascent();

        painter.drawText(QPointF(shaktiChakraLineXValue, shaktiChakraLineBaselineYValue),
                         shaktiChakraLineTextValue);
    }

    painter.restore();
}

static inline double shaktiChakraCross2D(const QPointF &vectorAValue, const QPointF &vectorBValue)
{
    return vectorAValue.x() * vectorBValue.y() - vectorAValue.y() * vectorBValue.x();
}

// Ray/segment intersection for ray origin + t*dir (t >= 0) with segment [p0,p1].
// Returns true and sets outRayTValue when intersection occurs.
static bool shaktiChakraIntersectRayWithSegment(const QPointF &rayOriginPointValue,
                                                const QPointF &rayDirectionVectorValue,
                                                const QPointF &segmentStartPointValue,
                                                const QPointF &segmentEndPointValue,
                                                double &outRayTValue)
{
    const QPointF segmentDirectionVectorValue = segmentEndPointValue - segmentStartPointValue;

    const double rayCrossSegmentValue =
        shaktiChakraCross2D(rayDirectionVectorValue, segmentDirectionVectorValue);

    // Parallel or too close to parallel
    if (qAbs(rayCrossSegmentValue) < 1e-12)
        return false;

    const QPointF originToSegmentStartVectorValue = segmentStartPointValue - rayOriginPointValue;

    const double rayTValue =
        shaktiChakraCross2D(originToSegmentStartVectorValue, segmentDirectionVectorValue) / rayCrossSegmentValue;

    const double segmentUValue =
        shaktiChakraCross2D(originToSegmentStartVectorValue, rayDirectionVectorValue) / rayCrossSegmentValue;

    // Intersection if:
    // - rayTValue >= 0  (forward ray)
    // - segmentUValue in [0,1] (within segment)
    if (rayTValue >= 0.0 && segmentUValue >= 0.0 && segmentUValue <= 1.0)
    {
        outRayTValue = rayTValue;
        return true;
    }
    return false;
}

// Compute a conservative radius that fits inside the polygon around the given center,
// by sampling rays in many directions and finding the nearest boundary intersection.
static double shaktiChakraComputeMaxRadiusInsidePolygonByRaySampling(const QPolygonF &centeredPlotPolygon,
                                                                     const QPointF &shaktiChakraCenterPoint,
                                                                     const int raySampleCountValue)
{
    if (centeredPlotPolygon.size() < 3 || raySampleCountValue < 8)
        return 0.0;

    // If center is outside polygon, shrink will still happen but may be unstable.
    // Caller should keep center reasonable (boundingRect center is usually ok for rectangles).
    double minHitDistanceValue = std::numeric_limits<double>::infinity();

    const int polygonPointCountValue = centeredPlotPolygon.size();

    for (int rayIndexValue = 0; rayIndexValue < raySampleCountValue; ++rayIndexValue)
    {
        const double rayDegreeValue = (360.0 * rayIndexValue) / (double)raySampleCountValue;
        const double rayRadianValue = qDegreesToRadians(rayDegreeValue);

        // direction in the same coordinate system: +x right, +y down.
        const QPointF rayDirectionVectorValue(qCos(rayRadianValue), qSin(rayRadianValue));

        double bestRayTValue = std::numeric_limits<double>::infinity();

        for (int pointIndexValue = 0; pointIndexValue < polygonPointCountValue; ++pointIndexValue)
        {
            const QPointF segmentStartPointValue = centeredPlotPolygon.at(pointIndexValue);
            const QPointF segmentEndPointValue = centeredPlotPolygon.at((pointIndexValue + 1) % polygonPointCountValue);

            double rayTValue = 0.0;
            if (shaktiChakraIntersectRayWithSegment(shaktiChakraCenterPoint,
                                                    rayDirectionVectorValue,
                                                    segmentStartPointValue,
                                                    segmentEndPointValue,
                                                    rayTValue))
            {
                if (rayTValue < bestRayTValue)
                    bestRayTValue = rayTValue;
            }
        }

        if (std::isfinite(bestRayTValue))
        {
            if (bestRayTValue < minHitDistanceValue)
                minHitDistanceValue = bestRayTValue;
        }
    }

    if (!std::isfinite(minHitDistanceValue))
        return 0.0;

    // bestRayTValue is in "direction vector units" (unit vector), so it is distance in pixels.
    return qMax(0.0, minHitDistanceValue);
}

void ShaktiChakraGraphics::drawShaktiChakra(QPainter &painter,
                                            const QPolygonF &centeredPlotPolygon,
                                            const LayoutData *latData)
{
    if (!latData || centeredPlotPolygon.isEmpty())
        return;

    const ShaktiChakraOptions &shaktiChakraOptionsValue = appData->options().shaktiChakraOptions;

    const double shaktiChakraFillOpacityValue = qBound(0.0, (double)shaktiChakraOptionsValue.fillOpacityValue, 1.0);

    auto shaktiChakraAdjustFillColorOpacityValue = [&](const QColor &baseColorValue) -> QColor
    {
        QColor adjustedColorValue = baseColorValue;
        adjustedColorValue.setAlphaF(qBound(0.0, baseColorValue.alphaF() * shaktiChakraFillOpacityValue, 1.0));
        return adjustedColorValue;
    };

    // Shakti Chakra: extracted from FormDataEntryVaastuMandala.cpp else block.
    painter.save();

    QPainterPath shaktiChakraClipPainterPath;
    shaktiChakraClipPainterPath.addPolygon(centeredPlotPolygon);
    painter.setClipPath(shaktiChakraClipPainterPath);

    // Chakra geometry (fit within the plot polygon)
    const QRectF shaktiChakraBoundingRect = centeredPlotPolygon.boundingRect();
    const QPointF shaktiChakraCenterPoint = shaktiChakraBoundingRect.center();

    auto shaktiChakraFindRayHitPointOnPolygonValue = [&](const double rayDegreeValue) -> QPointF
    {
        const double rayRadianValue = qDegreesToRadians(rayDegreeValue);

        // direction in the same coordinate system: +x right, +y down.
        const QPointF rayDirectionVectorValue(qCos(rayRadianValue), qSin(rayRadianValue));

        double bestRayTValue = std::numeric_limits<double>::infinity();
        const int polygonPointCountValue = centeredPlotPolygon.size();

        for (int pointIndexValue = 0; pointIndexValue < polygonPointCountValue; ++pointIndexValue)
        {
            const QPointF segmentStartPointValue = centeredPlotPolygon.at(pointIndexValue);
            const QPointF segmentEndPointValue = centeredPlotPolygon.at((pointIndexValue + 1) % polygonPointCountValue);

            double rayTValue = 0.0;
            if (shaktiChakraIntersectRayWithSegment(shaktiChakraCenterPoint,
                                                    rayDirectionVectorValue,
                                                    segmentStartPointValue,
                                                    segmentEndPointValue,
                                                    rayTValue))
            {
                if (rayTValue < bestRayTValue)
                    bestRayTValue = rayTValue;
            }
        }

        if (!std::isfinite(bestRayTValue))
            return shaktiChakraCenterPoint;

        return shaktiChakraCenterPoint + rayDirectionVectorValue * bestRayTValue;
    };

    // Compute maximum safe radius inside polygon for this center.
    // Use a safety margin so strokes/text never touch the boundary.
    const double shaktiChakraMaxRadiusInsidePolygonValue =
        shaktiChakraComputeMaxRadiusInsidePolygonByRaySampling(centeredPlotPolygon,
                                                               shaktiChakraCenterPoint,
                                                               360 /* raySampleCountValue */);

    // Fit the OUTERMOST drawn circle inside the polygon.
    // Since degree ring is always ON, the outermost radius is:
    //
    // ring-10 outer: 8.75 * ringWidth
    // degree ring outer: ring-10 outer + (0.06 + 0.55) * ringWidth = 9.36 * ringWidth
    const double shaktiChakraOuterMostRadiusMultiplierInRingWidthValue = 9.36;

    // Safety margin so outlines/text don't touch the clip boundary.
    const double shaktiChakraOuterRadiusSafetyFactorValue = 0.98;

    const double shaktiChakraOuterMostRadiusValue =
        shaktiChakraOuterRadiusSafetyFactorValue * shaktiChakraMaxRadiusInsidePolygonValue;

    if (!(std::isfinite(shaktiChakraOuterMostRadiusValue)) || shaktiChakraOuterMostRadiusValue <= 1.0)
    {
        painter.restore();
        return;
    }

    // Compute ring width from the outermost radius requirement (degree ring included).
    const double shaktiChakraRingWidth =
        shaktiChakraOuterMostRadiusValue / shaktiChakraOuterMostRadiusMultiplierInRingWidthValue;

    // Ring radii (equal-width)
    const double shaktiChakraRing1Radius = 1.0 * shaktiChakraRingWidth;
    const double shaktiChakraRing2InnerRadius = 1.0 * shaktiChakraRingWidth;
    const double shaktiChakraRing2OuterRadius = 2.0 * shaktiChakraRingWidth;
    const double shaktiChakraRing3InnerRadius = 2.0 * shaktiChakraRingWidth;
    const double shaktiChakraRing3OuterRadius = 3.0 * shaktiChakraRingWidth;
    const double shaktiChakraRing4InnerRadius = 3.0 * shaktiChakraRingWidth;
    const double shaktiChakraRing4OuterRadius = 4.0 * shaktiChakraRingWidth;
    const double shaktiChakraRing5InnerRadius = 4.0 * shaktiChakraRingWidth;
    const double shaktiChakraRing5OuterRadius = 5.0 * shaktiChakraRingWidth;

    // Rotation: +90° should move North to the right
    const double northAngleDegree = latData->getNorthAngle();

    // Colors (temporary)
    const QColor brahmaGoldColor(240, 200, 0);
    const QColor northBlueColor(60, 150, 255);
    const QColor eastYellowColor(255, 235, 80);
    const QColor southRedColor(220, 70, 70);
    const QColor westRedColor(220, 70, 70);

    // Merge colors (match Shaktichakra-graphics.txt)
    const QColor mergeRedColor(220, 70, 70);
    const QColor mergeYellowColor(255, 235, 80);
    const QColor mergeLimeGreenColor(160, 220, 80);
    const QColor mergeSkyBlueColor(120, 200, 255);
    const QColor mergeWhiteColor(255, 255, 255);

    // Outline pen for fills
    QPen shaktiChakraFillOutlinePen(QColor(0, 0, 0, 170));
    shaktiChakraFillOutlinePen.setWidthF(1.0);
    painter.setPen(shaktiChakraFillOutlinePen);

    if (shaktiChakraOptionsValue.showRing1Value)
    {
    // Ring-1: Brahma (inside ring-1)
    // painter.setBrush(brahmaGoldColor);
    painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(brahmaGoldColor));

    painter.drawEllipse(shaktiChakraCenterPoint,
                        shaktiChakraRing1Radius * 0.90,
                        shaktiChakraRing1Radius * 0.90);

    // Ring-1 curved center text: one continuous circular phrase.
    {
        QFont shaktiChakraCenterBadgeFont = appData->appSystemFont;
        shaktiChakraCenterBadgeFont.setPointSizeF(qMax(7.0, shaktiChakraCenterBadgeFont.pointSizeF() - 1.0));
        shaktiChakraCenterBadgeFont.setBold(true);
        painter.setPen(QColor(0, 0, 0, 220));

        const double shaktiChakraCenterBadgeCircularTextRadiusValue = shaktiChakraRing1Radius * 0.65;

        shaktiChakraDrawCenterBadgeCircularText(
            painter,
            shaktiChakraCenterPoint,
            shaktiChakraCenterBadgeCircularTextRadiusValue,
            270.0 + northAngleDegree,
            630.0 + northAngleDegree,
            "* BRAHMA STHAN * SUDARSHAN CHAKRA",
            shaktiChakraCenterBadgeFont,
            0.98);
    }

    // Brahma Sthan: draw "+" sign to indicate the four main directions (N/S/E/W)
    {
        const double shaktiChakraBrahmaPlusHalfLength = shaktiChakraRing1Radius * 0.32; // stays well inside the Brahma circle
        const double shaktiChakraBrahmaPlusPenWidthF = qMax(1.0, shaktiChakraRingWidth * 0.08);

        QPen shaktiChakraBrahmaPlusPen(QColor(255, 255, 255, 220)); // subtle white like the badge
        shaktiChakraBrahmaPlusPen.setWidthF(shaktiChakraBrahmaPlusPenWidthF);
        shaktiChakraBrahmaPlusPen.setCapStyle(Qt::RoundCap);

        painter.save();
        painter.setPen(shaktiChakraBrahmaPlusPen);
        painter.setBrush(Qt::NoBrush);

        // Rotate so the "+" aligns with the chakra's northAngleDegree (main directions)
        painter.translate(shaktiChakraCenterPoint);
        painter.rotate(northAngleDegree);

        // Vertical line (North-South)
        painter.drawLine(QPointF(0.0, -shaktiChakraBrahmaPlusHalfLength),
                         QPointF(0.0, shaktiChakraBrahmaPlusHalfLength));

        // Horizontal line (East-West)
        painter.drawLine(QPointF(-shaktiChakraBrahmaPlusHalfLength, 0.0),
                         QPointF(shaktiChakraBrahmaPlusHalfLength, 0.0));

        painter.restore();
    }
    }

    if (shaktiChakraOptionsValue.showRing2Value)
    {
    // Ring-2 (Second circle): 4 equal zones, with pure North as 0°
    // - North Zone: 315° to 45° (wrap) => 45° left + 45° right from 0°
    // - East Zone : 45°  to 135°
    // - South Zone: 135° to 225°
    // - West Zone : 225° to 315°
    // NOTE: all degrees are rotated by northAngleDegree (LayoutData::getNorthAngle()).
    // Ring-2: 4 zones (rotated)
    // painter.setBrush(northBlueColor);

    painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(northBlueColor));
    painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                       shaktiChakraRing2InnerRadius,
                                                       shaktiChakraRing2OuterRadius,
                                                       315.0 + northAngleDegree, 45.0 + northAngleDegree));

    // painter.setBrush(eastYellowColor);
    painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(eastYellowColor));
    painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                       shaktiChakraRing2InnerRadius,
                                                       shaktiChakraRing2OuterRadius,
                                                       45.0 + northAngleDegree, 135.0 + northAngleDegree));

    // painter.setBrush(southRedColor);
    painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(southRedColor));
    painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                       shaktiChakraRing2InnerRadius,
                                                       shaktiChakraRing2OuterRadius,
                                                       135.0 + northAngleDegree, 225.0 + northAngleDegree));

    // painter.setBrush(westRedColor);
    painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(westRedColor));
    painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                       shaktiChakraRing2InnerRadius,
                                                       shaktiChakraRing2OuterRadius,
                                                       225.0 + northAngleDegree, 315.0 + northAngleDegree));

    // Ring-2 labels: mimic HTML textPath behavior (mid-radius, inset arc, centered text).
    {
        QFont shaktiChakraRing2LabelFont = appData->appSystemFont;
        shaktiChakraRing2LabelFont.setPointSizeF(qMax(7.0, shaktiChakraRing2LabelFont.pointSizeF() - 1.0));
        shaktiChakraRing2LabelFont.setBold(true);
        painter.setFont(shaktiChakraRing2LabelFont);
        painter.setPen(QColor(0, 0, 0, 220));

        const double shaktiChakraRing2LabelRadiusValue =
            shaktiChakraRing2InnerRadius + (0.40 * (shaktiChakraRing2OuterRadius - shaktiChakraRing2InnerRadius));
        const double shaktiChakraRing2TextInsetDegreeValue = 8.0;

        struct ShaktiChakraRing2LabelRule
        {
            double startDegreeValue;
            double endDegreeValue;
            const char *labelTextValue;
        };

        const ShaktiChakraRing2LabelRule shaktiChakraRing2LabelRules[] = {
            {315.0, 45.0, "BHUDHAR"},
            {45.0, 135.0, "ARYAMA"},
            {135.0, 225.0, "VIVASVAN"},
            {225.0, 315.0, "MITRA"}};

        for (const ShaktiChakraRing2LabelRule &shaktiChakraRule : shaktiChakraRing2LabelRules)
        {
            shaktiChakraDrawRing2TextOnArc(painter,
                                           shaktiChakraCenterPoint,
                                           shaktiChakraRing2LabelRadiusValue,
                                           shaktiChakraRule.startDegreeValue + shaktiChakraRing2TextInsetDegreeValue + northAngleDegree,
                                           shaktiChakraRule.endDegreeValue - shaktiChakraRing2TextInsetDegreeValue + northAngleDegree,
                                           QString::fromLatin1(shaktiChakraRule.labelTextValue),
                                           shaktiChakraRing2LabelFont);
        }
    }
    }

    // -------- Ring-3 + Ring-4 sector model (32 sectors) --------
    const double shaktiChakraSectorStepDegree = 360.0 / 32.0; // 11.25
    const double shaktiChakraSectorStartOffsetDegree = 0.0;   // sector-1 START boundary is at pure North (0°)

    auto shaktiChakraGetSectorStartDegree = [&](int sectorIndex1To32)
    {
        if (sectorIndex1To32 < 1)
            sectorIndex1To32 = 1;
        if (sectorIndex1To32 > 32)
            sectorIndex1To32 = 32;
        return northAngleDegree + shaktiChakraSectorStartOffsetDegree + (sectorIndex1To32 - 1) * shaktiChakraSectorStepDegree;
    };

    auto shaktiChakraGetSectorEndDegree = [&](int sectorIndex1To32)
    {
        if (sectorIndex1To32 < 1)
            sectorIndex1To32 = 1;
        if (sectorIndex1To32 > 32)
            sectorIndex1To32 = 32;
        return northAngleDegree + shaktiChakraSectorStartOffsetDegree + (sectorIndex1To32)*shaktiChakraSectorStepDegree;
    };

    // Step: apply only two vertical merges across ring-3 and ring-4 to validate geometry
    auto fillSectorAcrossRing3AndRing4 = [&](int sectorIndex1To32, const QColor &fillColorValue)
    {
        const double startDegreeValue = shaktiChakraGetSectorStartDegree(sectorIndex1To32);
        const double endDegreeValue = shaktiChakraGetSectorEndDegree(sectorIndex1To32);
        // painter.setBrush(fillColorValue);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(fillColorValue));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing3InnerRadius,
                                                           shaktiChakraRing4OuterRadius,
                                                           startDegreeValue,
                                                           endDegreeValue));
    };

    // Helper: fill a merged span of consecutive sectors within a single ring band (ring-3 only for now)
    auto fillSectorRangeInSingleRing = [&](double ringInnerRadiusValue,
                                           double ringOuterRadiusValue,
                                           int startSectorIndex1To32,
                                           int endSectorIndex1To32,
                                           const QColor &fillColorValue)
    {
        if (startSectorIndex1To32 > endSectorIndex1To32)
            qSwap(startSectorIndex1To32, endSectorIndex1To32);

        const double startDegreeValue = shaktiChakraGetSectorStartDegree(startSectorIndex1To32);
        const double endDegreeValue = shaktiChakraGetSectorEndDegree(endSectorIndex1To32);

        // painter.setBrush(fillColorValue);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(fillColorValue));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           ringInnerRadiusValue,
                                                           ringOuterRadiusValue,
                                                           startDegreeValue,
                                                           endDegreeValue));
    };

    // ---------------------------
    // Third + Fourth circle merge rules (Temporary number 1..64)
    // Implemented as:
    // - vertical merge when rule is (x, x+32)
    // - ring-3 sector-span merge when rule is (x, y) where y != x+32
    // ---------------------------

    if (shaktiChakraOptionsValue.showRing3AndRing4Value)
    {
    // (1,33) SOMA
    fillSectorAcrossRing3AndRing4(1, mergeRedColor);

    // (2,34) BHUJANG
    fillSectorAcrossRing3AndRing4(2, mergeYellowColor);

    // (3,4) APAHA  (ring-3 only)
    fillSectorRangeInSingleRing(shaktiChakraRing3InnerRadius, shaktiChakraRing3OuterRadius, 3, 4, mergeRedColor);

    // (5,6) AAPAHA VATSA (ring-3 only)
    fillSectorRangeInSingleRing(shaktiChakraRing3InnerRadius, shaktiChakraRing3OuterRadius, 5, 6, mergeRedColor);

    // (7,39) JAYANTI
    fillSectorAcrossRing3AndRing4(7, mergeLimeGreenColor);

    // (8,40) MAHENDRI
    fillSectorAcrossRing3AndRing4(8, mergeLimeGreenColor);

    // (9,41) SURYA
    fillSectorAcrossRing3AndRing4(9, mergeSkyBlueColor);

    // (10,42) SATYA
    fillSectorAcrossRing3AndRing4(10, mergeYellowColor);

    // (11,12) SAVITA (ring-3 only)
    fillSectorRangeInSingleRing(shaktiChakraRing3InnerRadius, shaktiChakraRing3OuterRadius, 11, 12, mergeSkyBlueColor);

    // (13,14) SAVITRA (ring-3 only)
    fillSectorRangeInSingleRing(shaktiChakraRing3InnerRadius, shaktiChakraRing3OuterRadius, 13, 14, mergeYellowColor);

    // (15,47) VITASTA
    fillSectorAcrossRing3AndRing4(15, mergeRedColor);

    // (16,48) GHIHASPATYA
    fillSectorAcrossRing3AndRing4(16, mergeLimeGreenColor);

    // (17,49) YAMA
    fillSectorAcrossRing3AndRing4(17, mergeYellowColor);

    // (18,50) GANDHARVA
    fillSectorAcrossRing3AndRing4(18, mergeSkyBlueColor);

    // (19,20) INDRA (ring-3 only)
    fillSectorRangeInSingleRing(shaktiChakraRing3InnerRadius, shaktiChakraRing3OuterRadius, 19, 20, mergeSkyBlueColor);

    // (21,22) JAYA (ring-3 only)
    fillSectorRangeInSingleRing(shaktiChakraRing3InnerRadius, shaktiChakraRing3OuterRadius, 21, 22, mergeRedColor);

    // (23,55) SUGREEV
    fillSectorAcrossRing3AndRing4(23, mergeRedColor);

    // (24,56) PUSHPDANT
    fillSectorAcrossRing3AndRing4(24, mergeSkyBlueColor);

    // (25,57) VARUN
    fillSectorAcrossRing3AndRing4(25, mergeRedColor);

    // (26,58) ASUR
    fillSectorAcrossRing3AndRing4(26, mergeRedColor);

    // (27,28) RUDRA (ring-3 only)
    fillSectorRangeInSingleRing(shaktiChakraRing3InnerRadius, shaktiChakraRing3OuterRadius, 27, 28, mergeYellowColor);

    // (29,30) RAJYAKSHMA (ring-3 only)
    fillSectorRangeInSingleRing(shaktiChakraRing3InnerRadius, shaktiChakraRing3OuterRadius, 29, 30, mergeSkyBlueColor);

    // (31,63) MUKHYA
    fillSectorAcrossRing3AndRing4(31, mergeSkyBlueColor);

    // (32,64) BHALLAT
    fillSectorAcrossRing3AndRing4(32, mergeYellowColor);
    }


    if (shaktiChakraOptionsValue.showRing3AndRing4Value)
    {
    // ---------------------------
    // Fourth Circle: Unmerged parts (Ring-4 only)
    // Temporary numbers: 33..64 map to sectorIndex1To32 = tempNo - 32
    // These should be drawn only in the Ring-4 band and labeled with the same tangential effect as Ring-3 labels.
    // ---------------------------

    // Helper: fill a single sector in Ring-4 only (no merge into Ring-3)
    auto fillSingleSectorInRing4 = [&](int sectorIndex1To32, const QColor &fillColorValue)
    {
        const double startDegreeValue = shaktiChakraGetSectorStartDegree(sectorIndex1To32);
        const double endDegreeValue = shaktiChakraGetSectorEndDegree(sectorIndex1To32);

        // painter.setBrush(fillColorValue);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(fillColorValue));

        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing4InnerRadius,
                                                           shaktiChakraRing4OuterRadius,
                                                           startDegreeValue,
                                                           endDegreeValue));
    };

    {
        const double shaktiChakraRing4UnmergedLabelRadiusValue =
            (shaktiChakraRing4InnerRadius + shaktiChakraRing4OuterRadius) / 2.0;

        // Match Ring-3/Ring-4 merge label font so Ring-4 unmerged labels look identical in size/style.
        QFont shaktiChakraRing4UnmergedTangentialLabelFontValue = appData->appSystemFont;
        shaktiChakraRing4UnmergedTangentialLabelFontValue.setPointSizeF(
            qMax(4.0, shaktiChakraRing4UnmergedTangentialLabelFontValue.pointSizeF() - 4.0));
        shaktiChakraRing4UnmergedTangentialLabelFontValue.setBold(true);
        painter.setFont(shaktiChakraRing4UnmergedTangentialLabelFontValue);

        struct ShaktiChakraRing4UnmergedLabelRule
        {
            int ring4SectorIndex1To32Value;  // 1..32
            QString labelTextValue;
            QColor fillColorValue;
        };

        const ShaktiChakraRing4UnmergedLabelRule shaktiChakraRing4UnmergedLabelRules[] = {
                                                                                          {35 - 32, "ADITI", mergeLimeGreenColor},
                                                                                          {36 - 32, "DITI", mergeLimeGreenColor},
                                                                                          {37 - 32, "SHIKHI", mergeSkyBlueColor},
                                                                                          {38 - 32, "PARJA\n-NYA", mergeLimeGreenColor},

                                                                                          {43 - 32, "BHRISH", mergeLimeGreenColor},
                                                                                          {44 - 32, "ANTRI\n-KSH", mergeYellowColor},
                                                                                          {45 - 32, "ANIL", mergeYellowColor},
                                                                                          {46 - 32, "PUSHA", mergeSkyBlueColor},

                                                                                          {51 - 32, "BHRING\n-RAJ", mergeYellowColor},
                                                                                          {52 - 32, "MRIG", mergeLimeGreenColor},
                                                                                          {53 - 32, "PITRA", mergeSkyBlueColor},
                                                                                          {54 - 32, "DAUWA\n-RIK", mergeSkyBlueColor},

                                                                                          {59 - 32, "SHOSH", mergeYellowColor},
                                                                                          {60 - 32, "PAPAKSH\n-YAMA", mergeLimeGreenColor},
                                                                                          {61 - 32, "ROG", mergeSkyBlueColor},
                                                                                          {62 - 32, "NAAG", mergeSkyBlueColor},
                                                                                          };

        // Draw fills + tangential labels
        for (const ShaktiChakraRing4UnmergedLabelRule &shaktiChakraRuleValue : shaktiChakraRing4UnmergedLabelRules)
        {
            const int sectorIndex1To32Value = shaktiChakraRuleValue.ring4SectorIndex1To32Value;
            if (sectorIndex1To32Value < 1 || sectorIndex1To32Value > 32)
                continue;

            // Fill Ring-4 only
            fillSingleSectorInRing4(sectorIndex1To32Value, shaktiChakraRuleValue.fillColorValue);

            // Tangential label at sector mid degree
            const double shaktiChakraRuleStartDegreeValue = shaktiChakraGetSectorStartDegree(sectorIndex1To32Value);
            const double shaktiChakraRuleEndDegreeValue = shaktiChakraGetSectorEndDegree(sectorIndex1To32Value);
            const double shaktiChakraRuleMidDegreeValue = (shaktiChakraRuleStartDegreeValue + shaktiChakraRuleEndDegreeValue) / 2.0;

            painter.setPen(shaktiChakraChooseTextColorForFill(shaktiChakraRuleValue.fillColorValue));

            shaktiChakraDrawSingleTangentialLabelAtAngle(painter,
                                                         shaktiChakraCenterPoint,
                                                         shaktiChakraRing4UnmergedLabelRadiusValue,
                                                         shaktiChakraRuleMidDegreeValue,
                                                         shaktiChakraRuleValue.labelTextValue);
        }
    }
    }


    // ---------------------------
    // Fifth circle (Temporary number 65..96): unmerged 32 sectors (color only)
    // Ring-5 band: [4*ringW .. 5*ringW]
    // ---------------------------

    auto fillSingleSectorInRing5 = [&](int sectorIndex1To32, const QColor &fillColorValue)
    {
        const double startDegreeValue = shaktiChakraGetSectorStartDegree(sectorIndex1To32);
        const double endDegreeValue = shaktiChakraGetSectorEndDegree(sectorIndex1To32);

        // painter.setBrush(fillColorValue);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(fillColorValue));

        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing5InnerRadius,
                                                           shaktiChakraRing5OuterRadius,
                                                           startDegreeValue,
                                                           endDegreeValue));
    };

    // Apply Shaktichakra-graphics.txt colors in order 65..96 == sector 1..32
    fillSingleSectorInRing5(1, mergeLimeGreenColor); // 65 N5
    fillSingleSectorInRing5(2, mergeWhiteColor);     // 66 N6
    fillSingleSectorInRing5(3, mergeSkyBlueColor);   // 67 N7
    fillSingleSectorInRing5(4, mergeSkyBlueColor);   // 68 N8

    fillSingleSectorInRing5(5, mergeLimeGreenColor); // 69 E1
    fillSingleSectorInRing5(6, mergeSkyBlueColor);   // 70 E2
    fillSingleSectorInRing5(7, mergeSkyBlueColor);   // 71 E3
    fillSingleSectorInRing5(8, mergeRedColor);       // 72 E4
    fillSingleSectorInRing5(9, mergeLimeGreenColor); // 73 E5
    fillSingleSectorInRing5(10, mergeYellowColor);   // 74 E6
    fillSingleSectorInRing5(11, mergeRedColor);      // 75 E7
    fillSingleSectorInRing5(12, mergeRedColor);      // 76 E8

    fillSingleSectorInRing5(13, mergeRedColor);       // 77 S1
    fillSingleSectorInRing5(14, mergeLimeGreenColor); // 78 S2
    fillSingleSectorInRing5(15, mergeYellowColor);    // 79 (spec typo says E3; use color as given)
    fillSingleSectorInRing5(16, mergeYellowColor);    // 80 S4
    fillSingleSectorInRing5(17, mergeYellowColor);    // 81 S5
    fillSingleSectorInRing5(18, mergeWhiteColor);     // 82 S6
    fillSingleSectorInRing5(19, mergeRedColor);       // 83 S7
    fillSingleSectorInRing5(20, mergeRedColor);       // 84 S8

    fillSingleSectorInRing5(21, mergeWhiteColor);   // 85 W1
    fillSingleSectorInRing5(22, mergeWhiteColor);   // 86 W2
    fillSingleSectorInRing5(23, mergeYellowColor);  // 87 W3
    fillSingleSectorInRing5(24, mergeWhiteColor);   // 88 W4
    fillSingleSectorInRing5(25, mergeYellowColor);  // 89 W5
    fillSingleSectorInRing5(26, mergeYellowColor);  // 90 W6
    fillSingleSectorInRing5(27, mergeWhiteColor);   // 91 W7
    fillSingleSectorInRing5(28, mergeSkyBlueColor); // 92 W8

    fillSingleSectorInRing5(29, mergeWhiteColor); // 93 N1
    fillSingleSectorInRing5(30, mergeWhiteColor); // 94 N2
    fillSingleSectorInRing5(31, mergeWhiteColor); // 95 N3
    fillSingleSectorInRing5(32, mergeWhiteColor); // 96 N4

    // ---------------------------
    // Ring-5 labels (N5..N4, E1..E8, S1..S8, W1..W8)
    // Drawn radially/upright so the words follow the circle.
    // ---------------------------
    {
        QFont shaktiChakraRing5LabelFont = appData->appSystemFont;
        shaktiChakraRing5LabelFont.setPointSizeF(qMax(6.0, shaktiChakraRing5LabelFont.pointSizeF() - 2.0));
        shaktiChakraRing5LabelFont.setBold(true);
        painter.setFont(shaktiChakraRing5LabelFont);

        // Middle radius of ring-5 band
        const double shaktiChakraRing5LabelRadius = (shaktiChakraRing5InnerRadius + shaktiChakraRing5OuterRadius) / 2.0;

        for (int sectorIndex1To32 = 1; sectorIndex1To32 <= 32; ++sectorIndex1To32)
        {
            const QString sectorLabelText = shaktiChakraGetRing5SectorLabelText(sectorIndex1To32);
            if (sectorLabelText.isEmpty())
                continue;

            const double sectorMidDegreeValue =
                (shaktiChakraGetSectorStartDegree(sectorIndex1To32) + shaktiChakraGetSectorEndDegree(sectorIndex1To32)) / 2.0;

            const QPointF labelPoint = shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                                            sectorMidDegreeValue,
                                                                            shaktiChakraRing5LabelRadius);

            const QColor fillColorValue = shaktiChakraGetRing5SectorFillColor(sectorIndex1To32,
                                                                              mergeRedColor,
                                                                              mergeYellowColor,
                                                                              mergeLimeGreenColor,
                                                                              mergeSkyBlueColor,
                                                                              mergeWhiteColor);
            const QColor textColorValue = shaktiChakraChooseTextColorForFill(fillColorValue);
            painter.setPen(textColorValue);

            shaktiChakraDrawRadialUprightLabelAtPoint(painter,
                                                      labelPoint,
                                                      sectorMidDegreeValue,
                                                      sectorLabelText);
        }
    }


    // ---------------------------
    // Sixth Circle (Temporary number - 97 to 128)
    // Merge pairs and fill colors as per Shaktichakra-graphics.txt
    // Ring-6 band: [5*ringW .. 6*ringW]
    // ---------------------------
    const double shaktiChakraRing6InnerRadius = 5.0 * shaktiChakraRingWidth;
    const double shaktiChakraRing6OuterRadius = 6.0 * shaktiChakraRingWidth;

    // Seventh circle radii (Direction strip) - declare in outer scope so debug degree ring can use it
    const double shaktiChakraRing7InnerRadius = shaktiChakraRing6OuterRadius;
    const double shaktiChakraRing7Width = 0.65 * shaktiChakraRingWidth; // keep r wider ring-7
    const double shaktiChakraRing7OuterRadius = shaktiChakraRing7InnerRadius + shaktiChakraRing7Width;

    // Eighth circle radii (Body part strip) - declare in outer scope so debug degree ring can use it
    const double shaktiChakraRing8InnerRadius = shaktiChakraRing7OuterRadius;
    const double shaktiChakraRing8Width = 0.70 * shaktiChakraRingWidth;
    const double shaktiChakraRing8OuterRadius = shaktiChakraRing8InnerRadius + shaktiChakraRing8Width;

    // Ninth circle radii (Body Nature strip) - declare in outer scope so later rings/debug ring can use it
    const double shaktiChakraRing9InnerRadius = shaktiChakraRing8OuterRadius;
    const double shaktiChakraRing9Width = 0.70 * shaktiChakraRingWidth;
    const double shaktiChakraRing9OuterRadius = shaktiChakraRing9InnerRadius + shaktiChakraRing9Width;

    const double shaktiChakraRing10InnerRadius = shaktiChakraRing9OuterRadius;
    const double shaktiChakraRing10Width = 0.70 * shaktiChakraRingWidth;
    const double shaktiChakraRing10OuterRadius = shaktiChakraRing10InnerRadius + shaktiChakraRing10Width;

    if (shaktiChakraOptionsValue.showRing6Value)
    {
    // Helper: fill a merged span of consecutive sectors within ring-6.
    // Special-case: wrap merge (32,1) must be drawn as two parts.
    auto fillSectorRangeInRing6 = [&](int startSectorIndex1To32,
                                      int endSectorIndex1To32,
                                      const QColor &fillColorValue)
    {
        // Wrap case (128,97) => sectors (32,1)
        if (startSectorIndex1To32 == 32 && endSectorIndex1To32 == 1)
        {
            const double startDegreeValueA = shaktiChakraGetSectorStartDegree(32);
            const double endDegreeValueA = shaktiChakraGetSectorEndDegree(32);

            // painter.setBrush(fillColorValue);
            painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(fillColorValue));
            painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                               shaktiChakraRing6InnerRadius,
                                                               shaktiChakraRing6OuterRadius,
                                                               startDegreeValueA,
                                                               endDegreeValueA));

            const double startDegreeValueB = shaktiChakraGetSectorStartDegree(1);
            const double endDegreeValueB = shaktiChakraGetSectorEndDegree(1);

            // painter.setBrush(fillColorValue);
            painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(fillColorValue));

            painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                               shaktiChakraRing6InnerRadius,
                                                               shaktiChakraRing6OuterRadius,
                                                               startDegreeValueB,
                                                               endDegreeValueB));
            return;
        }

        if (startSectorIndex1To32 > endSectorIndex1To32)
            qSwap(startSectorIndex1To32, endSectorIndex1To32);

        const double startDegreeValue = shaktiChakraGetSectorStartDegree(startSectorIndex1To32);
        const double endDegreeValue = shaktiChakraGetSectorEndDegree(endSectorIndex1To32);

        // painter.setBrush(fillColorValue);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(fillColorValue));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing6InnerRadius,
                                                           shaktiChakraRing6OuterRadius,
                                                           startDegreeValue,
                                                           endDegreeValue));
    };

    painter.save();
    painter.setPen(Qt::NoPen);

    // Temporary number -> ring-6 sector index mapping:
    // 97 -> 1, 98 -> 2, ... 128 -> 32
    // Each rule {a,b,...} becomes sector indices (a-96, b-96).

    // {98,99,HEALTH IMMUNITY, SKY BLUE} => (2,3)
    fillSectorRangeInRing6(2, 3, mergeSkyBlueColor);

    // {100,101,IDEAS VISION,SKY BLUE} => (4,5)
    fillSectorRangeInRing6(4, 5, mergeSkyBlueColor);

    // {102,103,LEISURE JOY,LIME GREEN} => (6,7)
    fillSectorRangeInRing6(6, 7, mergeLimeGreenColor);

    // {104,105,SOCIAL ASSOCIATIONS,LIME GREEN} => (8,9)
    fillSectorRangeInRing6(8, 9, mergeLimeGreenColor);

    // {106,107,ANALYSIS CHURNING,LIME GREEN} => (10,11)
    fillSectorRangeInRing6(10, 11, mergeLimeGreenColor);

    // {108,109,FIRE CASH LIQUIDITY,RED} => (12,13)
    fillSectorRangeInRing6(12, 13, mergeRedColor);

    // {110,111,POWER CONFIDENCE,RED} => (14,15)
    fillSectorRangeInRing6(14, 15, mergeRedColor);

    // {112,113,RELAXATION FAME,RED} => (16,17)
    fillSectorRangeInRing6(16, 17, mergeRedColor);

    // {114,115,LETGO SPENDING DISPOSAL,YELLOW} => (18,19)
    fillSectorRangeInRing6(18, 19, mergeYellowColor);

    // {116,117,RELATIONSHIP SKILLS,YELLOW} => (20,21)
    fillSectorRangeInRing6(20, 21, mergeYellowColor);

    // {118,119,EDUCATION SAVING, WHITE} => (22,23)
    fillSectorRangeInRing6(22, 23, mergeWhiteColor);

    // {120,121,GAIN FULFILLMENT,WHITE} => (24,25)
    fillSectorRangeInRing6(24, 25, mergeWhiteColor);

    // {122,123,DEPRESSION DETOX,WHITE} => (26,27)
    fillSectorRangeInRing6(26, 27, mergeWhiteColor);

    // {124,125,BANK SUPPORT,WHITE} => (28,29)
    fillSectorRangeInRing6(28, 29, mergeWhiteColor);

    // {126,127,SEX ATTRACTION,SKY BLUE} => (30,31)
    fillSectorRangeInRing6(30, 31, mergeSkyBlueColor);

    // {128,97,MONEY OPPORTUNITIES,SKY BLUE} => (32,1) wrap
    fillSectorRangeInRing6(32, 1, mergeSkyBlueColor);

    painter.restore();

    // -------- Divider lines for ring-6 (pair boundaries only; 16 lines) --------
    {
        QPen shaktiChakraRing6DividerPen(QColor(0, 0, 0, 110));
        shaktiChakraRing6DividerPen.setWidthF(1.0);
        painter.setPen(shaktiChakraRing6DividerPen);

        // Shift by one sector so ring-6 boundaries align with ring-5 (e.g., between N1-N2, not N2-N3)
        for (int sectorLineIndex = 1; sectorLineIndex < 32; sectorLineIndex += 2)
        {
            const double degreeValue = northAngleDegree + shaktiChakraSectorStartOffsetDegree + sectorLineIndex * shaktiChakraSectorStepDegree;

            const QPointF lineStartPoint = shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                                                degreeValue,
                                                                                shaktiChakraRing6InnerRadius);
            const QPointF lineEndPoint = shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                                              degreeValue,
                                                                              shaktiChakraRing6OuterRadius);
            painter.drawLine(lineStartPoint, lineEndPoint);
        }
    }

    // ---------------------------
    // Ring-6 labels (97..128 merged pairs)
    // Two-line labels rendered radially/upright to keep the circle readable.
    // ---------------------------
    {
        QFont shaktiChakraRing6LabelFont = appData->appSystemFont;
        shaktiChakraRing6LabelFont.setPointSizeF(qMax(7.0, shaktiChakraRing6LabelFont.pointSizeF() - 3.0));
        shaktiChakraRing6LabelFont.setBold(true);
        painter.setFont(shaktiChakraRing6LabelFont);

        // Use mid-band radius so all labels form a consistent circle
        const double shaktiChakraRing6LabelRadius =
            shaktiChakraRing6InnerRadius + (0.40 * shaktiChakraRingWidth);

        struct ShaktiChakraRing6LabelRule
        {
            int startSectorIndex1To32;
            int endSectorIndex1To32;
            QString labelText; // two lines via '\n'
            QColor fillColor;
        };

        const ShaktiChakraRing6LabelRule shaktiChakraRing6LabelRules[] = {
            {2, 3, "HEALTH\nIMMUNITY", mergeSkyBlueColor},
            {4, 5, "IDEAS\nVISION", mergeSkyBlueColor},
            {6, 7, "LEISURE\nJOY", mergeLimeGreenColor},
            {8, 9, "SOCIAL\nASSOCIATIONS", mergeLimeGreenColor},
            {10, 11, "ANALYSIS\nCHURNING", mergeLimeGreenColor},
            {12, 13, "FIRE CASH\nLIQUIDITY", mergeRedColor},
            {14, 15, "POWER\nCONFIDENCE", mergeRedColor},
            {16, 17, "RELAXATION\nFAME", mergeRedColor},
            {18, 19, "LETGO SPEND\n-ING DISPOSAL", mergeYellowColor},
            {20, 21, "RELATIONSHIP\nSKILLS", mergeYellowColor},
            {22, 23, "EDUCATION\nSAVING", mergeWhiteColor},
            {24, 25, "GAIN\nFULFILLMENT", mergeWhiteColor},
            {26, 27, "DEPRESSION\nDETOX", mergeWhiteColor},
            {28, 29, "BANK\nSUPPORT", mergeWhiteColor},
            {30, 31, "SEX\nATTRACTION", mergeSkyBlueColor},
            {32, 1, "MONEY\nOPPORTUNITIES", mergeSkyBlueColor}};

        for (const ShaktiChakraRing6LabelRule &shaktiChakraRule : shaktiChakraRing6LabelRules)
        {
            const QColor shaktiChakraTextColorValue =
                shaktiChakraChooseTextColorForFill(shaktiChakraRule.fillColor);

            painter.setPen(shaktiChakraTextColorValue);

            // Curved (arc-following) two-line labels for Ring-6, using the existing Ring-2 arc text helper.
            // Line-0 (e.g. "MONEY") goes towards outer ring-7 (larger radius).
            // Line-1 (e.g. "OPPORTUNITIES") goes towards ring-5 (smaller radius).

            // 1) Compute pair start/end degrees (needed for arc text)
            double shaktiChakraPairStartDegreeValue =
                shaktiChakraNormalizeDegree0To360(shaktiChakraGetSectorStartDegree(shaktiChakraRule.startSectorIndex1To32));

            double shaktiChakraPairEndDegreeValue =
                shaktiChakraNormalizeDegree0To360(shaktiChakraGetSectorEndDegree(shaktiChakraRule.endSectorIndex1To32));

            if (shaktiChakraRule.startSectorIndex1To32 == 32 && shaktiChakraRule.endSectorIndex1To32 == 1)
            {
                // Make the wrap pair a continuous arc across 360
                shaktiChakraPairStartDegreeValue = shaktiChakraGetSectorStartDegree(32);
                shaktiChakraPairEndDegreeValue = shaktiChakraGetSectorEndDegree(1) + 360.0;
            }
            else if (shaktiChakraPairEndDegreeValue <= shaktiChakraPairStartDegreeValue)
            {
                shaktiChakraPairEndDegreeValue += 360.0;
            }

            // 2) Split text into two lines
            const QStringList shaktiChakraRing6LabelLinesValue =
                shaktiChakraRule.labelText.split('\n', Qt::KeepEmptyParts);

            const QString shaktiChakraOuterArcLineTextValue =
                (shaktiChakraRing6LabelLinesValue.size() >= 1) ? shaktiChakraRing6LabelLinesValue.at(0).trimmed() : QString();

            const QString shaktiChakraInnerArcLineTextValue =
                (shaktiChakraRing6LabelLinesValue.size() >= 2) ? shaktiChakraRing6LabelLinesValue.at(1).trimmed() : QString();

            // 3) Two radii around your existing Ring-6 label radius
            const double shaktiChakraRing6CurvedLabelLineRadiusStepValue = 0.25 * shaktiChakraRingWidth;

            const double shaktiChakraRing6OuterArcTextRadiusValue =
                shaktiChakraRing6LabelRadius + (0.50 * shaktiChakraRing6CurvedLabelLineRadiusStepValue);

            const double shaktiChakraRing6InnerArcTextRadiusValue =
                shaktiChakraRing6LabelRadius - (0.50 * shaktiChakraRing6CurvedLabelLineRadiusStepValue);

            // 4) Inset so text doesn't collide with the divider lines (pair spans only 22.5°)
            const double shaktiChakraRing6CurvedLabelTextInsetDegreeValue = 2.0;

            const double shaktiChakraArcStartDegreeValue =
                shaktiChakraPairStartDegreeValue + shaktiChakraRing6CurvedLabelTextInsetDegreeValue;

            const double shaktiChakraArcEndDegreeValue =
                shaktiChakraPairEndDegreeValue - shaktiChakraRing6CurvedLabelTextInsetDegreeValue;

            // 5) Draw on arcs (curve effect)
            if (!shaktiChakraOuterArcLineTextValue.isEmpty())
            {
                shaktiChakraDrawRing2TextOnArc(painter,
                                               shaktiChakraCenterPoint,
                                               shaktiChakraRing6OuterArcTextRadiusValue,
                                               shaktiChakraArcStartDegreeValue,
                                               shaktiChakraArcEndDegreeValue,
                                               shaktiChakraOuterArcLineTextValue,
                                               shaktiChakraRing6LabelFont);
            }

            if (!shaktiChakraInnerArcLineTextValue.isEmpty())
            {
                shaktiChakraDrawRing2TextOnArc(painter,
                                               shaktiChakraCenterPoint,
                                               shaktiChakraRing6InnerArcTextRadiusValue,
                                               shaktiChakraArcStartDegreeValue,
                                               shaktiChakraArcEndDegreeValue,
                                               shaktiChakraInnerArcLineTextValue,
                                               shaktiChakraRing6LabelFont);
            }
        }
    }

    }

    if (shaktiChakraOptionsValue.showRing7Value)
    {
    // ---------------------------
    // Seventh Circle: Direction strip (16 segments)
    // NORTH centered at 0° (pure North), like the reference.
    // ---------------------------
    {
        const QString shaktiChakraRing7DirectionLabels[16] = {
            "NORTH", "NNE", "NE", "ENE",
            "EAST", "ESE", "SE", "SSE",
            "SOUTH", "SSW", "SW", "WSW",
            "WEST", "WNW", "NW", "NNW"};

        const double shaktiChakraDirectionStripStepDegree = 360.0 / 16.0;                                       // 22.5
        const double shaktiChakraDirectionStripStartOffsetDegree = -shaktiChakraDirectionStripStepDegree / 2.0; // -11.25

        // Draw fills for ring-7 cells
        painter.save();
        painter.setPen(Qt::NoPen);
        // painter.setBrush(QColor(255, 255, 255));
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(QColor(255, 255, 255)));

        for (int directionIndex0To15 = 0; directionIndex0To15 < 16; ++directionIndex0To15)
        {
            const double startDegreeValue =
                northAngleDegree + shaktiChakraDirectionStripStartOffsetDegree + directionIndex0To15 * shaktiChakraDirectionStripStepDegree;

            const double endDegreeValue = startDegreeValue + shaktiChakraDirectionStripStepDegree;

            painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                               shaktiChakraRing7InnerRadius,
                                                               shaktiChakraRing7OuterRadius,
                                                               startDegreeValue,
                                                               endDegreeValue));
        }
        painter.restore();

        // Divider lines for ring-7: 16 boundaries
        {
            QPen shaktiChakraRing7DividerPen(QColor(0, 0, 0, 110));
            shaktiChakraRing7DividerPen.setWidthF(1.0);
            painter.setPen(shaktiChakraRing7DividerPen);

            for (int directionBoundaryIndex0To15 = 0; directionBoundaryIndex0To15 < 16; ++directionBoundaryIndex0To15)
            {
                const double boundaryDegreeValue =
                    northAngleDegree + shaktiChakraDirectionStripStartOffsetDegree + directionBoundaryIndex0To15 * shaktiChakraDirectionStripStepDegree;

                const QPointF lineStartPoint = shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                                                    boundaryDegreeValue,
                                                                                    shaktiChakraRing7InnerRadius);
                const QPointF lineEndPoint = shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                                                  boundaryDegreeValue,
                                                                                  shaktiChakraRing7OuterRadius);
                painter.drawLine(lineStartPoint, lineEndPoint);
            }
        }

        // Ring-7 labels: radial/upright using shared helper; NORTH at 0°
        {
            QFont shaktiChakraRing7LabelFont = appData->appSystemFont;
            shaktiChakraRing7LabelFont.setPointSizeF(qMax(6.0, shaktiChakraRing7LabelFont.pointSizeF() - 2.0));
            shaktiChakraRing7LabelFont.setBold(true);
            painter.setFont(shaktiChakraRing7LabelFont);

            const double shaktiChakraRing7LabelRadius =
                (shaktiChakraRing7InnerRadius + shaktiChakraRing7OuterRadius) / 2.0;

            painter.setPen(QColor(0, 0, 0));

            for (int directionIndex0To15 = 0; directionIndex0To15 < 16; ++directionIndex0To15)
            {
                const double midDegreeValue =
                    northAngleDegree + directionIndex0To15 * shaktiChakraDirectionStripStepDegree;

                const QPointF labelPointValue =
                    shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                         midDegreeValue,
                                                         shaktiChakraRing7LabelRadius);

                shaktiChakraDrawRadialUprightLabelAtPoint(painter,
                                                          labelPointValue,
                                                          midDegreeValue,
                                                          shaktiChakraRing7DirectionLabels[directionIndex0To15]);
            }
        }

        // Draw inner/outer circles for ring-7
        painter.setBrush(Qt::NoBrush);
        QPen shaktiChakraRing7OutlinePen(QColor(0, 0, 0, 120));
        shaktiChakraRing7OutlinePen.setWidthF(1.0);
        painter.setPen(shaktiChakraRing7OutlinePen);

        painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraRing7InnerRadius, shaktiChakraRing7InnerRadius);
        painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraRing7OuterRadius, shaktiChakraRing7OuterRadius);
    }
    }

    if (shaktiChakraOptionsValue.showRing8Value)
    {
    // ---------------------------
    // Extended Circle: Body part strip (12 segments, 30° each)
    // Labels are radial/upright (same style as Ring-7), supports '\n'.
    // ---------------------------
    {
        const QString shaktiChakraRing8BodyPartLabels[12] = {
            "KIDNEY",
            "PERICARDIUM",
            "CIRCULATION",
            "LIVER",
            "GALL BLADDER",
            "SPLEEN",
            "STOMACH",
            "HEART",
            "LUNG",
            "COLON",
            "INTESTINE",
            "BLADDER"};

        const double shaktiChakraRing8StepDegree = 360.0 / 12.0; // 30.0

        // NOTE: ring-8 radii are declared earlier in outer scope:
        // shaktiChakraRing8InnerRadius, shaktiChakraRing8Width, shaktiChakraRing8OuterRadius

        // Fill segments
        painter.save();
        painter.setPen(Qt::NoPen);
        // painter.setBrush(QColor(255, 255, 255));
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(QColor(255, 255, 255)));

        for (int bodyPartIndex0To11 = 0; bodyPartIndex0To11 < 12; ++bodyPartIndex0To11)
        {
            const double startDegreeValue = northAngleDegree + bodyPartIndex0To11 * shaktiChakraRing8StepDegree;
            const double endDegreeValue = startDegreeValue + shaktiChakraRing8StepDegree;

            painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                               shaktiChakraRing8InnerRadius,
                                                               shaktiChakraRing8OuterRadius,
                                                               startDegreeValue,
                                                               endDegreeValue));
        }
        painter.restore();

        // Divider lines
        {
            QPen shaktiChakraRing8DividerPen(QColor(0, 0, 0, 110));
            shaktiChakraRing8DividerPen.setWidthF(1.0);
            painter.setPen(shaktiChakraRing8DividerPen);

            for (int bodyPartBoundaryIndex0To11 = 0; bodyPartBoundaryIndex0To11 < 12; ++bodyPartBoundaryIndex0To11)
            {
                const double boundaryDegreeValue = northAngleDegree + bodyPartBoundaryIndex0To11 * shaktiChakraRing8StepDegree;

                const QPointF lineStartPointValue =
                    shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                         boundaryDegreeValue,
                                                         shaktiChakraRing8InnerRadius);

                const QPointF lineEndPointValue =
                    shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                         boundaryDegreeValue,
                                                         shaktiChakraRing8OuterRadius);

                painter.drawLine(lineStartPointValue, lineEndPointValue);
            }
        }

        // Labels (radial/upright)
        {
            QFont shaktiChakraRing8LabelFont = appData->appSystemFont;
            shaktiChakraRing8LabelFont.setPointSizeF(qMax(7.0, shaktiChakraRing8LabelFont.pointSizeF() - 2.0));
            shaktiChakraRing8LabelFont.setBold(true);
            painter.setFont(shaktiChakraRing8LabelFont);
            painter.setPen(QColor(0, 0, 0));

            // Position slightly closer to inner edge (as  requested earlier)
            const double shaktiChakraRing8LabelRadius =
                shaktiChakraRing8InnerRadius + (0.40 * shaktiChakraRing8Width);

            for (int bodyPartIndex0To11 = 0; bodyPartIndex0To11 < 12; ++bodyPartIndex0To11)
            {
                // Curved (arc-following) label like Ring-2.
                // Use the full 30° sector span with a small inset so text doesn't collide with divider lines.
                const double shaktiChakraRing8TextInsetDegreeValue = 3.0;

                const double shaktiChakraRing8SectorStartDegreeValue =
                    northAngleDegree + bodyPartIndex0To11 * shaktiChakraRing8StepDegree;

                const double shaktiChakraRing8SectorEndDegreeValue =
                    shaktiChakraRing8SectorStartDegreeValue + shaktiChakraRing8StepDegree;

                shaktiChakraDrawRing2TextOnArc(painter,
                                               shaktiChakraCenterPoint,
                                               shaktiChakraRing8LabelRadius,
                                               shaktiChakraRing8SectorStartDegreeValue + shaktiChakraRing8TextInsetDegreeValue,
                                               shaktiChakraRing8SectorEndDegreeValue - shaktiChakraRing8TextInsetDegreeValue,
                                               shaktiChakraRing8BodyPartLabels[bodyPartIndex0To11],
                                               shaktiChakraRing8LabelFont);
            }
        }

        // Outline circles
        {
            painter.setBrush(Qt::NoBrush);
            QPen shaktiChakraRing8OutlinePen(QColor(0, 0, 0, 120));
            shaktiChakraRing8OutlinePen.setWidthF(1.0);
            painter.setPen(shaktiChakraRing8OutlinePen);

            painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraRing8InnerRadius, shaktiChakraRing8InnerRadius);
            painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraRing8OuterRadius, shaktiChakraRing8OuterRadius);
        }
    }
    }

    if (shaktiChakraOptionsValue.showRing9Value)
    {
    // ---------------------------
    // Extended Circle: Body Nature strip (3 segments)
    // ●KAPH  (SKY BLUE): 330° to 90°
    // ●PITTA (YELLOW)  : 90° to 210°
    // ●VAAT  (LIGHT RUST RED): 210° to 330°
    // Labels are radial using the shared radial label helper.
    // ---------------------------
    {
        // // Ring-9 radii: just outside ring-8
        // const double shaktiChakraRing9InnerRadius = shaktiChakraRing8OuterRadius;
        // const double shaktiChakraRing9Width = 0.70 * shaktiChakraRingWidth;
        // const double shaktiChakraRing9OuterRadius = shaktiChakraRing9InnerRadius + shaktiChakraRing9Width;

        // Colors (reuse merge palette + add a light rust red for VAAT)
        const QColor shaktiChakraBodyNatureKaphColor = mergeSkyBlueColor;
        const QColor shaktiChakraBodyNaturePittaColor = mergeYellowColor;
        const QColor shaktiChakraBodyNatureVaatColor(210, 120, 90); // light rust red (tweak if  have an official one)

        // Fill segments
        painter.save();
        painter.setPen(Qt::NoPen);

        // KAPH: 330 -> 90 (wrap)
        // painter.setBrush(shaktiChakraBodyNatureKaphColor);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(shaktiChakraBodyNatureKaphColor));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing9InnerRadius,
                                                           shaktiChakraRing9OuterRadius,
                                                           northAngleDegree + 330.0,
                                                           northAngleDegree + 360.0));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing9InnerRadius,
                                                           shaktiChakraRing9OuterRadius,
                                                           northAngleDegree + 0.0,
                                                           northAngleDegree + 90.0));

        // PITTA: 90 -> 210
        // painter.setBrush(shaktiChakraBodyNaturePittaColor);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(shaktiChakraBodyNaturePittaColor));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing9InnerRadius,
                                                           shaktiChakraRing9OuterRadius,
                                                           northAngleDegree + 90.0,
                                                           northAngleDegree + 210.0));

        // VAAT: 210 -> 330
        // painter.setBrush(shaktiChakraBodyNatureVaatColor);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(shaktiChakraBodyNatureVaatColor));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing9InnerRadius,
                                                           shaktiChakraRing9OuterRadius,
                                                           northAngleDegree + 210.0,
                                                           northAngleDegree + 330.0));

        painter.restore();

        // Boundary lines at 90, 210, 330
        {
            QPen shaktiChakraRing9DividerPen(QColor(0, 0, 0, 110));
            shaktiChakraRing9DividerPen.setWidthF(1.0);
            painter.setPen(shaktiChakraRing9DividerPen);

            const double shaktiChakraBodyNatureBoundaryDegrees[3] = {90.0, 210.0, 330.0};
            for (int boundaryIndexValue = 0; boundaryIndexValue < 3; ++boundaryIndexValue)
            {
                const double boundaryDegreeValue = northAngleDegree + shaktiChakraBodyNatureBoundaryDegrees[boundaryIndexValue];

                const QPointF lineStartPointValue =
                    shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                         boundaryDegreeValue,
                                                         shaktiChakraRing9InnerRadius);

                const QPointF lineEndPointValue =
                    shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                         boundaryDegreeValue,
                                                         shaktiChakraRing9OuterRadius);

                painter.drawLine(lineStartPointValue, lineEndPointValue);
            }
        }

        // Labels at segment mid angles:
        // KAPH mid = 30°, PITTA mid = 150°, VAAT mid = 270°
        {
            QFont shaktiChakraRing9LabelFont = appData->appSystemFont;
            shaktiChakraRing9LabelFont.setPointSizeF(qMax(7.0, shaktiChakraRing9LabelFont.pointSizeF() - 2.0));
            shaktiChakraRing9LabelFont.setBold(true);
            painter.setFont(shaktiChakraRing9LabelFont);

            const double shaktiChakraRing9LabelRadius =
                shaktiChakraRing9InnerRadius + (0.55 * shaktiChakraRing9Width);

            struct ShaktiChakraBodyNatureLabelRule
            {
                double midDegreeValue0To360;
                QString labelText;
                QColor fillColor;
            };

            const ShaktiChakraBodyNatureLabelRule shaktiChakraBodyNatureLabelRules[] = {
                {30.0, "KAPH", shaktiChakraBodyNatureKaphColor},
                {150.0, "PITTA", shaktiChakraBodyNaturePittaColor},
                {270.0, "VAAT", shaktiChakraBodyNatureVaatColor}};

            for (const ShaktiChakraBodyNatureLabelRule &shaktiChakraRule : shaktiChakraBodyNatureLabelRules)
            {
                const double shaktiChakraMidDegreeValue = northAngleDegree + shaktiChakraRule.midDegreeValue0To360;

                const QPointF shaktiChakraLabelPointValue =
                    shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                         shaktiChakraMidDegreeValue,
                                                         shaktiChakraRing9LabelRadius);

                const QColor shaktiChakraTextColorValue = shaktiChakraChooseTextColorForFill(shaktiChakraRule.fillColor);
                painter.setPen(shaktiChakraTextColorValue);

                shaktiChakraDrawRadialUprightLabelAtPoint(painter,
                                                          shaktiChakraLabelPointValue,
                                                          shaktiChakraMidDegreeValue,
                                                          shaktiChakraRule.labelText);
            }
        }

        // Outline circles
        {
            painter.setBrush(Qt::NoBrush);
            QPen shaktiChakraRing9OutlinePen(QColor(0, 0, 0, 120));
            shaktiChakraRing9OutlinePen.setWidthF(1.0);
            painter.setPen(shaktiChakraRing9OutlinePen);

            painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraRing9InnerRadius, shaktiChakraRing9InnerRadius);
            painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraRing9OuterRadius, shaktiChakraRing9OuterRadius);
        }
    }
    }

    if (shaktiChakraOptionsValue.showRing10Value)
    {
    // ---------------------------
    // Extended Circle: Gundharm strip (3 segments)
    // ●SATAVA (YELLOW): 270° to 30° (wrap)
    // ●TAMAS (LIGHT RUST RED): 30° to 150°
    // ●RAJAS (RED) : 150° to 270°
    // Labels are radial using the shared radial label helper.
    // ---------------------------
    {
        // // Ring-10 radii: just outside ring-9
        // const double shaktiChakraRing10InnerRadius = shaktiChakraRing9OuterRadius;
        // const double shaktiChakraRing10Width = 0.70 * shaktiChakraRingWidth;
        // const double shaktiChakraRing10OuterRadius = shaktiChakraRing10InnerRadius + shaktiChakraRing10Width;

        // Colors
        const QColor shaktiChakraGundharmSatavaColor = mergeYellowColor;
        const QColor shaktiChakraGundharmTamasColor(210, 120, 90); // same light rust red as ring-9 VAAT
        const QColor shaktiChakraGundharmRajasColor = mergeRedColor;

        // Fill segments
        painter.save();
        painter.setPen(Qt::NoPen);

        // SATAVA: 270 -> 30 (wrap)
        // painter.setBrush(shaktiChakraGundharmSatavaColor);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(shaktiChakraGundharmSatavaColor));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing10InnerRadius,
                                                           shaktiChakraRing10OuterRadius,
                                                           northAngleDegree + 270.0,
                                                           northAngleDegree + 360.0));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing10InnerRadius,
                                                           shaktiChakraRing10OuterRadius,
                                                           northAngleDegree + 0.0,
                                                           northAngleDegree + 30.0));

        // TAMAS: 30 -> 150
        // painter.setBrush(shaktiChakraGundharmTamasColor);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(shaktiChakraGundharmTamasColor));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing10InnerRadius,
                                                           shaktiChakraRing10OuterRadius,
                                                           northAngleDegree + 30.0,
                                                           northAngleDegree + 150.0));

        // RAJAS: 150 -> 270
        // painter.setBrush(shaktiChakraGundharmRajasColor);
        painter.setBrush(shaktiChakraAdjustFillColorOpacityValue(shaktiChakraGundharmRajasColor));
        painter.drawPath(shaktiChakraCreateDonutSectorPath(shaktiChakraCenterPoint,
                                                           shaktiChakraRing10InnerRadius,
                                                           shaktiChakraRing10OuterRadius,
                                                           northAngleDegree + 150.0,
                                                           northAngleDegree + 270.0));

        painter.restore();

        // Boundary lines at 30, 150, 270
        {
            QPen shaktiChakraRing10DividerPen(QColor(0, 0, 0, 110));
            shaktiChakraRing10DividerPen.setWidthF(1.0);
            painter.setPen(shaktiChakraRing10DividerPen);

            const double shaktiChakraGundharmBoundaryDegrees[3] = {30.0, 150.0, 270.0};
            for (int boundaryIndexValue = 0; boundaryIndexValue < 3; ++boundaryIndexValue)
            {
                const double boundaryDegreeValue = northAngleDegree + shaktiChakraGundharmBoundaryDegrees[boundaryIndexValue];

                const QPointF lineStartPointValue =
                    shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                         boundaryDegreeValue,
                                                         shaktiChakraRing10InnerRadius);

                const QPointF lineEndPointValue =
                    shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                         boundaryDegreeValue,
                                                         shaktiChakraRing10OuterRadius);

                painter.drawLine(lineStartPointValue, lineEndPointValue);
            }
        }

        // Labels at segment mid angles:
        // SATAVA mid = 300°, TAMAS mid = 90°, RAJAS mid = 210°
        {
            QFont shaktiChakraRing10LabelFont = appData->appSystemFont;
            shaktiChakraRing10LabelFont.setPointSizeF(qMax(7.0, shaktiChakraRing10LabelFont.pointSizeF() - 2.0));
            shaktiChakraRing10LabelFont.setBold(true);
            painter.setFont(shaktiChakraRing10LabelFont);

            const double shaktiChakraRing10LabelRadius =
                shaktiChakraRing10InnerRadius + (0.55 * shaktiChakraRing10Width);

            struct ShaktiChakraGundharmLabelRule
            {
                double midDegreeValue0To360;
                QString labelText;
                QColor fillColor;
            };

            const ShaktiChakraGundharmLabelRule shaktiChakraGundharmLabelRules[] = {
                {300.0, "SATAVA", shaktiChakraGundharmSatavaColor},
                {90.0, "TAMAS", shaktiChakraGundharmTamasColor},
                {210.0, "RAJAS", shaktiChakraGundharmRajasColor}};

            for (const ShaktiChakraGundharmLabelRule &shaktiChakraRule : shaktiChakraGundharmLabelRules)
            {
                const double shaktiChakraMidDegreeValue = northAngleDegree + shaktiChakraRule.midDegreeValue0To360;

                const QPointF shaktiChakraLabelPointValue =
                    shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                         shaktiChakraMidDegreeValue,
                                                         shaktiChakraRing10LabelRadius);

                const QColor shaktiChakraTextColorValue = shaktiChakraChooseTextColorForFill(shaktiChakraRule.fillColor);
                painter.setPen(shaktiChakraTextColorValue);

                shaktiChakraDrawRadialUprightLabelAtPoint(painter,
                                                          shaktiChakraLabelPointValue,
                                                          shaktiChakraMidDegreeValue,
                                                          shaktiChakraRule.labelText);
            }
        }

        // Outline circles
        {
            painter.setBrush(Qt::NoBrush);
            QPen shaktiChakraRing10OutlinePen(QColor(0, 0, 0, 120));
            shaktiChakraRing10OutlinePen.setWidthF(1.0);
            painter.setPen(shaktiChakraRing10OutlinePen);

            painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraRing10InnerRadius, shaktiChakraRing10InnerRadius);
            painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraRing10OuterRadius, shaktiChakraRing10OuterRadius);
        }
    }
    }

    if (shaktiChakraOptionsValue.showRing3AndRing4Value)
    {
    // -------- Divider lines for ring-3 and ring-4 (32 lines) --------
    {
        QPen shaktiChakraSectorDividerPen(QColor(0, 0, 0, 110));
        shaktiChakraSectorDividerPen.setWidthF(1.0);
        painter.setPen(shaktiChakraSectorDividerPen);

        for (int sectorLineIndex = 0; sectorLineIndex < 32; ++sectorLineIndex)
        {
            const double degreeValue = northAngleDegree + shaktiChakraSectorStartOffsetDegree + sectorLineIndex * shaktiChakraSectorStepDegree;

            const QPointF lineStartPoint = shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                                                degreeValue,
                                                                                shaktiChakraRing3InnerRadius);
            const QPointF lineEndPoint = shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                                              degreeValue,
                                                                              shaktiChakraRing4OuterRadius);
            painter.drawLine(lineStartPoint, lineEndPoint);
        }
    }

    // ---------------------------
    // Ring-3 + Ring-4 labels (tangential straight text)
    // Apply the same SOMA alignment to ALL merge rules from Shaktichakra-graphics.txt.
    // ---------------------------
    {
        QFont shaktiChakraRing3AndRing4TangentialLabelFont = appData->appSystemFont;
        shaktiChakraRing3AndRing4TangentialLabelFont.setPointSizeF(
            qMax(5.0, shaktiChakraRing3AndRing4TangentialLabelFont.pointSizeF() - 3.0));
        shaktiChakraRing3AndRing4TangentialLabelFont.setBold(true);
        painter.setFont(shaktiChakraRing3AndRing4TangentialLabelFont);

        const double shaktiChakraRing3AndRing4VerticalMergeLabelRadiusValue =
            (shaktiChakraRing3InnerRadius + shaktiChakraRing4OuterRadius) / 2.0;

        const double shaktiChakraRing3SpanMergeLabelRadiusValue =
            (shaktiChakraRing3InnerRadius + shaktiChakraRing3OuterRadius) / 2.0;

        struct ShaktiChakraRing3AndRing4TangentialLabelRule
        {
            int startSectorIndex1To32;
            int endSectorIndex1To32;
            QString labelTextValue;
            QColor fillColorValue;
            bool isVerticalMergeAcrossRing3AndRing4;
        };

        const ShaktiChakraRing3AndRing4TangentialLabelRule shaktiChakraRing3AndRing4TangentialLabelRules[] = {
            {1, 1, "SOMA", mergeRedColor, true},
            {2, 2, "BHUJANG", mergeYellowColor, true},
            {3, 4, "APAHA", mergeRedColor, false},
            {5, 6, "AAPAHA\nVATSA", mergeRedColor, false},
            {7, 7, "JAYANTI", mergeLimeGreenColor, true},
            {8, 8, "MAHENDRI", mergeLimeGreenColor, true},
            {9, 9, "SURYA", mergeSkyBlueColor, true},
            {10, 10, "SATYA", mergeYellowColor, true},
            {11, 12, "SAVITA", mergeSkyBlueColor, false},
            {13, 14, "SAVITRA", mergeYellowColor, false},
            {15, 15, "VITASTA", mergeRedColor, true},
            {16, 16, "GHIHASPATYA", mergeLimeGreenColor, true},
            {17, 17, "YAMA", mergeYellowColor, true},
            {18, 18, "GANDHARVA", mergeSkyBlueColor, true},
            {19, 20, "INDRA", mergeSkyBlueColor, false},
            {21, 22, "JAYA", mergeRedColor, false},
            {23, 23, "SUGREEV", mergeRedColor, true},
            {24, 24, "PUSHPDANT", mergeSkyBlueColor, true},
            {25, 25, "VARUN", mergeRedColor, true},
            {26, 26, "ASUR", mergeRedColor, true},
            {27, 28, "RUDRA", mergeYellowColor, false},
            {29, 30, "RAJYA\n-KSHMA", mergeSkyBlueColor, false},
            {31, 31, "MUKHYA", mergeSkyBlueColor, true},
            {32, 32, "BHALLAT", mergeYellowColor, true}};

        for (const ShaktiChakraRing3AndRing4TangentialLabelRule &shaktiChakraRuleValue : shaktiChakraRing3AndRing4TangentialLabelRules)
        {
            const double shaktiChakraRuleStartDegreeValue =
                shaktiChakraGetSectorStartDegree(shaktiChakraRuleValue.startSectorIndex1To32);

            const double shaktiChakraRuleEndDegreeValue =
                shaktiChakraGetSectorEndDegree(shaktiChakraRuleValue.endSectorIndex1To32);

            const double shaktiChakraRuleMidDegreeValue =
                (shaktiChakraRuleStartDegreeValue + shaktiChakraRuleEndDegreeValue) / 2.0;

            const double shaktiChakraLabelRadiusValue =
                shaktiChakraRuleValue.isVerticalMergeAcrossRing3AndRing4
                    ? shaktiChakraRing3AndRing4VerticalMergeLabelRadiusValue
                    : shaktiChakraRing3SpanMergeLabelRadiusValue;

            painter.setPen(shaktiChakraChooseTextColorForFill(shaktiChakraRuleValue.fillColorValue));

            shaktiChakraDrawSingleTangentialLabelAtAngle(painter,
                                                         shaktiChakraCenterPoint,
                                                         shaktiChakraLabelRadiusValue,
                                                         shaktiChakraRuleMidDegreeValue,
                                                         shaktiChakraRuleValue.labelTextValue);
        }
    }
    }


    // ---------------------------
    // Debug: Degree/Tick ring around chakra (transparent background)
    // 0° at North, clockwise positive.
    // ---------------------------
    if (shaktiChakraOptionsValue.show32SubDirectionLinesValue)
    {
        QPen shaktiChakraSubDirectionLinePenValue(QColor(0, 0, 0));
        shaktiChakraSubDirectionLinePenValue.setWidthF(1.5);
        painter.setPen(shaktiChakraSubDirectionLinePenValue);
        painter.setBrush(Qt::NoBrush);

        const double shaktiChakraSubDirectionStepDegreeValue = 360.0 / 32.0; // 11.25°

        for (int subDirectionIndexValue = 0; subDirectionIndexValue < 32; ++subDirectionIndexValue)
        {
            const double shaktiChakraRayDegreeValue = northAngleDegree + (subDirectionIndexValue * shaktiChakraSubDirectionStepDegreeValue);

            const QPointF shaktiChakraHitPointValue =
                shaktiChakraFindRayHitPointOnPolygonValue(shaktiChakraRayDegreeValue);

            // Draw only if we actually extend outward
            if (QLineF(shaktiChakraCenterPoint, shaktiChakraHitPointValue).length() > 1.0)
                painter.drawLine(shaktiChakraCenterPoint, shaktiChakraHitPointValue);
        }
    }

    {
        // Put this ring just outside the 6th ring boundary
        // If ring-7 is present, start degree ring after ring-7 outer radius.
        // If  later make ring-7 optional, switch this to whichever is the outermost drawn radius.
        // const double shaktiChakraOuterMostRadiusForDebugRings = shaktiChakraRing7OuterRadius;
        const double shaktiChakraOuterMostRadiusForDebugRings = shaktiChakraRing10OuterRadius;

        // const double shaktiChakraDegreeRingInnerRadius =
        //     shaktiChakraOuterMostRadiusForDebugRings + (0.35 * shaktiChakraRingWidth);
        const double shaktiChakraDegreeRingInnerRadius =
            shaktiChakraOuterMostRadiusForDebugRings + (0.06 * shaktiChakraRingWidth);

        const double shaktiChakraDegreeRingOuterRadius = shaktiChakraDegreeRingInnerRadius + (0.55 * shaktiChakraRingWidth);

        const double shaktiChakraDegreeRingMinorTickLength = 0.18 * shaktiChakraRingWidth;
        const double shaktiChakraDegreeRingMidTickLength = 0.28 * shaktiChakraRingWidth;
        const double shaktiChakraDegreeRingMajorTickLength = 0.40 * shaktiChakraRingWidth;

        // Pen for ticks
        QPen shaktiChakraDegreeRingTickPen(QColor(0, 0, 0, 160));
        shaktiChakraDegreeRingTickPen.setWidthF(1.0);
        painter.setPen(shaktiChakraDegreeRingTickPen);
        painter.setBrush(Qt::NoBrush);

        // Draw ticks for 0..359 degrees
        for (int degreeIndex0To359 = 0; degreeIndex0To359 < 360; ++degreeIndex0To359)
        {
            double tickLengthValue = shaktiChakraDegreeRingMinorTickLength;

            if ((degreeIndex0To359 % 10) == 0)
            {
                tickLengthValue = shaktiChakraDegreeRingMajorTickLength;
            }
            else if ((degreeIndex0To359 % 5) == 0)
            {
                tickLengthValue = shaktiChakraDegreeRingMidTickLength;
            }

            const double degreeValue = northAngleDegree + (double)degreeIndex0To359;

            const QPointF tickStartPoint =
                shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                     degreeValue,
                                                     shaktiChakraDegreeRingInnerRadius);

            const QPointF tickEndPoint =
                shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                     degreeValue,
                                                     shaktiChakraDegreeRingInnerRadius + tickLengthValue);

            painter.drawLine(tickStartPoint, tickEndPoint);
        }

        // Draw numeric labels every 10 degrees (0,10,...350)
        QFont shaktiChakraDegreeRingFont = appData->appSystemFont;
        shaktiChakraDegreeRingFont.setPointSizeF(qMax(6.0, shaktiChakraDegreeRingFont.pointSizeF() - 2.0));
        painter.setFont(shaktiChakraDegreeRingFont);
        painter.setPen(QColor(0, 0, 0, 200));

        const double shaktiChakraDegreeRingLabelRadius =
            shaktiChakraDegreeRingInnerRadius + shaktiChakraDegreeRingMajorTickLength + (0.18 * shaktiChakraRingWidth);

        const QFontMetrics shaktiChakraDegreeRingFontMetrics(painter.font());

        for (int degreeLabelValue = 0; degreeLabelValue < 360; degreeLabelValue += 10)
        {
            const QString degreeLabelTextValue = (degreeLabelValue == 0) ? QString("0") : QString::number(degreeLabelValue);

            const double degreeValue = northAngleDegree + (double)degreeLabelValue;

            const QPointF labelPointValue =
                shaktiChakraGetPointOnCircleByDegree(shaktiChakraCenterPoint,
                                                     degreeValue,
                                                     shaktiChakraDegreeRingLabelRadius);

            const QRect labelBoundingRectValue = shaktiChakraDegreeRingFontMetrics.tightBoundingRect(degreeLabelTextValue);

            // Center the text at labelPointValue (horizontal, no rotation)
            const QPointF textTopLeftPointValue(labelPointValue.x() - labelBoundingRectValue.center().x(),
                                                labelPointValue.y() - labelBoundingRectValue.center().y());

            painter.drawText(textTopLeftPointValue, degreeLabelTextValue);
        }

        // Optional: faint outer arc to visually frame the ticks (still transparent fill)
        QPen shaktiChakraDegreeRingOutlinePen(QColor(0, 0, 0, 90));
        shaktiChakraDegreeRingOutlinePen.setWidthF(1.0);
        painter.setPen(shaktiChakraDegreeRingOutlinePen);
        painter.setBrush(Qt::NoBrush);

        painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraDegreeRingInnerRadius, shaktiChakraDegreeRingInnerRadius);
        painter.drawEllipse(shaktiChakraCenterPoint, shaktiChakraDegreeRingOuterRadius, shaktiChakraDegreeRingOuterRadius);
    }

    // -------- Draw all 6 ring boundaries on top --------
    painter.setBrush(Qt::NoBrush);

    QPen shaktiChakraRingOutlinePen(QColor(0, 0, 0, 120));
    shaktiChakraRingOutlinePen.setWidthF(1.0);
    painter.setPen(shaktiChakraRingOutlinePen);

    for (int ringIndexValue = 1; ringIndexValue <= 6; ++ringIndexValue)
    {
        bool shouldDrawRingBoundaryValue = false;

        if (ringIndexValue == 1)
            shouldDrawRingBoundaryValue = shaktiChakraOptionsValue.showRing1Value;
        else if (ringIndexValue == 2)
            shouldDrawRingBoundaryValue = shaktiChakraOptionsValue.showRing2Value;
        else if (ringIndexValue == 3)
            shouldDrawRingBoundaryValue = shaktiChakraOptionsValue.showRing3AndRing4Value;
        else if (ringIndexValue == 4)
            shouldDrawRingBoundaryValue = shaktiChakraOptionsValue.showRing3AndRing4Value;
        else if (ringIndexValue == 5)
            shouldDrawRingBoundaryValue = true; // Ring-5 always visible
        else if (ringIndexValue == 6)
            shouldDrawRingBoundaryValue = shaktiChakraOptionsValue.showRing6Value;

        if (!shouldDrawRingBoundaryValue)
            continue;

        const double ringRadiusValue = ringIndexValue * shaktiChakraRingWidth;
        painter.drawEllipse(shaktiChakraCenterPoint, ringRadiusValue, ringRadiusValue);
    }

    painter.restore();
}

void ShaktiChakraGraphics::setGlobalOpacity(const qreal opacityValue)
{
    shaktiChakraGlobalOpacityValue = qBound(0.10, opacityValue, 1.0);
}

qreal ShaktiChakraGraphics::globalOpacity()
{
    return shaktiChakraGlobalOpacityValue;
}
