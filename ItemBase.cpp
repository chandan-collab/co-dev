#include <QStyleOptionGraphicsItem>
#include <QPainter>
#include "ItemBase.h"
#include "WorksheetScene.h"
#include "ApplicationData.h"

ItemBase::ItemBase(QGraphicsItem *parent, const int &_minWidth, const int &_minHeight, const int &_viewMode)
:QGraphicsRectItem(parent), minWidth(_minWidth), minHeight(_minHeight), viewMode(_viewMode)
{
	itemType = 0;
	itemSeqNo = -1;

	canRotate = false;
	canFlip = false;
	isResizing = false;
	isRotating = false;
	placeHolderSize = 2;
	selectedCorner = Corner_None;
	rotationDegree = 0;
	viewWindowType = ViewWindowType_MainWindow;
	horizontalFlip = false;
	verticalFlip = false;
	itemCurrentState = State_Idle;

#if QT_VERSION >= 0x040700
        setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
#endif
}

ItemBase::~ItemBase(void)
{
}

void ItemBase::copyData(const ItemBase &item)
{
	itemType = item.itemType;
	itemSeqNo = item.itemSeqNo;
	canRotate = item.canRotate;
	canFlip = item.canFlip;
	cursorPoint = item.cursorPoint;
	isResizing = item.isResizing;
	isRotating = item.isRotating;
	isFocused = item.isFocused;
	placeHolderSize = item.placeHolderSize;
	resizeDirection = item.resizeDirection;
	selectedPlaceHolder = item.selectedPlaceHolder;
	selectedCorner = item.selectedCorner;

	lastPos = item.lastPos;
	lastSize = item.lastSize;
	lastAngle = item.lastAngle;

	for(int i=0; i<8; i++)
		placeHolders[i] = item.placeHolders[i];

	rotationDegree = item.rotationDegree;
	rotateAboutPoint = item.rotateAboutPoint;
	horizontalFlip = item.horizontalFlip;
	verticalFlip = item.verticalFlip;
// 	svgRenderer = item.svgRenderer;
}



void ItemBase::highlightSelected(QGraphicsItem *item, QPainter *painter, const QStyleOptionGraphicsItem *option)
{
	const QRectF murect = painter->transform().mapRect(QRectF(0, 0, 1, 1));
	if (qFuzzyCompare(qMax(murect.width(), murect.height()) + 1, 1))
		return;

	const QRectF mbrect = painter->transform().mapRect(item->boundingRect());
	if (qMin(mbrect.width(), mbrect.height()) < qreal(1.0))
		return;

	qreal itemPenWidth;
	switch (item->type()) 
	{
	case QGraphicsEllipseItem::Type:
		itemPenWidth = static_cast<QGraphicsEllipseItem *>(item)->pen().widthF();
		break;
	case QGraphicsPathItem::Type:
		itemPenWidth = static_cast<QGraphicsPathItem *>(item)->pen().widthF();
		break;
	case QGraphicsPolygonItem::Type:
		itemPenWidth = static_cast<QGraphicsPolygonItem *>(item)->pen().widthF();
		break;
	case QGraphicsRectItem::Type:
		itemPenWidth = static_cast<QGraphicsRectItem *>(item)->pen().widthF();
		break;
	case QGraphicsSimpleTextItem::Type:
		itemPenWidth = static_cast<QGraphicsSimpleTextItem *>(item)->pen().widthF();
		break;
	case QGraphicsLineItem::Type:
		itemPenWidth = static_cast<QGraphicsLineItem *>(item)->pen().widthF();
		break;
	default:
		itemPenWidth = 1.0;
	}
	const qreal pad = itemPenWidth / 2;

	const qreal penWidth = 0; // cosmetic pen

	const QColor fgcolor = option->palette.windowText().color();
	const QColor bgcolor( // ensure good contrast against fgcolor
		fgcolor.red()   > 127 ? 0 : 255,
		fgcolor.green() > 127 ? 0 : 255,
		fgcolor.blue()  > 127 ? 0 : 255);

	painter->setPen(QPen(bgcolor, penWidth, Qt::SolidLine));
	painter->setBrush(Qt::NoBrush);
	painter->drawRect(item->boundingRect().adjusted(pad, pad, -pad, -pad));

	painter->setPen(QPen(option->palette.windowText(), 0, Qt::DashLine));
	painter->setBrush(Qt::NoBrush);
	painter->drawRect(item->boundingRect().adjusted(pad, pad, -pad, -pad));

}

void ItemBase::drawResizeAreas(QPainter *painter)
{
	QRectF currentRect = rect();
	painter->setPen(QPen(Qt::black,1,Qt::SolidLine));
	QBrush solidBrush(Qt::black,Qt::SolidPattern);
	painter->setBrush(Qt::SolidPattern);

	//Top Left Point
	placeHolders[0].x1 = placeHolders[0].y1 = 0;
	placeHolders[0].x2 = placeHolders[0].x1 + placeHolderSize;
	placeHolders[0].y2 = placeHolders[0].y1 + placeHolderSize;
	placeHolders[0].direction = Dir_NorthWest;
	painter->fillRect(0,0,placeHolderSize,placeHolderSize,solidBrush);

	//Left Mid Point
	placeHolders[1].x1 = 0;
	placeHolders[1].y1 = (currentRect.height()/2)-(placeHolderSize/2);
	placeHolders[1].x2 = placeHolders[1].x1 + placeHolderSize;
	placeHolders[1].y2 = placeHolders[1].y1 + placeHolderSize;
	placeHolders[1].direction = Dir_West;
	painter->fillRect(0,(currentRect.height()/2)-(placeHolderSize/2),placeHolderSize,placeHolderSize,solidBrush);

	//Bottom Left Point
	placeHolders[2].x1 = 0;
	placeHolders[2].y1 = currentRect.height()-placeHolderSize;
	placeHolders[2].x2 = placeHolders[2].x1 + placeHolderSize;
	placeHolders[2].y2 = placeHolders[2].y1 + placeHolderSize;
	placeHolders[2].direction = Dir_SouthWest;
	painter->fillRect(0,currentRect.height()-placeHolderSize,placeHolderSize,placeHolderSize,solidBrush);

	//Top Right Point
	placeHolders[3].x1 = currentRect.width()-placeHolderSize;
	placeHolders[3].y1 = 0;
	placeHolders[3].x2 = placeHolders[3].x1 + placeHolderSize;
	placeHolders[3].y2 = placeHolders[3].y1 + placeHolderSize;
	placeHolders[3].direction = Dir_NorthEast;
	painter->fillRect(currentRect.width()-placeHolderSize,0,placeHolderSize,placeHolderSize,solidBrush);

	//Right Mid Point
	placeHolders[4].x1 = currentRect.width()-placeHolderSize;
	placeHolders[4].y1 = (currentRect.height()/2)-(placeHolderSize/2);
	placeHolders[4].x2 = placeHolders[4].x1 + placeHolderSize;
	placeHolders[4].y2 = placeHolders[4].y1 + placeHolderSize;
	placeHolders[4].direction = Dir_East;
	painter->fillRect(currentRect.width()-placeHolderSize,(currentRect.height()/2)-(placeHolderSize/2),placeHolderSize,placeHolderSize,solidBrush);

	//Bottom Right Point
	placeHolders[5].x1 = currentRect.width()-placeHolderSize;
	placeHolders[5].y1 = currentRect.height()-placeHolderSize;
	placeHolders[5].x2 = placeHolders[5].x1 + placeHolderSize;
	placeHolders[5].y2 = placeHolders[5].y1 + placeHolderSize;
	placeHolders[5].direction = Dir_SouthEast;
	painter->fillRect(currentRect.width()-placeHolderSize,currentRect.height()-placeHolderSize,placeHolderSize,placeHolderSize,solidBrush);

	//Top Mid Point
	placeHolders[6].x1 = (currentRect.width()/2)-(placeHolderSize/2);
	placeHolders[6].y1 = 0;
	placeHolders[6].x2 = placeHolders[6].x1 + placeHolderSize;
	placeHolders[6].y2 = placeHolders[6].y1 + placeHolderSize;
	placeHolders[6].direction = Dir_North;
	painter->fillRect((currentRect.width()/2)-(placeHolderSize/2),0,placeHolderSize,placeHolderSize,solidBrush);

	//Bottom Mid Point
	placeHolders[7].x1 = (currentRect.width()/2)-(placeHolderSize/2);
	placeHolders[7].y1 = currentRect.height()-placeHolderSize;
	placeHolders[7].x2 = placeHolders[7].x1 + placeHolderSize;
	placeHolders[7].y2 = placeHolders[7].y1 + placeHolderSize;
	placeHolders[7].direction = Dir_South;
	painter->fillRect((currentRect.width()/2)-(placeHolderSize/2),currentRect.height()-placeHolderSize,placeHolderSize,placeHolderSize,solidBrush);
}


