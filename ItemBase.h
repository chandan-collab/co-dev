#ifndef ITEMBASE_H
#define ITEMBASE_H

#include <QGraphicsRectItem>
#include "Global.h"
#include <QSvgRenderer>

class ItemBase : public QObject, public QGraphicsRectItem
{
		Q_OBJECT
public:

	ItemBase(QGraphicsItem *parent, const int &_minWidth, const int &_minHeight, const int &_viewMode);
	virtual ~ItemBase(void);

	virtual int type() const = 0;
	virtual void setItemType(const int _itemType) = 0;
	int getItemType() const;

	void setItemSeqNo(const int _itemSeqNo);
	int getItemSeqNo() const;

	double getRotationAngle() const;
	void setRotationAngle(const double &angle, const bool &itemCanCrossBorder = false);

	QRectF getGeometryAfterRotation() const;

	void flipHorizontal();
	void flipVertical();
	void flipItem(const bool &horFlip, const bool &verFlip);

	bool isHorizontalFlip() const;
	bool isVerticalFlip() const;

	void resetStateToIdle();
	void setState(const ItemState &newState);
	ItemState getCurrentState() const;
	QPointF getPrevPos() const;
	QSizeF getPrevSize() const;
	double getPrevRotationAngle() const;
	QPointF getPrevEntityNamePos() const;
	bool getPrevHorizontalFlip() const;
	bool getPrevVerticalFlip() const;
	double getPrevZValue() const;

	void recordAttributes();
signals:
	void itemGeometryChanged();
	void itemRotated(const double &degreeAngle);
	void itemFlipped(const bool &horFlip, const bool &verFlip);
	

protected:
	void copyData(const ItemBase &item);
	bool loadImage(const QByteArray & imageData, const QSizeF &defaultSize);
	QString getFlipString(const QRectF &viewBoxRect) const;

	void highlightSelected(QGraphicsItem *item, QPainter *painter, const QStyleOptionGraphicsItem *option);
	void drawResizeAreas(QPainter *painter);

	void mouseMoveEvent(QGraphicsSceneMouseEvent * event);
	void mousePressEvent(QGraphicsSceneMouseEvent * event);
	void mouseReleaseEvent(QGraphicsSceneMouseEvent * event);
	void keyPressEvent(QKeyEvent *event);
	void hoverMoveEvent(QGraphicsSceneHoverEvent *event);
	void resizeVertical(QGraphicsSceneMouseEvent *event, int direction, double &changeInX, double &changeInY, QRectF &newRect);
	void resizeHorizontal(QGraphicsSceneMouseEvent * event, int direction, double &changeInX, double &changeInY, QRectF &newRect);
	unsigned short int getPlaceHolder(short int x, short int y);
	Corner getCorner(const QPointF &pos);

	double getAngle(const QPointF &mousePos);
	void rotateItem(const double &newAngle, const bool &itemCanCrossBorder = false);

	QVariant itemChange(GraphicsItemChange change, const QVariant & value);
	void resize(const QSizeF &newSize);
	virtual void flip();

protected:
	int itemSeqNo;	//Item sequence no. This will be unique sequence no. in each layout data.
	int itemType;		//Item Type indicates the entity type in case of entities (eg. room) and object type in case of objects (eg. tv)
	bool canRotate;
	bool canFlip;

	QPointF lastPos;
	QSizeF lastSize;
	double lastAngle;
	QPointF lastEntityNamePos;
	bool lastHorFlip;
	bool lastVerFlip;
	double lastZValue;


	QPointF cursorPoint;	//Mouse position in hoverMoveEvent
	bool isResizing;
	bool isRotating;
	bool isFocused;
	int placeHolderSize;
	unsigned char resizeDirection;
	unsigned char selectedPlaceHolder;
	Corner selectedCorner;

	HoverRect placeHolders[8];
	double rotationDegree;

	int viewWindowType;
	QPointF rotateAboutPoint;

	const int viewMode;
	const int minWidth;
	const int minHeight;
	QPointF entityNamePos;

	QSvgRenderer svgRenderer;

	bool horizontalFlip;
	bool verticalFlip;

	ItemState itemCurrentState;
};

#endif
