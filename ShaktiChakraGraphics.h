#ifndef SHAKTICHAKRAGRAPHICS_H
#define SHAKTICHAKRAGRAPHICS_H
#include <QPolygonF>

class QPainter;
class LayoutData;

class ShaktiChakraGraphics
{
public:
    static void setGlobalOpacity(const qreal opacityValue);
    static qreal globalOpacity();

    void increaseShaktiChakraScale();
    void decreaseShaktiChakraScale();
    qreal getShaktiChakraScale();

    static void drawShaktiChakra(QPainter &painter,
                                 const QPolygonF &centeredPlotPolygon,
                                 const LayoutData *layoutData);
};
#endif // SHAKTICHAKRAGRAPHICS_H