void ItemBase::mouseMoveEvent(QGraphicsSceneMouseEvent * event) 
{
	QRectF currentRect = rect();

	//Testing
	//QRectF boundingCurRect = boundingRect();
	//QRectF boundingCurRectInParent = mapToParent(boundingCurRect).boundingRect();
	//End testing

	QRectF newRect(currentRect);
	double changeInX = 0;
	double changeInY = 0;
	resizeDirection = 0;

	QRectF parentRect = parentItem()->boundingRect();
	QPointF itemCurPos = pos();

	//Testing
	//QPointF itemCurPosInParent = mapToParent(itemCurPos);
	//End testing


	if(isSelected() && isResizing)
	{
		if(scene()->selectedItems().count() > 1)
			return;

        // Entity-only: if we are splitting an edge, update polygon point and skip resize.
        if (type() == WorksheetItem_Entity)
        {
            EntityItem *entityItemValue = dynamic_cast<EntityItem *>(this);
            if (entityItemValue && entityItemValue->isEntityEdgeSplitDragActive())
            {
                entityItemValue->updateEntityEdgeSplitDrag(event->scenePos());
                emit itemGeometryChanged();
                return;
            }
        }

		if(event->button() == Qt::NoButton)
		{
			//QPointF cursorPos = event->scenePos();

			switch(selectedPlaceHolder)
			{
			case Dir_North:
				resizeVertical(event,Dir_North,changeInX,changeInY,newRect);
				break;
			case Dir_NorthEast:
				resizeHorizontal(event,Dir_East,changeInX,changeInY,newRect);
				resizeVertical(event,Dir_North,changeInX,changeInY,newRect);
				break;
			case Dir_East:
				resizeHorizontal(event,Dir_East,changeInX,changeInY,newRect);
				break;
			case Dir_SouthEast:
				resizeHorizontal(event,Dir_East,changeInX,changeInY,newRect);
				resizeVertical(event,Dir_South,changeInX,changeInY,newRect);
				break;
			case Dir_South:
				resizeVertical(event,Dir_South,changeInX,changeInY,newRect);
				break;
			case Dir_SouthWest:
				resizeHorizontal(event,Dir_West,changeInX,changeInY,newRect);
				resizeVertical(event,Dir_South,changeInX,changeInY,newRect);
				break;
			case Dir_West:
				resizeHorizontal(event,Dir_West,changeInX,changeInY,newRect);
				break;
			case Dir_NorthWest:
				resizeHorizontal(event,Dir_West,changeInX,changeInY,newRect);
				resizeVertical(event,Dir_North,changeInX,changeInY,newRect);
				break;
			}

			if(childItems().size() > 0)	//This check will work only for entities
			{
				if(newRect.contains(childrenBoundingRect()) == false)	//If children are within the new Rect
					return;
			}

			prepareGeometryChange();
			bool isMoved = false;
			bool canResize = true;


			QPointF currentTopLeft = mapToScene(newRect.topLeft());
			QPointF currentTopRight = mapToScene(newRect.topRight());
			QPointF currentBottomRight = mapToScene(newRect.bottomRight());
			QPointF currentBottomLeft = mapToScene(newRect.bottomLeft());

			QPointF centerPoint(rect().width()/2, rect().height()/2);
			rotateAboutPoint = centerPoint;

			double curRotationDegree = rotationDegree;
			QPointF moveByPos;

			rotateItem(0, true);

			if(resizeDirection & Res_IncLeft)
			{
				QRectF tmpRect = newRect;
				tmpRect.setX(newRect.x() - changeInX);
				//QPointF movedPoint = QTransform().translate(centerPoint.x(), centerPoint.y()).rotate(rotationDegree).mapRect(tmpRect).topLeft();

				QPointF movedPoint = tmpRect.topLeft();
				movedPoint = mapToParent(movedPoint);
				if((itemCurPos.x() + movedPoint.x() - mapToParent(rect().topLeft()).x() >= 0) && (itemCurPos.y() + movedPoint.y() - mapToParent(rect().topLeft()).y() >= 0))
				{
					//moveBy(movedPoint.x() - mapToParent(rect().topLeft()).x(), movedPoint.y() - mapToParent(rect().topLeft()).y());
					moveByPos = QPointF(movedPoint.x() - mapToParent(rect().topLeft()).x(), movedPoint.y() - mapToParent(rect().topLeft()).y());
					//moveBy(movedPoint.x() - mapToParent(rect().topLeft()).x(), 0);
					isMoved = true;
				}
				else
					canResize = false;
			}
			else if(resizeDirection & Res_IncRight)
			{
				if(itemCurPos.x() + newRect.width() > parentRect.width())
					canResize = false;
			}
			else if(resizeDirection & Res_DecLeft)
			{
				// 				double slope = -tan(appData->degreeToRadian(rotationDegree));
				// 				double intercept = mapToParent(rect().topLeft()).y() - (slope * mapToParent(rect().topLeft()).x());
				// 				double newY = (slope * (mapToParent(rect().topLeft()).x() - changeInX)) + intercept;

				QRectF tmpRect = newRect;
				tmpRect.setX(newRect.x() - changeInX);

				QPointF movedPoint = tmpRect.topLeft();
				movedPoint = mapToParent(movedPoint);
				//moveBy(mapToParent(rect().topLeft()).x() - movedPoint.x(), mapToParent(rect().topLeft()).y() - movedPoint.y());
				moveByPos = QPointF(mapToParent(rect().topLeft()).x() - movedPoint.x(), mapToParent(rect().topLeft()).y() - movedPoint.y());
				//moveBy(mapToParent(rect().topLeft()).x() - movedPoint.x(), 0);

				isMoved = true;
			}



			if(resizeDirection & Res_IncUp)
			{
				QRectF tmpRect = newRect;
				if(resizeDirection & Res_DecLeft || resizeDirection & Res_IncLeft)
					tmpRect.setX(newRect.x() - changeInX);

				tmpRect.setY(newRect.y() - changeInY);

				QPointF movedPoint = tmpRect.topLeft();
				movedPoint = mapToParent(movedPoint);
				if((itemCurPos.x() + movedPoint.x() - mapToParent(rect().topLeft()).x() >= 0) && (itemCurPos.y() + movedPoint.y() - mapToParent(rect().topLeft()).y() >= 0))
				{
					//moveBy(movedPoint.x() - mapToParent(rect().topLeft()).x(), movedPoint.y() - mapToParent(rect().topLeft()).y());

					if(resizeDirection & Res_DecLeft)
						moveByPos = QPointF(mapToParent(rect().topLeft()).x() - movedPoint.x(), movedPoint.y() - mapToParent(rect().topLeft()).y());
					else
						moveByPos = QPointF(movedPoint.x() - mapToParent(rect().topLeft()).x(), movedPoint.y() - mapToParent(rect().topLeft()).y());
					//moveBy(0, movedPoint.y() - mapToParent(rect().topLeft()).y());
					isMoved = true;
				}
				else
					canResize = false;
			}
			else if(resizeDirection & Res_IncDown)
			{
				if(itemCurPos.y() + newRect.height() > parentRect.height())
					canResize = false;
			}
			else if(resizeDirection & Res_DecTop)
			{
				QRectF tmpRect = newRect;
				if(resizeDirection & Res_DecLeft || resizeDirection & Res_IncLeft)
					tmpRect.setX(newRect.x() - changeInX);

				tmpRect.setY(newRect.y() - changeInY);

				QPointF movedPoint = tmpRect.topLeft();
				movedPoint = mapToParent(movedPoint);
				//moveBy(mapToParent(rect().topLeft()).x() - movedPoint.x(), mapToParent(rect().topLeft()).y() - movedPoint.y());

				if(resizeDirection & Res_IncLeft)
					moveByPos = QPointF(movedPoint.x() - mapToParent(rect().topLeft()).x(), mapToParent(rect().topLeft()).y() - movedPoint.y());
				else
					moveByPos = QPointF(mapToParent(rect().topLeft()).x() - movedPoint.x(), mapToParent(rect().topLeft()).y() - movedPoint.y());
				//moveBy(0, mapToParent(rect().topLeft()).y() - movedPoint.y());

				isMoved = true;
			}


			/*
			if(resizeDirection & Res_IncLeft || resizeDirection & Res_IncRight)
			{
			QRectF tmpRect = newRect;
			tmpRect.setX(newRect.x() - changeInX/2.0);
			tmpRect.setWidth(newRect.width());

			QPointF movedPoint = tmpRect.topLeft();
			movedPoint = mapToParent(movedPoint);
			if((itemCurPos.x() + movedPoint.x() - mapToParent(rect().topLeft()).x() >= 0) 
			&& (itemCurPos.y() + movedPoint.y() - mapToParent(rect().topLeft()).y() >= 0)
			&& (itemCurPos.x() + newRect.width() + changeInX/2.0 <= parentRect.width())
			&& (itemCurPos.y() + newRect.height() + changeInY/2.0 <= parentRect.height()))
			{
			moveBy(movedPoint.x() - mapToParent(rect().topLeft()).x(), movedPoint.y() - mapToParent(rect().topLeft()).y());
			isMoved = true;
			}
			else
			canResize = false;
			}
			if(resizeDirection & Res_IncUp || resizeDirection & Res_IncDown)
			{
			QRectF tmpRect = newRect;
			tmpRect.setY(newRect.y() - changeInY/2.0);
			tmpRect.setHeight(newRect.height());

			QPointF movedPoint = tmpRect.topLeft();
			movedPoint = mapToParent(movedPoint);
			//if((itemCurPos.x() + movedPoint.x() - mapToParent(rect().topLeft()).x() >= 0) && (itemCurPos.y() + movedPoint.y() - mapToParent(rect().topLeft()).y() >= 0))
			if((itemCurPos.x() + movedPoint.x() - mapToParent(rect().topLeft()).x() >= 0) 
			&& (itemCurPos.y() + movedPoint.y() - mapToParent(rect().topLeft()).y() >= 0)
			&& (itemCurPos.x() + newRect.width() + changeInX/2.0 <= parentRect.width())
			&& (itemCurPos.y() + newRect.height() + changeInY/2.0 <= parentRect.height()))
			{
			moveBy(movedPoint.x() - mapToParent(rect().topLeft()).x(), movedPoint.y() - mapToParent(rect().topLeft()).y());
			isMoved = true;
			}
			else
			canResize = false;
			}

			if(resizeDirection & Res_DecLeft || resizeDirection & Res_DecRight)
			{
			QRectF tmpRect = newRect;
			tmpRect.setX(newRect.x() + changeInX/2.0);
			tmpRect.setWidth(newRect.width());

			QPointF movedPoint = tmpRect.topLeft();
			movedPoint = mapToParent(movedPoint);
			if((itemCurPos.x() + movedPoint.x() - mapToParent(rect().topLeft()).x() >= 0) 
			&& (itemCurPos.y() + movedPoint.y() - mapToParent(rect().topLeft()).y() >= 0)
			&& (itemCurPos.x() + newRect.width() + changeInX/2.0 <= parentRect.width())
			&& (itemCurPos.y() + newRect.height() + changeInY/2.0 <= parentRect.height()))
			{
			moveBy(movedPoint.x() - mapToParent(rect().topLeft()).x(), movedPoint.y() - mapToParent(rect().topLeft()).y());
			isMoved = true;
			}
			else
			canResize = false;
			}
			if(resizeDirection & Res_DecTop || resizeDirection & Res_DecBottom)
			{
			QRectF tmpRect = newRect;
			tmpRect.setY(newRect.y() + changeInY/2.0);
			tmpRect.setHeight(newRect.height());

			QPointF movedPoint = tmpRect.topLeft();
			movedPoint = mapToParent(movedPoint);
			//if((itemCurPos.x() + movedPoint.x() - mapToParent(rect().topLeft()).x() >= 0) && (itemCurPos.y() + movedPoint.y() - mapToParent(rect().topLeft()).y() >= 0))
			if((itemCurPos.x() + movedPoint.x() - mapToParent(rect().topLeft()).x() >= 0) 
			&& (itemCurPos.y() + movedPoint.y() - mapToParent(rect().topLeft()).y() >= 0)
			&& (itemCurPos.x() + newRect.width() + changeInX/2.0 <= parentRect.width())
			&& (itemCurPos.y() + newRect.height() + changeInY/2.0 <= parentRect.height()))
			{
			moveBy(movedPoint.x() - mapToParent(rect().topLeft()).x(), movedPoint.y() - mapToParent(rect().topLeft()).y());
			isMoved = true;
			}
			else
			canResize = false;
			}

			*/

			if(canResize)
				setRect(newRect);	

			centerPoint = QPointF(rect().width()/2, rect().height()/2);
			rotateAboutPoint = centerPoint;

			rotateItem(curRotationDegree, true);
			if(moveByPos.x() == 0 && moveByPos.y() == 0)
			{
				moveBy(0.005,0.005);
				moveBy(-0.005,-0.005);
			}
			else
				moveBy(moveByPos.x(), moveByPos.y());


			update();
			//if(!isMoved)
			{	
				if(type() == WorksheetItem_Object)
				{
					if(viewMode == ViewMode_Entity && (viewWindowType == ViewWindowType_MainWindow  || viewWindowType == ViewWindowType_FullScreen))
					{
						// 					QSizeF objRotatedSize = mapRectToParent(newRect).size();
						// 					QPointF objRotatedPos = mapToParent(pos()); 
						// 

						QSizeF objRotatedSize = mapRectToParent(rect()).size();
						QPointF objRotatedPos = mapRectToParent(rect()).topLeft(); 

						//((WorksheetScene*) scene())->setObjectItemGeometry(((EntityItem*)parentItem())->getItemSeqNo(), getItemSeqNo(), pos(), rect().size(), zValue(), rotationDegree);

						emit itemGeometryChanged();
					}
				}
				else if(type() == WorksheetItem_Entity)
				{
// 					if(viewMode == ViewMode_Plot && (viewWindowType == ViewWindowType_MainWindow  || viewWindowType == ViewWindowType_FullScreen))
// 					{
// 						((WorksheetScene*) scene())->setEntityItemGeometry(getItemSeqNo(), pos(), rect().size(), zValue(), rotationDegree, entityNamePos);
// 					}
					emit itemGeometryChanged();
				}

			}

			//emit itemGeometryChanged(mapRectToScene(newRect).adjusted(parentItem()->scenePos().x(), parentItem()->scenePos().y(),0,0));
			//emit itemGeometryChanged(mapRectToScene(newRect));
			//emit itemGeometryChanged(newRect);
			//emit itemGeometryChanged(mapRectToParent(newRect));
		}
	}
	else if(isSelected() && isRotating)
	{
		if(scene()->selectedItems().count() > 1)
			return;

		QPointF centerPoint(rect().width()/2, rect().height()/2);
		rotateAboutPoint = centerPoint;

		LogDebug("Before Rotation pos= " + posStr(pos()) + "  Rect= " + rectStr(rect()));
		rotateItem(getAngle(event->pos()));
		LogDebug("After Rotation pos= " + posStr(pos()) + "  Rect= " + rectStr(rect()));
		emit itemGeometryChanged();

		/*
		double prevRotationDegree = rotationDegree;

		prepareGeometryChange();
		rotationDegree = getAngle(event->pos());
		QPointF centerPoint(rect().width()/2, rect().height()/2);

		double diffAngle = rotationDegree - prevRotationDegree;

		QTransform rectTransform;
		rectTransform.translate(centerPoint.x(),centerPoint.y()).rotate(diffAngle).translate(-centerPoint.x(), -centerPoint.y());
		QRectF transformedRect = mapRectToParent(rectTransform.mapRect(rect()));

		double pointTop = transformedRect.top();
		double pointBottom = transformedRect.bottom();
		double pointLeft = transformedRect.left();
		double pointRight = transformedRect.right();

		QRectF parentBoundingRect = parentItem()->boundingRect();
		double bottomP = parentBoundingRect.bottom();
		double rightP = parentBoundingRect.right();

		if(pointTop > 0 && pointLeft > 0 && pointBottom < bottomP && pointRight < rightP)
		{
		setTransform(QTransform().translate(centerPoint.x(), centerPoint.y()).rotate(rotationDegree).translate(-centerPoint.x(), -centerPoint.y()));
		}
		else
		{
		rotationDegree = prevRotationDegree;
		}
		*/
	}
	else
	{
		LogDebug(QString("Item Seq No: ") + QString::number(itemSeqNo) + QString(" - Before mouseMoveEvent Pos: ") + posStr(pos()) + " Size: " + sizeStr(rect().size()) + " Angle: " + QString::number(rotationDegree));

		if((event->buttons() & Qt::LeftButton) && (flags() & ItemIsMovable))
			itemCurrentState = State_Moving;
		QGraphicsItem::mouseMoveEvent(event);
		LogDebug(QString("Item Seq No: ") + QString::number(itemSeqNo) + QString(" - After mouseMoveEvent Pos: ") + posStr(pos()) + " Size: " + sizeStr(rect().size()) + " Angle: " + QString::number(rotationDegree));
	}
}

