#ifndef ENTITYITEM_H
#define ENTITYITEM_H

#include <QGraphicsRectItem>
#include <QGraphicsSceneMouseEvent>
#include <QSvgRenderer>
#include <QAction>

#include "Global.h"
#include "ItemBase.h"
#include <QVector>

class EntityItem:
	public ItemBase
{
	Q_OBJECT

public:
	enum {Type = WorksheetItem_Entity};	//UserType = 65536
	static double entityZValue;

	EntityItem(const int &_viewWindowType, QGraphicsItem *parent = 0);
	EntityItem(const EntityItem& item, int fake);
	EntityItem & operator=(const EntityItem& item);
	~EntityItem();

	int type() const 	{ return Type; }

	void setItemType(const int _itemType);
	void resize(const QSizeF &newSize);

/*
	int getItemType() const;

	void setItemSeqNo(const int _itemSeqNo);
	int getItemSeqNo() const;
*/
	//Prashant
	void setGridCellColors(const int &objectId);
	void setEntityAuspiciousness(const byte &_entityAuspiciousness);

	void setIsPrinting(const bool &printing);
	void setEntityNamePos(const QPointF &_pos);
	QPointF getEntityNamePos() const;

    // Drag existing polygon vertex (after split) for adjustment.
    int getEntityPolygonVertexIndexAtLocalPos(const QPointF &localMousePosValue, const double &hitRadiusValue) const;

    // Edge split drag using mid-edge handle (virtual break point).
    bool beginEntityEdgeSplitDrag(const int &selectedPlaceHolderDirectionValue, const QPointF &sceneMousePosValue);
    void updateEntityEdgeSplitDrag(const QPointF &sceneMousePosValue);
    void endEntityEdgeSplitDrag();
    bool isEntityEdgeSplitDragActive() const;

    // Multi-corner entity polygon (local coordinates inside entity rect). Empty => rectangle.
    void setEntityPolygonPointsLocal(const QVector<QPointF> &entityPolygonPointsLocalValue);
    QVector<QPointF> getEntityPolygonPointsLocal() const;
    bool hasEntityPolygonPointsLocal() const;
    void clearEntityPolygonPointsLocal();

signals:
//	void itemGeometryChanged();
	void viewModeChanged(const int &newMode);
	void entityModeEntityPositionChanged(QPointF newPos, QRectF entityRect);

private slots:
// 	void onSendToBack();
// 	void onBringToFront();
// 	void onMove();
// 	void onResize();
// 	void onOptions();
// 

public slots:
	void onEntityNamePos();

private:
	void init();
	void copyData(const EntityItem &item);
	void loadAuspImages();
	void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
                              QWidget *widget);
/*
	void highlightSelected(QGraphicsItem *item, QPainter *painter, const QStyleOptionGraphicsItem *option);
	void drawResizeAreas(QPainter *painter);
*/
	void flip();

	void mousePressEvent(QGraphicsSceneMouseEvent * event);
	void mouseReleaseEvent(QGraphicsSceneMouseEvent * event);

	void mouseMoveEvent(QGraphicsSceneMouseEvent * event);
	void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event);
	QVariant itemChange(GraphicsItemChange change, const QVariant & value);

/*
	void keyPressEvent(QKeyEvent *event);
	void hoverMoveEvent(QGraphicsSceneHoverEvent *event);
	void resizeVertical(QGraphicsSceneMouseEvent *event, int direction, int &changeInX, int &changeInY, QRectF &newRect);
	void resizeHorizontal(QGraphicsSceneMouseEvent * event, int direction, int &changeInX, int &changeInY, QRectF &newRect);
	unsigned short int getPlaceHolder(short int x, short int y);

*/
	void drawVaastuPurush();

public:
/*	static QSvgRenderer favSvgRenderer;
	static QSvgRenderer unFavSvgRenderer;
	static QSvgRenderer neutralSvgRenderer;
	static QSvgRenderer altSvgRenderer;
*/
private:
/*
	int itemSeqNo;	//Item sequence no. This will be unique sequence no. in each layout data.
	int itemType;		//Item Type indicates the entity type in case of entities (eg. room) and object type in case of objects (eg. tv)

	QPointF lastPos;
	QPointF cursorPoint;
	bool isResizing;
	QPointF startPos, endPos;
*/

	bool isChangingNamePos;

    bool isEntityEdgeSplitDragActiveValue;
    int draggedEntityPolygonPointIndexValue;
	
/*
	bool isFocused;
	int placeHolderSize;
	unsigned char resizeDirection;
	unsigned char selectedPlaceHolder;

	HoverRect placeHolders[8];

	const int minWidth;
	const int minHeight;
	const int viewMode;

	int viewWindowType;
*/

	//QString auspIndicatorSVG;
	//QSvgRenderer svgRenderer;
	bool isPrinting;
	QVector<QPolygonF> *gridCells;
	QList<QColor> gridCellColors;
	byte entityAuspiciousness;

    QVector<QPointF> entityPolygonPointsLocalValue;

	QMenu *contextMenu;
	QAction *moveAction;
// 	QAction *sendToBackAction;
// 	QAction *bringToFrontAction;
	QAction *namePosAction;
	QAction *resizeAction;
	QAction *optionsAction;
	QAction *removeAction;
};



#endif