void ItemBase::rotateItem(const double &newAngle, const bool &itemCanCrossBorder)
{
	double prevRotationDegree = rotationDegree;

	LogDebug("Old angle: " + QString::number(rotationDegree) + " ;New angle: " + QString::number(newAngle));
	prepareGeometryChange();
	//rotationDegree = getAngle(event->pos());
	rotationDegree = newAngle;

	//QPointF centerPoint(rect().width()/2, rect().height()/2);

	if(viewWindowType == ViewWindowType_Preview)
	{
		LogDebug("Inside preview mode");
		rotateAboutPoint.setX(rect().width()/2);
		rotateAboutPoint.setY(rect().height()/2);
	}
	else if(rotateAboutPoint.x() == 0 && rotateAboutPoint.y() == 0)
	{
		LogDebug("Rotate About point is 0,0");
		rotateAboutPoint.setX(rect().width()/2);
		rotateAboutPoint.setY(rect().height()/2);
	}


	QPointF centerPoint = rotateAboutPoint;

	LogDebug("Center point: " + posStr(centerPoint));

	double diffAngle = rotationDegree - prevRotationDegree;

	QTransform rectTransform;
	rectTransform.translate(centerPoint.x(),centerPoint.y()).rotate(diffAngle).translate(-centerPoint.x(), -centerPoint.y());
	QRectF transformedRect = mapRectToParent(rectTransform.mapRect(rect()));

	double pointTop = transformedRect.top();
	double pointBottom = transformedRect.bottom();
	double pointLeft = transformedRect.left();
	double pointRight = transformedRect.right();

	QRectF parentBoundingRect = parentItem()->boundingRect();
	double bottomP = parentBoundingRect.bottom();
	double rightP = parentBoundingRect.right();

	if(itemCanCrossBorder == true)
	{
		LogDebug("Item can cross border" );
		setTransform(QTransform().translate(centerPoint.x(), centerPoint.y()).rotate(rotationDegree).translate(-centerPoint.x(), -centerPoint.y()));
		if(viewWindowType == ViewWindowType_MainWindow || viewWindowType == ViewWindowType_FullScreen)
		{
			LogDebug("Not mainwindow and fullscreen");
			if(type() == WorksheetItem_Entity)
				emit itemRotated(rotationDegree);

			else if(type() == WorksheetItem_Object && viewMode == ViewMode_Entity)
				emit itemRotated(rotationDegree);
		}
	}
	else
	{
		LogDebug("Else");
		if(pointTop >= 0 && pointLeft >= 0 && pointBottom <= bottomP && pointRight <= rightP)
		{
			setTransform(QTransform().translate(centerPoint.x(), centerPoint.y()).rotate(rotationDegree).translate(-centerPoint.x(), -centerPoint.y()));
			if(viewWindowType == ViewWindowType_MainWindow || viewWindowType == ViewWindowType_FullScreen)
			{
				if(type() == WorksheetItem_Entity)
					emit itemRotated(rotationDegree);

				else if(type() == WorksheetItem_Object && viewMode == ViewMode_Entity)
					emit itemRotated(rotationDegree);
			}
		}
		else
		{
			rotationDegree = prevRotationDegree;
		}
	}
}

void ItemBase::resizeVertical(QGraphicsSceneMouseEvent * event, int direction, double &changeInX, double &changeInY, QRectF &newRect)
{
	Q_UNUSED(changeInX);

	QRectF currentRect = rect();
	QRectF parentRect = parentItem()->boundingRect();
	// 	QPointF currentTopLeft = mapToScene(currentRect.topLeft());
	// 	QPointF currentBottomRight = mapToScene(currentRect.bottomRight());
	// 
	// 	QPointF cursorPos = event->scenePos();

	QPointF currentTopLeft = currentRect.topLeft();
	QPointF currentBottomRight = currentRect.bottomRight();

	QPointF cursorPos = event->pos();
	QPointF lastCursorPos = event->lastPos();

	//if(direction == Dir_North && cursorPos.y() < currentTopLeft.y())
	if(direction == Dir_North && cursorPos.y() < lastCursorPos.y())
	{
		//changeInY = currentTopLeft.y() - cursorPos.y();
		changeInY = lastCursorPos.y() - cursorPos.y();
		if(changeInY > 0)
		{
			if((currentRect.height() + changeInY) < parentRect.height())
			{
				newRect.setHeight(currentRect.height() + changeInY);
				resizeDirection += Res_IncUp;
			}
			else
				changeInY = 0;
		}
		else
			changeInY = 0;
	}
	//else if(direction == Dir_South && cursorPos.y() > currentBottomRight.y())
	else if(direction == Dir_South && cursorPos.y() > lastCursorPos.y())
	{
		//changeInY = cursorPos.y() - currentBottomRight.y();
		changeInY = cursorPos.y() - lastCursorPos.y();
		if(changeInY > 0)
		{
			if((currentRect.height() + changeInY) < parentRect.height())
			{
				newRect.setHeight(currentRect.height() + changeInY);
				resizeDirection += Res_IncDown;
			}
			else
				changeInY = 0;
		}
		else
			changeInY = 0;
	}
	else if(direction == Dir_North)
	{
		//changeInY = currentBottomRight.y() - cursorPos.y();
		changeInY = cursorPos.y() - lastCursorPos.y();
		if(changeInY < 0 || (newRect.height() - changeInY < minHeight))
		{
			changeInY = 0;
		}
		else
		{
			//newRect.setHeight(changeInY);
			newRect.setHeight(newRect.height() - changeInY);
			resizeDirection += Res_DecTop;
		}
	}
	else
	{
		//	changeInY = cursorPos.y() - currentTopLeft.y();
		changeInY = currentBottomRight.y() - cursorPos.y();
		//if(changeInY < minHeight)
		if(changeInY < 0 || (newRect.height() - changeInY < minHeight))
		{
			changeInY = 0;
		}
		else
		{
			newRect.setHeight(newRect.height() - changeInY);
			resizeDirection += Res_DecBottom;
		}
	}
}


void ItemBase::resizeHorizontal(QGraphicsSceneMouseEvent * event, int direction, double &changeInX, double &changeInY, QRectF &newRect)
{
	Q_UNUSED(changeInY);

	QRectF currentRect = rect();
	QRectF parentRect = parentItem()->boundingRect();
	// 	QPointF currentTopLeft = mapToScene(currentRect.topLeft());
	// 	QPointF currentBottomRight = mapToScene(currentRect.bottomRight());
	// 	QPointF cursorPos = event->scenePos();
	QPointF currentTopLeft = currentRect.topLeft();
	QPointF currentBottomRight = currentRect.bottomRight();
	QPointF cursorPos = event->pos();

	QPointF lastCursorPos = event->lastPos();

	//if(direction == Dir_West && cursorPos.x() < currentTopLeft.x())
	if(direction == Dir_West && cursorPos.x() < lastCursorPos.x())
	{
		//changeInX = currentTopLeft.x() - cursorPos.x();
		changeInX = lastCursorPos.x() - cursorPos.x();
		if(changeInX > 0)
		{
			if((currentRect.width() + changeInX) < parentRect.width())
			{
				newRect.setWidth(currentRect.width() + changeInX);
				resizeDirection = Res_IncLeft;
			}
			else
				changeInX = 0;
		}
		else
		{
			changeInX = 0;
			//resizeDirection = Res_IncLeft;
		}
	}
	//else if(direction == Dir_East && cursorPos.x() > currentBottomRight.x())
	else if(direction == Dir_East && cursorPos.x() > lastCursorPos.x() && cursorPos.x() > 0)
	{
		changeInX = cursorPos.x() - currentBottomRight.x();
		if((currentRect.width() + changeInX) < parentRect.width())
		{
			newRect.setWidth(currentRect.width() + changeInX);
			resizeDirection = Res_IncRight;
		}
		else
			changeInX = 0;
	}
	else if(direction == Dir_West)
	{
		//changeInX = currentBottomRight.x() - cursorPos.x();
		changeInX = cursorPos.x() - lastCursorPos.x() ;

		//if(changeInX < minWidth)
		if(changeInX < 0 || (newRect.width() - changeInX < minWidth))
		{
			changeInX = 0;
		}
		else
		{
			//newRect.setWidth(changeInX);
			newRect.setWidth(newRect.width() - changeInX);
			resizeDirection = Res_DecLeft;
		}
	}
	else
	{
		//changeInX = cursorPos.x() - currentTopLeft.x();
		changeInX = currentBottomRight.x() - cursorPos.x();
		if(changeInX < 0 || (newRect.width() - changeInX < minWidth))
		{
			changeInX = 0;
		}
		else
		{
			//newRect.setWidth(changeInX);
			newRect.setWidth(newRect.width() - changeInX);
			resizeDirection = Res_DecRight;
		}
	}
}


void ItemBase::recordAttributes()
{
	lastPos = pos();
	lastSize = rect().size();
	lastAngle = rotationDegree;
	lastEntityNamePos = entityNamePos;

	lastHorFlip = horizontalFlip;
	lastVerFlip = verticalFlip;
	lastZValue = zValue();
//	LogDebug(QString("Item Seq No: ") + QString::number(itemSeqNo) + QString(" - Last Pos: ") + posStr(lastPos) + " Last Size: " + sizeStr(lastSize) + " Last Angle: " + QString::number(lastAngle));
}

void ItemBase::mousePressEvent(QGraphicsSceneMouseEvent * event)
{
	itemCurrentState = State_Idle;

	QRectF currentRect = rect();
	//if((event->pos().x() >= currentRect.width() - 1) && (event->pos().y() >= currentRect.height() - 1))
	if(scene()->selectedItems().count() == 1)
	{
		selectedCorner = getCorner(event->pos());
		if(canRotate && selectedCorner != Corner_None)
		{
			if(scene()->selectedItems().size() == 1)
			{
				isRotating = true;
				itemCurrentState = State_Rotating;
			}
			return;
		}
		resizeDirection = 0;
		selectedPlaceHolder = getPlaceHolder(event->pos().x(), event->pos().y());

        // Entity-only: mid-edge handle is a virtual break point (split edge) instead of resize.
        if (type() == WorksheetItem_Entity &&
            (selectedPlaceHolder == Dir_North || selectedPlaceHolder == Dir_South || selectedPlaceHolder == Dir_East || selectedPlaceHolder == Dir_West))
        {
            EntityItem *entityItemValue = dynamic_cast<EntityItem *>(this);
            if (entityItemValue)
            {
                const bool didBeginEntityEdgeSplitDragValue =
                    entityItemValue->beginEntityEdgeSplitDrag(selectedPlaceHolder, event->scenePos());

                if (didBeginEntityEdgeSplitDragValue)
                {
                    isResizing = true;              // reuse resizing drag flow
                    itemCurrentState = State_Resizing;
                    QGraphicsItem::mousePressEvent(event);
                    return;
                }
            }
        }

		if(selectedPlaceHolder != 0)
		{
			isResizing = true;
			itemCurrentState = State_Resizing;
		}
	}
	QGraphicsItem::mousePressEvent(event);
}

void ItemBase::mouseReleaseEvent(QGraphicsSceneMouseEvent * event)
{
	isRotating = false;
	isResizing = false;

    // Entity-only: finish edge split drag.
    if (type() == WorksheetItem_Entity)
    {
        EntityItem *entityItemValue = dynamic_cast<EntityItem *>(this);
        if (entityItemValue && entityItemValue->isEntityEdgeSplitDragActive())
            entityItemValue->endEntityEdgeSplitDrag();
    }

	resizeDirection = 0;
/*
	if(itemMoveState == MoveState_Moving)
		itemMoveState = MoveState_MoveCompleted;
*/
	QGraphicsItem::mouseReleaseEvent(event);
}

void ItemBase::resetStateToIdle()
{
	itemCurrentState = State_Idle;
}

void ItemBase::setState(const ItemState &newState)
{
	itemCurrentState = newState;
}

ItemState ItemBase::getCurrentState() const
{
	return itemCurrentState;
}

QPointF ItemBase::getPrevPos() const
{
	return lastPos;
}

QSizeF ItemBase::getPrevSize() const
{
	return lastSize;
}

double ItemBase::getPrevRotationAngle() const
{
	return lastAngle;
}

QPointF ItemBase::getPrevEntityNamePos() const
{
	return lastEntityNamePos;
}
bool ItemBase::getPrevHorizontalFlip() const
{
	return lastHorFlip;
}

bool ItemBase::getPrevVerticalFlip() const
{
	return lastVerFlip;
}

double ItemBase::getPrevZValue() const
{
	return lastZValue;
}
/*
void ItemBase::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event)
{
if(viewMode == ViewMode_Plot)
{
emit viewModeChanged(ViewMode_Entity);
}
else if(viewMode  == ViewMode_Entity)
{
emit viewModeChanged(ViewMode_Plot);
}
}
*/


void ItemBase::keyPressEvent(QKeyEvent *event)
{
	if(viewMode == ViewMode_Entity && event->key() == Qt::Key_Delete)
	{
		event->ignore();		
	}
	else
		QGraphicsItem::keyPressEvent(event);
}

void ItemBase::hoverMoveEvent(QGraphicsSceneHoverEvent * event)
{
	if(isSelected())
	{
		if(scene()->selectedItems().count() > 1)
			return;

		cursorPoint = event->pos();
		//////////
		QRectF currentRect = rect();
		// 		if((event->pos().x() >= currentRect.width() - 1) && (event->pos().y() >= currentRect.height() - 1))
		if(canRotate && getCorner(event->pos()) != Corner_None)
		{
			if(scene()->selectedItems().size() == 1)
			{
				QPixmap cursorPixmap(appData->getImagePath("rotate.png"));
				setCursor(QCursor(cursorPixmap));
			}
			//setCursor(Qt::UpArrowCursor);
			return;
		}
		/////////////
		selectedPlaceHolder = getPlaceHolder(cursorPoint.x(),cursorPoint.y());

		switch(selectedPlaceHolder)
		{
		case Dir_East:
		case Dir_West:
		//	setCursor(Qt::SizeHorCursor);
			{
				QPixmap cursorPixmap(appData->getImagePath("horCursor.png"));
				cursorPixmap = cursorPixmap.transformed(transform(), Qt::SmoothTransformation);
				setCursor(QCursor(cursorPixmap));
			}
			break;
		case Dir_NorthEast:
		case Dir_SouthWest:
			//setCursor(Qt::SizeBDiagCursor);
			{
				QPixmap cursorPixmap(appData->getImagePath("rightCornerCursor.png"));
				cursorPixmap = cursorPixmap.transformed(transform(), Qt::SmoothTransformation);
				setCursor(QCursor(cursorPixmap));
			}
			break;
		case Dir_SouthEast:
		case Dir_NorthWest:
			//setCursor(Qt::SizeFDiagCursor);
			{
				QPixmap cursorPixmap(appData->getImagePath("leftCornerCursor.png"));
				cursorPixmap = cursorPixmap.transformed(transform(), Qt::SmoothTransformation);
				setCursor(QCursor(cursorPixmap));
			}

			break;
		case Dir_North:
		case Dir_South:
			//setCursor(Qt::SizeVerCursor);
			{
				QPixmap cursorPixmap(appData->getImagePath("verCursor.png"));
				//cursorPixmap = cursorPixmap.scaled(QSize(24,24), Qt::KeepAspectRatio, Qt::SmoothTransformation);
				cursorPixmap = cursorPixmap.transformed(transform(), Qt::SmoothTransformation);
				setCursor(QCursor(cursorPixmap));
			}

			break;
		default:
			setCursor(QCursor(Qt::ArrowCursor));
		}

		//update();
		QGraphicsItem::hoverMoveEvent(event);
	}
	else
	{
		setCursor(QCursor(Qt::ArrowCursor));
		QGraphicsItem::hoverMoveEvent(event);
	}
}

unsigned short int ItemBase::getPlaceHolder(short int x, short int y)
{
	short int cornerDirection = 0; //No corner
	for(int i=0; i<8; i++)
	{
		if(placeHolders[i].x1 <= x &&
			placeHolders[i].y1 <= y &&
			placeHolders[i].x2 >= x &&
			placeHolders[i].y2 >= y)
		{
			cornerDirection = placeHolders[i].direction;
			break;
		}
	}
	return cornerDirection;
}


int ItemBase::getItemType() const
{
	return itemType;
}


void ItemBase::setItemSeqNo(const int _itemSeqNo)
{
	itemSeqNo = _itemSeqNo;
}

int ItemBase::getItemSeqNo() const
{
	return itemSeqNo;
}


double ItemBase::getAngle(const QPointF &mousePos)
{
	//QTransform currentTransform = transform();
	//LogDebug("getAngle start");
	double angle = 0;
	QRectF currentRect = rect();
	QPointF centerPoint(currentRect.width()/2, currentRect.height()/2);
	QPointF centerPointInScene = mapToScene(centerPoint);

	QPointF currentTopLeft = currentRect.topLeft();
	// 	QPointF currentTopRight = currentRect.topRight();
	// 	QPointF currentTopLeftInScene = mapToScene(currentRect.topLeft());
	// 	QPointF currentTopRightInScene = mapToScene(currentRect.topRight());

	QPointF pos = mousePos;
	if(mousePos.x() < currentRect.x())
		pos.setX(currentRect.x());
	else if(mousePos.x() > currentRect.right())
		pos.setX(currentRect.right());

	if(mousePos.y() < currentRect.y())
		pos.setY(currentRect.y());
	else if(mousePos.y() > currentRect.bottom())
		pos.setY(currentRect.bottom());

	QPointF posInScene = mapToScene(pos);
	double semiDiagonal = sqrt(pow(currentRect.width() / 2, 2) + pow(currentRect.height()/2,2));

	//LogDebug(QString("CenterPointInScene= ") + QString::number(centerPointInScene.x()) + "," + QString::number(centerPointInScene.y()));
	//LogDebug(QString("PosInScene= ") + QString::number(posInScene.x()) + "," + QString::number(posInScene.y()));

	if(posInScene.x() >= centerPointInScene.x() && posInScene.y() < centerPointInScene.y())	//First quadrant
		angle = appData->radianToDegree(atan((posInScene.x() - centerPointInScene.x()) /(centerPointInScene.y() - posInScene.y())));
	else if(posInScene.x() > centerPointInScene.x() && posInScene.y() >= centerPointInScene.y())	//Fourth quadrant
		angle = 90 + appData->radianToDegree(atan((posInScene.y() - centerPointInScene.y()) / (posInScene.x() - centerPointInScene.x())));
	else if(posInScene.x() <= centerPointInScene.x() && posInScene.y() < centerPointInScene.y())	//Second quadrant
		angle = 360 - appData->radianToDegree(atan((centerPointInScene.x() - posInScene.x()) / (centerPointInScene.y() - posInScene.y())));
	else if(posInScene.x() <= centerPointInScene.x() && posInScene.y() > centerPointInScene.y())	//third quadrant
		angle = 180 + appData->radianToDegree(atan((centerPointInScene.x() - posInScene.x()) / (posInScene.y() - centerPointInScene.y())));

	//LogDebug(QString("Rotation Angle before adjustment = ") + QString::number(angle));

	double cornerAngle = appData->radianToDegree(acos((centerPoint.y() - currentTopLeft.y()) / semiDiagonal));

	//LogDebug(QString("Top left Corner Angle= ") + QString::number(cornerAngle));
	//LogDebug(QString("CenterPoint= ") + QString::number(centerPoint.x()) + "," + QString::number(centerPoint.y()) + QString("   CurrentTopLeft= ") + QString::number(currentTopLeft.x()) + "," + QString::number(currentTopLeft.y()) + QString("  SemiDiagonal= ") + QString::number(semiDiagonal));

	if(selectedCorner == Corner_TopLeft)
		angle += cornerAngle;
	else if(selectedCorner == Corner_TopRight)
		angle -= cornerAngle;
	else if(selectedCorner == Corner_BottomRight)
		angle -= 90 + (90 - cornerAngle);
	else if(selectedCorner == Corner_BottomLeft)
		angle -= cornerAngle + 180;

	//LogDebug(QString("Rotation Angle after adjustment of corner= ") + QString::number(angle));

	// 	setTransform(QTransform().translate(centerPoint.x(), centerPoint.y()).rotate(rotationDegree).translate(-centerPoint.x(), -centerPoint.y()));

	angle = fmod(angle, 360);

	if(angle < 0)
		angle += 360;

	//LogDebug(QString("Rotation Angle final= ") + QString::number(angle));
	return angle;
}



Corner ItemBase::getCorner(const QPointF &pos)
{
Corner activeCorner = Corner_None;
QRectF currentRect = rect();
if((pos.x() <= currentRect.left() + 1) && (pos.y() <= currentRect.top() + 1))
activeCorner = Corner_TopLeft;
else if((pos.x() >= currentRect.width() - 1) && (pos.y() <= currentRect.top() + 1))
activeCorner = Corner_TopRight;
else if((pos.x() >= currentRect.width() - 1) && (pos.y() >= currentRect.height() - 1))
activeCorner = Corner_BottomRight;
else if((pos.x() <= currentRect.left() + 1) && (pos.y() >= currentRect.height() - 1))
activeCorner = Corner_BottomLeft;

return activeCorner;
}

double ItemBase::getRotationAngle() const
{
	return rotationDegree;
}

void ItemBase::setRotationAngle(const double &angle, const bool &itemCanCrossBorder)
{
	//	rotationDegree = angle;
	rotateItem(angle, itemCanCrossBorder);	
}


QVariant ItemBase::itemChange(GraphicsItemChange change, const QVariant & value)
{
	if(change == ItemPositionChange && parentItem()) 
	{

		// value is the new top left position of this item in parent.
		QPointF newPos = value.toPointF();
		QRectF parentRect = parentItem()->boundingRect();

		QPointF curPos = pos();
		QRectF myRect = boundingRect();

		//  		LogDebug(QString("New Pos: ") + posStr(newPos) + "  , Cur Pos: " + posStr(curPos));
		//  		LogDebug(QString("Org MyRect: ") + rectStr(myRect));


		QPointF topLeft = mapToParent(myRect.topLeft());
		QPointF bottomRight = mapToParent(myRect.bottomRight());

		myRect = mapRectToParent(myRect);
		QPointF centerPoint(rect().width()/2, rect().height()/2);

		// 		LogDebug(QString("MyRect in parent: ") + rectStr(myRect));

		myRect.moveTopLeft(myRect.topLeft() + (newPos - curPos));

		// 		LogDebug(QString("MyRect shifted by newpos-curpos: ") + rectStr(myRect));

		QTransform rectTransform;
		centerPoint= QPointF(myRect.width()/2, myRect.height()/2);
		rectTransform.translate(centerPoint.x(),centerPoint.y()).rotate(rotationDegree).translate(-centerPoint.x(), -centerPoint.y());

		if(!parentRect.contains(myRect))		//If item is going outside the parent from top or left side
		{
			// Keep the item inside the parent rect.
			QPointF orgTopLeft = myRect.topLeft();
			{
				// 				LogDebug(QString("MyRect inside if object is out of entity: ") + rectStr(myRect));

				// 				LogDebug(QString("Top Left org: ") + posStr(myRect.topLeft()));


				QPointF topLeft = myRect.topLeft();
				if(topLeft.x() < parentRect.left())
					topLeft.setX(parentRect.left());
				else if(topLeft.x() > parentRect.right())
					topLeft.setX(parentRect.right() - myRect.width());
				if(topLeft.y() < parentRect.top())
					topLeft.setY(parentRect.top());
				else if(topLeft.y() > parentRect.bottom())
					topLeft.setY(parentRect.bottom() - myRect.height());

				// 				LogDebug(QString("Top Left moved to: ") + posStr(topLeft));
				myRect.moveTopLeft(topLeft);

				// 				LogDebug(QString("Top Right org: ") + posStr(myRect.topRight()));

				QPointF topRight = myRect.topRight();
				if(topRight.x() < parentRect.left())
					topRight.setX(parentRect.left() + myRect.width());
				else if(topRight.x() > parentRect.right())
					topRight.setX(parentRect.right());
				if(topRight.y() < parentRect.top())
					topRight.setY(parentRect.top());
				else if(topRight.y() > parentRect.bottom())
					topRight.setY(parentRect.bottom() - myRect.height());

				// 				LogDebug(QString("Top Right moved: ") + posStr(topRight));
				myRect.moveTopRight(topRight);

				// 				LogDebug(QString("Bottom Right org: ") + posStr(myRect.bottomRight()));
				QPointF bottomRight = myRect.bottomRight();
				if(bottomRight.x() < parentRect.left())
					bottomRight.setX(parentRect.left() + myRect.width());
				else if(bottomRight.x() > parentRect.right())
					bottomRight.setX(parentRect.right());
				if(bottomRight.y() < parentRect.top())
					bottomRight.setY(parentRect.top() + myRect.height());
				else if(bottomRight.y() > parentRect.bottom())
					bottomRight.setY(parentRect.bottom());

				// 				LogDebug(QString("Bottom Right moved: ") + posStr(bottomRight));
				myRect.moveBottomRight(bottomRight);

				// 				LogDebug(QString("Bottom Left org: ") + posStr(myRect.bottomLeft()));
				QPointF bottomLeft = myRect.bottomLeft();
				if(bottomLeft.x() < parentRect.left())
					bottomLeft.setX(parentRect.left());
				else if(bottomLeft.x() > parentRect.right())
					bottomLeft.setX(parentRect.right() - myRect.width());
				if(bottomLeft.y() < parentRect.top())
					bottomLeft.setY(parentRect.top() + myRect.height());
				else if(bottomLeft.y() > parentRect.bottom())
					bottomLeft.setY(parentRect.bottom());

				// 				LogDebug(QString("Bottom Left Moved: ") + posStr(bottomLeft));
				myRect.moveBottomLeft(bottomLeft);
			}

			QPointF movedTopLeft = myRect.topLeft();

			// 			LogDebug(QString("MyRect Moved before transformation: ") + rectStr(myRect));

			QTransform rectTransform2;
			rectTransform2.translate(centerPoint.x(),centerPoint.y()).rotate(-rotationDegree).translate(-centerPoint.x(), -centerPoint.y());
			// 			QPointF topLeft = mapToParent(rectTransform.map(myRect.topLeft()));
			// 			QPointF bottomRight = mapToParent(rectTransform.map(myRect.bottomRight()));
			//	myRect = rectTransform2.mapRect(myRect);

			//LogDebug(QString("Moving object to: ") + posStr(myRect.topLeft()));
			//LogDebug(QString("MyRect Moved: ") + rectStr(myRect));

			QPointF newFinalPos = newPos - (orgTopLeft - movedTopLeft);

			// 			LogDebug(QString("Pos returned: ") + posStr(newFinalPos));
			//return myRect.topLeft();
			return newFinalPos;
		}

		/*
		newPos.setX(newPos.x() + myRect.width());
		newPos.setY(newPos.y() + myRect.height());
		if (!parentRect.contains(newPos)) 
		{
		// Keep the item inside the parent rect.
		newPos.setX(qMin(newPos.x(), parentRect.right() ) - myRect.width());
		newPos.setY(qMin(newPos.y(), parentRect.bottom()) - myRect.height());
		return newPos;
		}
		*/
	}

	return QGraphicsItem::itemChange(change, value);
}


void ItemBase::resize(const QSizeF &newSize)
{
	QRectF parentRect = parentItem()->boundingRect();
	QRectF newBoundingRect = QRectF(QPointF(0,0),newSize);
	LogDebug("parentRect: " + rectStr(parentRect));

	LogDebug("New BoundingRect: " + rectStr(newBoundingRect));

	newBoundingRect = mapRectToParent(newBoundingRect);
	LogDebug("New BoundingRect after mapping to parent: " + rectStr(newBoundingRect));


	if(!parentRect.contains(newBoundingRect)) {
		LogDebug("ParentRect doesnot contains newBoundingRect. So returning.");
		return;
	}

	QPointF centerPoint(rect().width()/2, rect().height()/2);
	rotateAboutPoint = centerPoint;

	double curRotationDegree = rotationDegree;
	rotateItem(0, true);
	QRectF newRect(0, 0, newSize.width(), newSize.height());
	setRect(newRect);

	centerPoint = QPointF(rect().width()/2, rect().height()/2);
	rotateAboutPoint = centerPoint;

	rotateItem(curRotationDegree, true);
	moveBy(0.0001,0.0001);
	moveBy(-0.0001,-0.0001);
}

QRectF ItemBase::getGeometryAfterRotation() const
{
	QSizeF rotatedSize;
	QTransform rectTransform;
	QRectF currentRect(QPointF(0,0), rect().size());
	QPointF centerPoint(rect().size().width()/2, rect().size().height()/2);

	rectTransform.translate(centerPoint.x(),centerPoint.y()).rotate(rotationDegree).translate(-centerPoint.x(), -centerPoint.y());
	QRectF rotatedRect = rectTransform.mapRect(currentRect);
	rotatedRect.moveTopLeft(QPointF(rotatedRect.topLeft().x() + pos().x(), rotatedRect.topLeft().y() + pos().y()));

	return QRectF(rotatedRect.topLeft(),rotatedRect.size());
}


bool ItemBase::loadImage(const QByteArray & imageData, const QSizeF &defaultSize)
{
	bool returnValue = false;

	returnValue = svgRenderer.load(imageData);
	QRectF itemRect;
	if(defaultSize.width() <= 0 || defaultSize.height() <= 0)
		itemRect.setSize(svgRenderer.defaultSize());
	else
		itemRect.setSize(defaultSize);
	setRect(itemRect);

	return returnValue;
}

void ItemBase::flipHorizontal()
{
	horizontalFlip = !horizontalFlip;
	flip();
}

void ItemBase::flipVertical()
{
	verticalFlip = !verticalFlip;
	flip();
}

bool ItemBase::isHorizontalFlip() const
{
	return horizontalFlip;
}

bool ItemBase::isVerticalFlip() const
{
	return verticalFlip;
}


void ItemBase::flipItem(const bool &horFlip, const bool &verFlip)
{
	horizontalFlip = horFlip;
	verticalFlip = verFlip;
	flip();
}

void ItemBase::flip()
{

}

QString ItemBase::getFlipString(const QRectF &viewBoxRect) const
{
	int horScaling = horizontalFlip? -1 : 1;
	int verScaling = verticalFlip? -1: 1;
	double xTransform = horizontalFlip? viewBoxRect.width() : 0;
	double yTransform = verticalFlip? viewBoxRect.height() : 0;
	
	//<g transform="translate(0,0) scale(1,1)">
	QString flipStr = "<g transform=\"translate(" + QString::number(xTransform)+ "," + QString::number(yTransform)
		+ ") scale(" + QString::number(horScaling) + "," + QString::number(verScaling) + ")\">";

	return flipStr;
}
