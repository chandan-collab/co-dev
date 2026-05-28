#include <QPointF>
#include <QGraphicsView>
//#include <QMatrix>
#include "EntityItem.h"

#include "ApplicationData.h"
#include "FormOptionsDialog.h"
#include "Graphics.h"
#include "WorksheetScene.h"
#include "MainWindow.h"
#include "Spelling_vv.h"
#include "VastuRules.h"
#include "VaastuPurushItem.h"
#include "ShaktiChakraGraphics.h"

double EntityItem::entityZValue = 1000.0; 

/*
QSvgRenderer EntityItem::favSvgRenderer = QSvgRenderer();
QSvgRenderer EntityItem::unFavSvgRenderer = QSvgRenderer();
QSvgRenderer EntityItem::neutralSvgRenderer = QSvgRenderer();
QSvgRenderer EntityItem::altSvgRenderer = QSvgRenderer();
*/

QSvgRenderer favSvgRenderer;
QSvgRenderer unFavSvgRenderer;
QSvgRenderer neutralSvgRenderer;
QSvgRenderer altSvgRenderer;


EntityItem::EntityItem(const int &_viewWindowType, QGraphicsItem *parent)
:ItemBase(parent, 10, 10, ViewMode_Plot)
//:QGraphicsRectItem(parent), minWidth(10), minHeight(10), viewMode(ViewMode_Plot)
{
	//Prashant
	isPrinting = false;
	entityAuspiciousness = -1;

	//If entityNamePos default is changed then change the default vale of entityNamePos in EntityData with same value;
	entityNamePos.setX(20);
	entityNamePos.setY(2);

	setRect(0,0,100,100);

	//startPos.setX(25);
	//startPos.setY(10);
	isResizing = false;
	isFocused = true;
	placeHolderSize = 4;
	viewWindowType = _viewWindowType;

	lastPos.setX(0);
	lastPos.setY(0);

	if(viewMode == ViewMode_Plot)
	{
		setFlag(QGraphicsItem::ItemIsMovable, true);
		setFlag(QGraphicsItem::ItemIsSelectable, true);
		//setFlag(QGraphicsItem::ItemClipsChildrenToShape, true);
		setAcceptHoverEvents(true);
	}
	else
	{
		setFlag(QGraphicsItem::ItemIsMovable, false);
		setFlag(QGraphicsItem::ItemIsSelectable, false); 	
		//setFlag(QGraphicsItem::ItemIsFocusable, false);
	}
	//setFlag(QGraphicsItem::ItemClipsToShape, true);
	//setFlag(QGraphicsItem::ItemClipsChildrenToShape, true);

	setZValue(entityZValue++);
	init();
}

//This constructor is called to create a parent entity for Entity Mode. It should not be called otherwise
EntityItem::EntityItem(const EntityItem& item, int fake)
:ItemBase(NULL, item.minWidth, item.minHeight, ViewMode_Entity)
// :QGraphicsRectItem(0), minWidth(item.minWidth), minHeight(item.minHeight),viewMode(ViewMode_Entity)
{
    Q_UNUSED(fake);
    init();


	copyData(item);

 	setFlag(QGraphicsItem::ItemIsMovable, false);
 	setFlag(QGraphicsItem::ItemIsSelectable, false);
 	setFlag(QGraphicsItem::ItemIsFocusable, false);
	setAcceptHoverEvents(true);
	
	//These flags are used only in Entity Mode
 //	setFlag(QGraphicsItem::ItemClipsToShape, true);
	//setFlag(QGraphicsItem::ItemClipsChildrenToShape, true);
}

void EntityItem::init()
{
	contextMenu = NULL;
	isChangingNamePos = false;
    isEntityEdgeSplitDragActiveValue = false;
    draggedEntityPolygonPointIndexValue = -1;
	gridCells = new QVector<QPolygonF>(81);

	//setZValue(1000);

	for(int i=0; i<81; i++)	//81 for 81 ekashipati cells
		gridCellColors.append(Qt::white);

/*
	auspIndicatorSVG = "<?xml version=\"1.0\" encoding=\"utf-8\"?> \
		<!DOCTYPE svg PUBLIC \"-//W3C//DTD SVG 1.1//EN\" \"http://www.w3.org/Graphics/SVG/1.1/DTD/svg11.dtd\"> \
		<svg width=\"32\" height=\"32\" viewBox=\"0 0 32 32\" xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\"> \
		<circle cx=\"16\" cy=\"16\" r=\"16\" fill=\"#ffffff\"/> \
		</svg>";*/

	//appData->objectImages.getFileData(appData->vaastuRules().objects.getData(itemType).getImageFileName())


    //setFlag(QGraphicsItem::ItemClipsToShape, true); //Commented temporarily for testing 4 jul 2020

	if(favSvgRenderer.isValid() == false)
		favSvgRenderer.load(appData->getImagePath("Favorable.svg"));
	if(unFavSvgRenderer.isValid() == false)
		unFavSvgRenderer.load(appData->getImagePath("Unfavorable.svg"));
	if(neutralSvgRenderer.isValid() == false)
		neutralSvgRenderer.load(appData->getImagePath("Neutral.svg"));
	if(altSvgRenderer.isValid() == false)
		altSvgRenderer.load(appData->getImagePath("Alternative.svg"));


	canRotate = true;
	canFlip = false;
}

EntityItem::~EntityItem()
{
	gridCells->clear();
	delete gridCells;
	gridCells = NULL;
	itemType = 0;
	if(contextMenu != NULL)
	{
		delete contextMenu;
// 		delete sendToBackAction;
// 		delete bringToFrontAction;
		delete resizeAction;
		delete namePosAction;
		delete optionsAction;

		contextMenu = NULL;
// 		sendToBackAction = NULL;
// 		bringToFrontAction = NULL;
		resizeAction = NULL;
		namePosAction = NULL;
		optionsAction = NULL;
	}
}

EntityItem & EntityItem::operator=(const EntityItem& item)
{
	copyData(item);
	return (*this);
}

void EntityItem::copyData(const EntityItem &item)
{
	setRect(item.rect());
	itemSeqNo = item.itemSeqNo;
	//itemType = item.itemType;
	setItemType(item.itemType);

	//startPos = item.startPos;
	//endPos = item.endPos;
	lastPos = item.lastPos;
	entityNamePos = item.entityNamePos;
	cursorPoint = item.cursorPoint;
	canRotate = item.canRotate;
	canFlip = item.canFlip;
	rotationDegree = item.rotationDegree;
	isResizing = false;
	isFocused = item.isFocused;
	placeHolderSize = item.placeHolderSize;
	resizeDirection = item.resizeDirection;
	selectedPlaceHolder = item.selectedPlaceHolder;
	viewWindowType = item.viewWindowType;
	isPrinting = item.isPrinting;

	for(int i=0; i<8; i++)
	{
		placeHolders[0].x1 = -100;
		placeHolders[0].x2 = -100;
		placeHolders[0].y2 = -100;
		placeHolders[0].direction = Dir_Undefined;
	}

	gridCells->clear();
	*gridCells += *(item.gridCells);
	entityAuspiciousness = item.entityAuspiciousness;
	for(int i=0; i<81; i++)	//81 for 81 ekashipati cells
		gridCellColors.replace(i,item.gridCellColors.at(i));

	horizontalFlip = item.horizontalFlip;
	verticalFlip = item.verticalFlip;

	setZValue(item.zValue());
	flip();
}

void EntityItem::setItemType(const int _itemType)
{
	itemType = _itemType;
	if(itemType < MiscItem_None)
	{
		bool isAllowEntityMode = appData->vaastuRules().entities.getData(itemType).getAllowEntityMode();
		canFlip = !isAllowEntityMode;
		if(isAllowEntityMode == false)
		{
			QRectF itemRect = rect();
			QSizeF entityDefaultSize = appData->vaastuRules().entities.getData(itemType).getDefaultSize();
			entityDefaultSize = appData->mapSizeFromInch(entityDefaultSize, ((WorksheetScene*) scene())->getPlot()->getPixelPerInch());
			if(entityDefaultSize.width() < 5)
				entityDefaultSize.setWidth(5);
			if(entityDefaultSize.height() < 5)
				entityDefaultSize.setHeight(5);

			itemRect.setSize(entityDefaultSize);

			//setRect(itemRect);
			//svgRenderer.load(appData->objectImages.getFileData(appData->vaastuRules().entities.getData(itemType).getEntitySvgFileName()));
			loadImage(appData->objectImages.getFileData(appData->vaastuRules().entities.getData(itemType).getEntitySvgFileName()), itemRect.size());
		}

		setToolTip(appData->getSystemTipText(appData->vaastuRules().entities.getData(itemType).getFullName()));
	}
	else if(itemType == MiscItem_Circle)
		setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Ellipse)));
	else if(itemType == MiscItem_Rectangle)
		setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Rectangle)));
}
/*

int EntityItem::getItemType() const
{
	return itemType;
}

void EntityItem::setItemSeqNo(const int _itemSeqNo)
{
	itemSeqNo = _itemSeqNo;
}

int EntityItem::getItemSeqNo() const
{
	return itemSeqNo;
}
*/

void EntityItem::setEntityNamePos(const QPointF &_pos)
{
	entityNamePos = _pos;
}

QPointF EntityItem::getEntityNamePos() const
{
	return entityNamePos;
}

int EntityItem::getEntityPolygonVertexIndexAtLocalPos(const QPointF &localMousePosValue, const double &hitRadiusValue) const
{
    if (!hasEntityPolygonPointsLocal() || entityPolygonPointsLocalValue.size() < 3)
        return -1;

    const double hitRadiusSquaredValue = hitRadiusValue * hitRadiusValue;

    for (int polygonPointIndexValue = 0; polygonPointIndexValue < entityPolygonPointsLocalValue.size(); ++polygonPointIndexValue)
    {
        const QPointF polygonPointLocalValue = entityPolygonPointsLocalValue.at(polygonPointIndexValue);
        const QPointF deltaValue = polygonPointLocalValue - localMousePosValue;
        const double distanceSquaredValue = (deltaValue.x() * deltaValue.x()) + (deltaValue.y() * deltaValue.y());

        if (distanceSquaredValue <= hitRadiusSquaredValue)
            return polygonPointIndexValue;
    }

    return -1;
}

static QVector<QPointF> buildRectanglePolygonPointsLocalValue(const QSizeF &rectSizeValue)
{
    QVector<QPointF> rectanglePolygonPointsLocalValue;
    rectanglePolygonPointsLocalValue.reserve(4);
    rectanglePolygonPointsLocalValue.append(QPointF(0.0, 0.0));
    rectanglePolygonPointsLocalValue.append(QPointF(rectSizeValue.width(), 0.0));
    rectanglePolygonPointsLocalValue.append(QPointF(rectSizeValue.width(), rectSizeValue.height()));
    rectanglePolygonPointsLocalValue.append(QPointF(0.0, rectSizeValue.height()));
    return rectanglePolygonPointsLocalValue;
}

bool EntityItem::isEntityEdgeSplitDragActive() const
{
    return isEntityEdgeSplitDragActiveValue;
}

bool EntityItem::beginEntityEdgeSplitDrag(const int &selectedPlaceHolderDirectionValue, const QPointF &sceneMousePosValue)
{
    if (itemType == MiscItem_Circle)
        return false;

    // Ensure polygon exists: rectangle default.
    if (!hasEntityPolygonPointsLocal() || entityPolygonPointsLocalValue.size() < 3)
        entityPolygonPointsLocalValue = buildRectanglePolygonPointsLocalValue(rect().size());

    const int polygonPointCountValue = entityPolygonPointsLocalValue.size();
    if (polygonPointCountValue < 3)
        return false;

    int startIndexValue = -1;
    // int endIndexValue = -1;

    if (!(selectedPlaceHolderDirectionValue == Dir_North ||
          selectedPlaceHolderDirectionValue == Dir_East  ||
          selectedPlaceHolderDirectionValue == Dir_South ||
          selectedPlaceHolderDirectionValue == Dir_West))
    {
        return false;
    }

    // Choose the polygon edge to split dynamically (works after multiple splits).
    double bestScoreValue = 0.0;
    bool hasBestScoreValue = false;

    for (int edgeStartIndexValue = 0; edgeStartIndexValue < polygonPointCountValue; ++edgeStartIndexValue)
    {
        const int edgeEndIndexValue = (edgeStartIndexValue + 1) % polygonPointCountValue;

        const QPointF edgeStartPointValue = entityPolygonPointsLocalValue.at(edgeStartIndexValue);
        const QPointF edgeEndPointValue = entityPolygonPointsLocalValue.at(edgeEndIndexValue);

        const QPointF edgeMidPointValue((edgeStartPointValue.x() + edgeEndPointValue.x()) * 0.5,
                                        (edgeStartPointValue.y() + edgeEndPointValue.y()) * 0.5);

        double edgeScoreValue = 0.0;
        if (selectedPlaceHolderDirectionValue == Dir_North)
            edgeScoreValue = -edgeMidPointValue.y(); // smaller y => better (more north)
        else if (selectedPlaceHolderDirectionValue == Dir_South)
            edgeScoreValue = edgeMidPointValue.y();  // larger y => better (more south)
        else if (selectedPlaceHolderDirectionValue == Dir_East)
            edgeScoreValue = edgeMidPointValue.x();  // larger x => better (more east)
        else // Dir_West
            edgeScoreValue = -edgeMidPointValue.x(); // smaller x => better (more west)

        if (!hasBestScoreValue || edgeScoreValue > bestScoreValue)
        {
            hasBestScoreValue = true;
            bestScoreValue = edgeScoreValue;
            startIndexValue = edgeStartIndexValue;
        }
    }

    if (startIndexValue < 0)
        return false;

    const int endIndexValue = (startIndexValue + 1) % polygonPointCountValue;

    const QPointF startPointValue = entityPolygonPointsLocalValue.at(startIndexValue);
    const QPointF endPointValue = entityPolygonPointsLocalValue.at(endIndexValue);

    const QPointF midPointValue((startPointValue.x() + endPointValue.x()) * 0.5,
                                (startPointValue.y() + endPointValue.y()) * 0.5);

    const int insertIndexValue = startIndexValue + 1;
    entityPolygonPointsLocalValue.insert(insertIndexValue, midPointValue);

    draggedEntityPolygonPointIndexValue = insertIndexValue;
    isEntityEdgeSplitDragActiveValue = true;

    updateEntityEdgeSplitDrag(sceneMousePosValue);
    return true;
}

void EntityItem::updateEntityEdgeSplitDrag(const QPointF &sceneMousePosValue)
{
    if (!isEntityEdgeSplitDragActiveValue)
        return;

    if (draggedEntityPolygonPointIndexValue < 0 || draggedEntityPolygonPointIndexValue >= entityPolygonPointsLocalValue.size())
        return;

    const QPointF localMousePosValue = mapFromScene(sceneMousePosValue);

    // Clamp inside rect (Step-3 minimal; avoids boundingRect changes).
    // Allow dragging outside; auto-expand rect container to contain polygon (Option A).
    entityPolygonPointsLocalValue[draggedEntityPolygonPointIndexValue] = localMousePosValue;

    // Expand rect and normalize polygon points so local coordinates remain stable (top-left at 0,0).
    QPolygonF entityPolygonLocalValue;
    entityPolygonLocalValue.reserve(entityPolygonPointsLocalValue.size());
    for (int polygonPointIndexValue = 0; polygonPointIndexValue < entityPolygonPointsLocalValue.size(); ++polygonPointIndexValue)
        entityPolygonLocalValue.append(entityPolygonPointsLocalValue.at(polygonPointIndexValue));

    const QRectF entityPolygonBoundsLocalValue = entityPolygonLocalValue.boundingRect();
    const QRectF currentRectLocalValue = rect();

    // If polygon exceeds rect, grow rect and shift points so minimum x/y become 0.
    if (!currentRectLocalValue.contains(entityPolygonBoundsLocalValue))
    {
        // This is the offset we will remove from polygon points.
        const QPointF polygonTopLeftLocalOffsetValue = entityPolygonBoundsLocalValue.topLeft();

        // Move item position in scene so the polygon does not visually jump.
        const QPointF scenePosBeforeValue = mapToScene(QPointF(0.0, 0.0));
        const QPointF scenePosAfterValue = mapToScene(polygonTopLeftLocalOffsetValue);
        const QPointF sceneDeltaValue = scenePosAfterValue - scenePosBeforeValue;
        setPos(pos() + sceneDeltaValue);

        // Shift polygon points into new local coordinate system.
        for (int polygonPointIndexValue = 0; polygonPointIndexValue < entityPolygonPointsLocalValue.size(); ++polygonPointIndexValue)
            entityPolygonPointsLocalValue[polygonPointIndexValue] = entityPolygonPointsLocalValue.at(polygonPointIndexValue) - polygonTopLeftLocalOffsetValue;

        // Grow rect so it fully contains the shifted polygon.
        const QRectF shiftedPolygonBoundsLocalValue = QRectF(QPointF(0.0, 0.0), entityPolygonBoundsLocalValue.size());
        const double newRectWidthValue = qMax(currentRectLocalValue.width(), shiftedPolygonBoundsLocalValue.right());
        const double newRectHeightValue = qMax(currentRectLocalValue.height(), shiftedPolygonBoundsLocalValue.bottom());

        prepareGeometryChange();
        setRect(QRectF(0.0, 0.0, newRectWidthValue, newRectHeightValue));
    }

    emit itemGeometryChanged(); //whenever polygon is updated. That will ensure WorksheetScene::itemChanged() runs and stores polygon into layoutData->floors.
    update();
}

void EntityItem::endEntityEdgeSplitDrag()
{
    isEntityEdgeSplitDragActiveValue = false;
    draggedEntityPolygonPointIndexValue = -1;
}

void EntityItem::setEntityPolygonPointsLocal(const QVector<QPointF> &entityPolygonPointsLocalValue)
{
    this->entityPolygonPointsLocalValue = entityPolygonPointsLocalValue;
}

QVector<QPointF> EntityItem::getEntityPolygonPointsLocal() const
{
    return entityPolygonPointsLocalValue;
}

bool EntityItem::hasEntityPolygonPointsLocal() const
{
    return !entityPolygonPointsLocalValue.isEmpty();
}

void EntityItem::clearEntityPolygonPointsLocal()
{
    entityPolygonPointsLocalValue.clear();
}

void EntityItem::setIsPrinting(const bool &printing)
{
	isPrinting = printing;
}

void EntityItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
											 QWidget *widget)
{
	Q_UNUSED(widget);

////// only for testing
/*
painter->save();
QFont testfont("AnupamaMedium");
painter->setFont(testfont);
painter->drawText(20,50,"\"Œ‹¬°ë ‰§G „¬iKÇ†Ç°=ò =°i†Çò ¢‡=òY¼`Ç");

painter->restore();
*/
//////// testing over

	bool isAllowEntityMode = appData->vaastuRules().entities.getData(itemType).getAllowEntityMode();

	//Set Scale value
	double scaleValue = 1;
	if(scene()->views().count() > 0)
		scaleValue = appData->mainWindow->getScaleValue();
	else
		scaleValue = transform().m11();

	if(scaleValue <= 1)
		scaleValue = 1;

	//Draw the outer boundry Rect or Ellipse
	QRectF itemRect = rect();

	if(itemRect.width() < 2 || itemRect.height() < 2)
		return;
	//borderPen.setWidthF(1);
	//painter->setPen(borderPen);
	painter->save();
	QPen borderPen(appData->options().displayOptions.borderColor);
	if(appData->options().displayOptions.borderThickness == Thickness_Thick)
		borderPen.setWidth(2);
	painter->setPen(borderPen);
	

    /*if(isAllowEntityMode == true)	//If entity mode is allowed
	{
		if(itemType != MiscItem_Circle)
			painter->drawRect(itemRect.adjusted(.5,.5,-0.5,-0.5));
		else
		{
			painter->drawEllipse(QPointF((itemRect.width()/2) - 0.5, (itemRect.height()/2) -0.5), (itemRect.width()/2) - 1, (itemRect.height()/2) - 1);
		}
    }*/
    if(isAllowEntityMode == true)	//If entity mode is allowed
    {
        if(itemType != MiscItem_Circle)
        {
            // Draw multi-corner polygon if present, otherwise draw rectangle (backward compatible).
            if(hasEntityPolygonPointsLocal() && entityPolygonPointsLocalValue.size() >= 3)
            {
                QPolygonF entityPolygonLocalValue;
                entityPolygonLocalValue.reserve(entityPolygonPointsLocalValue.size());
                for (int polygonPointIndexValue = 0; polygonPointIndexValue < entityPolygonPointsLocalValue.size(); ++polygonPointIndexValue)
                    entityPolygonLocalValue.append(entityPolygonPointsLocalValue.at(polygonPointIndexValue));

                painter->drawPolygon(entityPolygonLocalValue);
            }
            else
            {
                painter->drawRect(itemRect.adjusted(.5,.5,-0.5,-0.5));
            }
        }
        else
        {
            painter->drawEllipse(QPointF((itemRect.width()/2) - 0.5, (itemRect.height()/2) -0.5), (itemRect.width()/2) - 1, (itemRect.height()/2) - 1);
        }
    }
	else
	{
// 		QSvgRenderer svgRenderer;
// 		svgRenderer.load(appData->objectImages.getFileData(appData->vaastuRules().entities.getData(itemType).getEntitySvgFileName()));
		svgRenderer.render(painter, itemRect); //IT IS IMPORTANT LINE. DO NOT DELETE. 
	}

	painter->restore();


	if(/*viewMode == ViewMode_Plot && */(option->state & QStyle::State_Selected))
	{
		cursorPoint.setX(0);
		cursorPoint.setY(0);
		highlightSelected(this, painter, option);

        // Draw polygon vertex handles in entity auspiciousness color style (for every corner).
        if (hasEntityPolygonPointsLocal() && entityPolygonPointsLocalValue.size() >= 3)
        {
            painter->save();

            QColor entityPolygonVertexHandleFillColorValue = appData->options().displayOptions.borderColor;
            if (entityAuspiciousness >= 0)
            {
                if (entityAuspiciousness == Strength_Unfavorable)
                    entityPolygonVertexHandleFillColorValue = appData->options().colorOptions.avoidableColor;
                else if (entityAuspiciousness == Strength_Neutral)
                    entityPolygonVertexHandleFillColorValue = appData->options().colorOptions.neutralColor;
                else if (entityAuspiciousness == Strength_Alternative)
                    entityPolygonVertexHandleFillColorValue = appData->options().colorOptions.moderateColor;
                else if (entityAuspiciousness == Strength_Favorable)
                    entityPolygonVertexHandleFillColorValue = appData->options().colorOptions.favorableColor;
            }

            QPen entityPolygonVertexHandlePenValue(entityPolygonVertexHandleFillColorValue);
            entityPolygonVertexHandlePenValue.setCosmetic(true);
            painter->setPen(entityPolygonVertexHandlePenValue);
            painter->setBrush(QBrush(entityPolygonVertexHandleFillColorValue, Qt::SolidPattern));

            // Handle size should stay visually constant regardless of zoom.
            const double entityPolygonVertexHandleRadiusValue = qMax(2.0, 3.5 / scaleValue);

            for (int polygonPointIndexValue = 0;
                 polygonPointIndexValue < entityPolygonPointsLocalValue.size();
                 ++polygonPointIndexValue)
            {
                const QPointF polygonPointLocalValue = entityPolygonPointsLocalValue.at(polygonPointIndexValue);
                painter->drawEllipse(polygonPointLocalValue,
                                     entityPolygonVertexHandleRadiusValue,
                                     entityPolygonVertexHandleRadiusValue);
            }

            painter->restore();
        }

		drawResizeAreas(painter);
	}
	else
	{
		isChangingNamePos = false;
	}


	if(itemType > MiscItem_None)	//Note: Return from this method if item is rectangle or circle
		return;


	////////////////// Following code executes for entities other then rectangle and circle /////


	double entityModeEntityScale = 0.0;

	if(viewMode == ViewMode_Entity && scene() != NULL)
		entityModeEntityScale = ((WorksheetScene*)scene())->getEntityModeScale()/100.0;


	//Show entity name and size
	if(isAllowEntityMode == true && 
		((isPrinting == false && (appData->options().displayOptions.showEntityName || appData->options().displayOptions.showEntitySize)) ||
		 (isPrinting == true &&  (appData->options().printOptions.showEntityName		|| appData->options().printOptions.showEntitySize  ))
		))
	{
		//QPen pen(Qt::darkGray);
		painter->save();
		QPen pen(appData->options().colorOptions.entityNameColor);
		painter->setPen(pen);
		QFont nameFont = appData->appSystemFont;
		nameFont.setPointSize(appData->options().fontOptions.entityNameFontPointSize);

		double fontPointSizeDbl = nameFont.pointSizeF() / scaleValue;
 		nameFont.setPointSizeF(fontPointSizeDbl);
		painter->setFont(nameFont);
		QFontMetrics fm(nameFont);
	
		QSize entitySize = boundingRect().size().toSize();
		QRectF rectForName;
		rectForName.setTopLeft(entityNamePos);
		rectForName.setWidth(entitySize.width() - entityNamePos.x());
		rectForName.setHeight(entitySize.height() - entityNamePos.y());
		QRectF usedRectForName;

		QRectF rectForSize;

		if(viewWindowType != ViewWindowType_Preview)	//Don't show entity name in auspicious window (Preview window)
		{
			if((isPrinting == false && appData->options().displayOptions.showEntityName) ||
				(isPrinting == true && appData->options().printOptions.showEntityName))
			{
				painter->drawText(rectForName, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, appData->vaastuRules().entities.getData(itemType).getFullName(), &usedRectForName);
				rectForSize = usedRectForName;
				rectForSize.setY(usedRectForName.y() + usedRectForName.height());
				rectForSize.setWidth(rectForName.width());
				rectForSize.setHeight(rectForName.height() - usedRectForName.height());
			}
			else
				rectForSize = rectForName;

			if((isPrinting == false && appData->options().displayOptions.showEntitySize) ||
				(isPrinting == true && appData->options().printOptions.showEntitySize))
			{
				QSizeF curSize;
				curSize.setWidth(appData->pixelToInch(((WorksheetScene*)scene())->getPlot()->getPixelPerInch(), rect().width()));
				curSize.setHeight(appData->pixelToInch(((WorksheetScene*)scene())->getPlot()->getPixelPerInch(), rect().height()));

// 				curSize = appData->mapSizeFromInchToUnit(curSize, appData->mainWindow->topLayout()->getMeasurementUnit());
// 				QString sizeStr = appData->spelling.getText(Spl_LeftParenthesis) + appData->number(curSize.width()) + " " + appData->spelling.getText(Spl_MultiplySign) + " " + appData->number(curSize.height()) + " " + appData->spelling.getMeasurementUnitName(appData->mainWindow->topLayout()->getMeasurementUnit(), 2)+ appData->spelling.getText(Spl_RightParenthesis);
				QString sizeStr = appData->spelling.getText(Spl_LeftParenthesis) + appData->getSizeString(curSize, appData->mainWindow->topLayout()->getMeasurementUnit(), 1) + appData->spelling.getText(Spl_RightParenthesis);
				painter->drawText(rectForSize, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, sizeStr);
			}
		}
		painter->restore();
	}

	if(viewWindowType == ViewWindowType_MainWindow || viewWindowType == ViewWindowType_FullScreen)
	{
		if(entityAuspiciousness >= 0)
		{
			painter->save();

			QRectF rectToDraw = rect();

			if(isPrinting == true)
			{
				QRectF svgRect(0,0,16/scaleValue,16/scaleValue);
				if(svgRect.width() > rectToDraw.width() || svgRect.height() > rectToDraw.height())
				{
					double minSide = qMin(rectToDraw.width(), rectToDraw.height());
					svgRect.setWidth(minSide);
					svgRect.setHeight(minSide);
				}

				if(entityAuspiciousness == Strength_Unfavorable)
				{
					if(appData->options().printOptions.showAuspInTopLeftCorner)
						unFavSvgRenderer.render(painter, svgRect);
					if(appData->options().printOptions.showAuspInTopRightCorner)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()-svgRect.width(), 0));
						unFavSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInBottomRightCorner)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()-svgRect.width(), rectToDraw.height()-svgRect.height()));
						unFavSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInBottomLeftCorner)
					{
						svgRect.moveTopLeft(QPointF(0, rectToDraw.height()-svgRect.height()));
						unFavSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInCenter)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()/2-svgRect.width()/2, rectToDraw.height()/2-svgRect.height()/2));
						unFavSvgRenderer.render(painter, svgRect);
					}
				}
				else if(entityAuspiciousness == Strength_Favorable)
				{
					if(appData->options().printOptions.showAuspInTopLeftCorner)
						favSvgRenderer.render(painter, svgRect);
					if(appData->options().printOptions.showAuspInTopRightCorner)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()-svgRect.width(), 0));
						favSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInBottomRightCorner)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()-svgRect.width(), rectToDraw.height()-svgRect.height()));
						favSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInBottomLeftCorner)
					{
						svgRect.moveTopLeft(QPointF(0, rectToDraw.height()-svgRect.height()));
						favSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInCenter)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()/2-svgRect.width()/2, rectToDraw.height()/2-svgRect.height()/2));
						favSvgRenderer.render(painter, svgRect);
					}
				}
				else if(entityAuspiciousness == Strength_Alternative)
				{
					if(appData->options().printOptions.showAuspInTopLeftCorner)
						altSvgRenderer.render(painter, svgRect);
					if(appData->options().printOptions.showAuspInTopRightCorner)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()-svgRect.width(), 0));
						altSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInBottomRightCorner)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()-svgRect.width(), rectToDraw.height()-svgRect.height()));
						altSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInBottomLeftCorner)
					{
						svgRect.moveTopLeft(QPointF(0, rectToDraw.height()-svgRect.height()));
						altSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInCenter)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()/2 - svgRect.width()/2, rectToDraw.height()/2-svgRect.height()/2));
						altSvgRenderer.render(painter, svgRect);
					}

				}
				else if(entityAuspiciousness == Strength_Neutral)
				{
					if(appData->options().printOptions.showAuspInTopLeftCorner)
						neutralSvgRenderer.render(painter, svgRect);
					if(appData->options().printOptions.showAuspInTopRightCorner)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()-svgRect.width(), 0));
						neutralSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInBottomRightCorner)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()-svgRect.width(), rectToDraw.height()-svgRect.height()));
						neutralSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInBottomLeftCorner)
					{
						svgRect.moveTopLeft(QPointF(0, rectToDraw.height()-svgRect.height()));
						neutralSvgRenderer.render(painter, svgRect);
					}
					if(appData->options().printOptions.showAuspInCenter)
					{
						svgRect.moveTopLeft(QPointF(rectToDraw.width()/2-svgRect.width()/2, rectToDraw.height()/2-svgRect.height()/2));
						neutralSvgRenderer.render(painter, svgRect);
					}
				}

			}
			else
			{
				QColor fillColor(255,255,255);
				if(entityAuspiciousness == Strength_Unfavorable)
					fillColor = appData->options().colorOptions.avoidableColor;
				else if(entityAuspiciousness == Strength_Neutral)
					fillColor = appData->options().colorOptions.neutralColor;
				else if(entityAuspiciousness == Strength_Alternative)
					fillColor = appData->options().colorOptions.moderateColor;
				else if(entityAuspiciousness == Strength_Favorable)
					fillColor = appData->options().colorOptions.favorableColor;
				painter->setPen(fillColor);
				//painter->drawRect(rectToDraw.adjusted(.5,.5,-0.5,-0.5)); //Show border in Ausp color
				painter->setBrush(QBrush(fillColor,Qt::SolidPattern));

				if(appData->options().displayOptions.showAuspInTopLeftCorner)
					painter->drawEllipse(1,1,8,8);
				if(appData->options().displayOptions.showAuspInTopRightCorner)
					painter->drawEllipse(rectToDraw.width() - 8,1,8,8);
				if(appData->options().displayOptions.showAuspInBottomRightCorner)
					painter->drawEllipse(rectToDraw.width() - 8,rectToDraw.height() -8,8,8);
				if(appData->options().displayOptions.showAuspInBottomLeftCorner)
					painter->drawEllipse(1,rectToDraw.height() -8,8,8);
				if(appData->options().displayOptions.showAuspInCenter)
					painter->drawEllipse(rectToDraw.width()/2 - 4, rectToDraw.height()/2 - 4 ,8, 8);
			}

			//painter->drawEllipse(1,1,16,16);

			painter->restore();
		}
	}

	if(viewMode == ViewMode_Entity && scene() != NULL)
	{
        //QMatrix currentMatrix = matrix();
        QTransform currentTransform = transform(); // recommended class for handling 2D transformations (like translation, scaling, rotation, and shearing)
		QPointF newPos((scene()->width() - boundingRect().width()) / 2.0, (scene()->height() - boundingRect().height()) / 2.0);
		
		if(scene()->views().count() > 0)
		{
			if(pos() != newPos)
			{
				setPos(newPos);
				emit entityModeEntityPositionChanged(newPos, rect());
			}
		}
		if(isAllowEntityMode == true)
		{
			QPen pPen(QBrush(Qt::black, Qt::SolidPattern),2.0 / scaleValue);

            // // If the current layout uses Shakti Chakra mandala, do not render Ekasheeti Pada grid/compass in Entity mode.
            // if (appData->mainWindow->topLayout()->getVaastuMandalaType() == VaastuMandala_ShaktiChakra)
            //     return;

			painter->save();
			painter->setPen(pPen);

			double sidesLength[]={itemRect.width(), itemRect.height()};
			double diagonalsLength[]={0.0,0.0};
			double pixelPerInch = 0.0;
			pixelPerInch = Graphics::getPixelPerInch(Shape_Rectangle, SubShape_Regular, itemRect, sidesLength, diagonalsLength,0.0,0.0);

			Graphics::drawShape(Shape_Rectangle, SubShape_Regular, pixelPerInch, sidesLength, diagonalsLength, painter);
			QPolygonF shapePolygon;
			Graphics::getPolygon(Shape_Rectangle, SubShape_Regular, pixelPerInch, sidesLength, diagonalsLength,&shapePolygon);

			Graphics g;

			//double NorthAngle = appData->mainWindow->topLayout()->getNorthAngle();
			double northAngle = fmod(rotationDegree, 360.0);
			if(northAngle < 0)
				northAngle += 360;

			double plotNorthAngle = appData->mainWindow->topLayout()->getNorthAngle() < 0 ?360 + appData->mainWindow->topLayout()->getNorthAngle(): appData->mainWindow->topLayout()->getNorthAngle() ;
			northAngle = plotNorthAngle - northAngle;

			northAngle = fmod(northAngle, 360.0);
			if(northAngle < 0)
				northAngle += 360;

			if(viewWindowType == ViewWindowType_Preview)
				g.drawEkashitiGrid(northAngle, Shape_Rectangle, SubShape_Regular,shapePolygon, pixelPerInch, gridCells, gridCellColors, entityModeEntityScale, appData->mainWindow->topLayout()->getVaastuGridAreaConsideration(), appData->mainWindow->topLayout()->getDirectionTiltConsideration(), true, true, true, appData->mainWindow->topLayout()->getCalculationOptions().ignoreTiltUpto , painter);
			else
			{
				bool showGrid;
				bool showGridCellNo;
				if(isPrinting == false)
				{
					showGrid = appData->options().displayOptions.showEkashitipadGrid;
					showGridCellNo = false;
					if(appData->options().displayOptions.showEkashitipadGrid == ShowGrid_WithCellNumber)
						showGridCellNo = true;
				}
				else
				{
					showGrid = appData->options().printOptions.showEkashitipadGrid;
					showGridCellNo = false;
					if(appData->options().printOptions.showEkashitipadGrid == ShowGrid_WithCellNumber)
						showGridCellNo = true;
				}

                // Shakti Chakra in Entity mode:
                // If the current layout uses Shakti Chakra mandala, draw it instead of Ekasheeti grid/compass.
                if (appData->mainWindow->topLayout()->getVaastuMandalaType() == VaastuMandala_ShaktiChakra)
                {
                    // Entity mode is typically zoomed; compensate so Shakti Chakra text/ticks don't become oversized.
                    // Keep geometry fit by scaling the polygon into the compensated painter space.
                    QPolygonF shaktiChakraPolygonForEntityModeValue = shapePolygon;
                    if (scaleValue > 0.0 && std::isfinite(scaleValue) && !qFuzzyCompare(scaleValue, 1.0))
                    {
                        const QPointF chakraCenterPointValue = shaktiChakraPolygonForEntityModeValue.boundingRect().center();

                        // Scale painter around center by 1/scaleValue (reduces text size).
                        painter->translate(chakraCenterPointValue);
                        painter->scale(1.0 / scaleValue, 1.0 / scaleValue);
                        painter->translate(-chakraCenterPointValue);

                        // Scale polygon around center by scaleValue so outer circle still fits entity boundary.
                        for (QPointF &polygonPointValue : shaktiChakraPolygonForEntityModeValue)
                            polygonPointValue = chakraCenterPointValue + (polygonPointValue - chakraCenterPointValue) * scaleValue;
                    }
                    // ShaktiChakraGraphics expects the polygon in the current painter coordinate system.
                    // In EntityItem::paint(), painter is already in entity-local coordinates (0..width, 0..height),
                    // so pass the entity boundary polygon directly for correct fit/scaling.
                    ShaktiChakraGraphics::drawShaktiChakra(*painter,
                                                           shaktiChakraPolygonForEntityModeValue,
                                                           appData->mainWindow->topLayout());
                    painter->restore();

                    if(viewMode == ViewMode_Entity) //Correctness/symmetry (emit happens regardless of mandala)- Shakti Chakra doesn’t skip the signal(If not required for Shakti Chakra remove it)
                        emit entityModeEntityPositionChanged(pos(), rect());

                    return;
                }

				g.drawEkashitiGrid(northAngle, Shape_Rectangle, SubShape_Regular,shapePolygon, pixelPerInch, gridCells, gridCellColors, scaleValue, appData->mainWindow->topLayout()->getVaastuGridAreaConsideration(), appData->mainWindow->topLayout()->getDirectionTiltConsideration(),showGrid, showGridCellNo, true, appData->mainWindow->topLayout()->getCalculationOptions().ignoreTiltUpto, painter);
				///// Draw Direction Indicator //////////////////////////////////////////////////////////////////////////
				if((isPrinting == false && appData->options().displayOptions.showDirectionIndicator) ||
					(isPrinting == true && appData->options().printOptions.showDirectionIndicator))
					Graphics::drawDirectionsIndicatorImage(rect().center(), rect().width()/2, rect().height()/2, northAngle, false, painter);
			
				//// Draw Vaastu Purush
				if((isPrinting == false && appData->options().displayOptions.showVaastuPurush) ||
					(isPrinting == true && appData->options().printOptions.showVaastuPurush))
					Graphics::drawDirectionsIndicatorImage(rect().center(), rect().width()/2, rect().height()/2, northAngle, false, painter);

			}
			painter->restore();
		}
	
	}
// 	itemRect = rect();
	//painter->drawRect(itemRect.left(), itemRect.top(), itemRect.width(), itemRect.height());
	//QPen borderPen;
	//borderPen.setWidthF(1);
	//painter->setPen(borderPen);
///	painter->drawRect(itemRect.adjusted(.5,.5,-0.5,-0.5));
	//painter->drawRect(itemRect.x(), itemRect.y(), itemRect.width(), itemRect.height());


// 	painter->restore();
//	QGraphicsRectItem::paint(painter, option, widget);

	if(viewMode == ViewMode_Entity)
		emit entityModeEntityPositionChanged(pos(), rect());

}

void EntityItem::mouseMoveEvent(QGraphicsSceneMouseEvent * event) 
{
	if(isChangingNamePos == true)
	{
		QPointF curMousePos = event->pos();
		if(boundingRect().contains(curMousePos))
			entityNamePos = curMousePos;
		update();
	}
	else if(isSelected())// && (isResizing || isRotating))
	{
		ItemBase::mouseMoveEvent(event);
	}
}

void EntityItem::mousePressEvent(QGraphicsSceneMouseEvent * event)
{
	if(isChangingNamePos == false)
	{
        // If polygon exists, allow dragging any existing vertex (adjust after split).
        if ((event->button() == Qt::LeftButton) &&
            (flags() & QGraphicsItem::ItemIsSelectable) && isSelected() &&
            hasEntityPolygonPointsLocal() && entityPolygonPointsLocalValue.size() >= 3)
        {
            // Use same visual radius logic as paint() (keeps hit-test stable under zoom).
            double scaleValue = 1.0;
            if (scene() && scene()->views().count() > 0)
                scaleValue = appData->mainWindow->getScaleValue();
            else
                scaleValue = transform().m11();

            if (scaleValue <= 1.0)
                scaleValue = 1.0;

            const double entityPolygonVertexHandleRadiusValue = qMax(2.0, 3.5 / scaleValue);
            const int polygonVertexIndexValue =
                getEntityPolygonVertexIndexAtLocalPos(event->pos(), entityPolygonVertexHandleRadiusValue * 1.5);

            if (polygonVertexIndexValue >= 0)
            {
                draggedEntityPolygonPointIndexValue = polygonVertexIndexValue;
                isEntityEdgeSplitDragActiveValue = true;
                isResizing = true;                 // reuse ItemBase drag flow state
                itemCurrentState = State_Resizing; // keep behavior consistent

                updateEntityEdgeSplitDrag(event->scenePos());
                event->accept();
                QGraphicsItem::mousePressEvent(event);
                return;
            }
        }
		ItemBase::mousePressEvent(event);
	}
	else	//If name position is changing
	{
		lastEntityNamePos = entityNamePos;
		QPointF curMousePos = event->pos();
		if(boundingRect().contains(curMousePos))
			entityNamePos = curMousePos;
		update();
	}
	QGraphicsItem::mousePressEvent(event);
}

void EntityItem::mouseReleaseEvent(QGraphicsSceneMouseEvent * event)
{
	//endPos = event->pos();
	isResizing = false;
	isRotating = false;
	resizeDirection = 0;

    // Finish polygon vertex drag (adjust after split).
    if (isEntityEdgeSplitDragActiveValue){
        endEntityEdgeSplitDrag();
    }
    emit itemGeometryChanged(); //whenever polygon is updated. That will ensure WorksheetScene::itemChanged() runs and stores polygon into layoutData->floors

	if(isChangingNamePos == true)
	{
		isChangingNamePos = false;
		entityNamePos = event->pos();
		update();
		if(viewMode == ViewMode_Plot && (viewWindowType == ViewWindowType_MainWindow  || viewWindowType == ViewWindowType_FullScreen))
		{
			((WorksheetScene*) scene())->moveEntityNamePos(this, NULL);
			//((WorksheetScene*) scene())->setEntityItemGeometry(getItemSeqNo(), pos(), rect().size(), zValue(), rotationDegree, entityNamePos);
		}
	}
/*
	else if(itemCurrentState == State_Moving)
		itemCurrentState = State_MoveCompleted;
	else if(itemCurrentState == State_Rotating)
		itemCurrentState = State_RotateCompleted;
	else if(itemCurrentState == State_Resizing)
		itemCurrentState = State_ResizeCompleted;
*/

/*
	if(itemCurrentState == State_MoveCompleted)
	{
		((WorksheetScene*) scene())->moveEntity(this, pos());
	}
	else if(itemCurrentState == State_ResizeCompleted)
	{
		((WorksheetScene*) scene())->resizeEntity(this, rect().size());
	}
	else if(itemCurrentState == State_RotateCompleted)
	{
		((WorksheetScene*) scene())->rotateEntity(this, rotationDegree);
	}

*/
//	itemCurrentState = State_Idle;
	QGraphicsItem::mouseReleaseEvent(event);
}

void EntityItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event)
{
	if(itemType > MiscItem_None)
		QGraphicsItem::mouseDoubleClickEvent(event);
	else
	{
#ifdef Feature_EntityMode
		if(viewMode == ViewMode_Plot)
		{
			if(appData->vaastuRules().entities.getData(getItemType()).getAllowEntityMode() == true)
				emit viewModeChanged(ViewMode_Entity);
		}
		else if(viewMode  == ViewMode_Entity)
		{
			emit viewModeChanged(ViewMode_Plot);
		}
#endif
	}
}


void EntityItem::onEntityNamePos()
{
	isChangingNamePos = true;
	setCursor(Qt::PointingHandCursor);
}

QVariant EntityItem::itemChange(GraphicsItemChange change, const QVariant & value)
{
	if(change == ItemPositionChange && parentItem()) 
	{
		return ItemBase::itemChange(change, value);
	}
	else if(change == ItemPositionHasChanged)
	{
/*
		if(viewMode == ViewMode_Plot && (viewWindowType == ViewWindowType_MainWindow  || viewWindowType == ViewWindowType_FullScreen))
		{
			((WorksheetScene*) scene())->setEntityItemGeometry(getItemSeqNo(), pos(), rect().size(), zValue(), rotationDegree, entityNamePos);
		}
*/

		if(viewWindowType == ViewWindowType_MainWindow  /*|| viewWindowType == ViewWindowType_FullScreen*/)
		{
			((WorksheetScene *)scene())->setEntityAuspiciousness(this);
			emit itemGeometryChanged();
		}
	}
	else if(change == QGraphicsItem::ItemVisibleChange)
		return QGraphicsItem::itemChange(change, value);

	return QGraphicsItem::itemChange(change, value);
}

//Prashant
void EntityItem::setGridCellColors(const int &objectId)
{
	byte *objectCellStrengths = (byte *)appData->vaastuRules().objects.getData(objectId).getCellsStrength();
	for(int i = 0 ; i < 81 ; i++)
	{
		gridCellColors.replace(i, appData->options().getStrengthColor(objectCellStrengths[i]));
	}
}

void EntityItem::setEntityAuspiciousness(const byte &_entityAuspiciousness)
{
	entityAuspiciousness = _entityAuspiciousness;
}

void EntityItem::resize(const QSizeF &newSize)
{
    const QSizeF oldSizeValue = rect().size();

    // Let ItemBase handle the actual rect resize logic.
    ItemBase::resize(newSize);

    // Scale polygon points (local coords) with the rectangle.
    if (hasEntityPolygonPointsLocal() && entityPolygonPointsLocalValue.size() >= 3)
    {
        const double oldWidthValue = oldSizeValue.width();
        const double oldHeightValue = oldSizeValue.height();

        const double newWidthValue = newSize.width();
        const double newHeightValue = newSize.height();

        // Avoid divide-by-zero; if old size invalid then drop polygon and fall back to rectangle.
        if (oldWidthValue <= 0.0 || oldHeightValue <= 0.0)
        {
            clearEntityPolygonPointsLocal();
            return;
        }

        const double scaleXValue = (newWidthValue / oldWidthValue);
        const double scaleYValue = (newHeightValue / oldHeightValue);

        QVector<QPointF> scaledEntityPolygonPointsLocalValue;
        scaledEntityPolygonPointsLocalValue.reserve(entityPolygonPointsLocalValue.size());

        for (int polygonPointIndexValue = 0; polygonPointIndexValue < entityPolygonPointsLocalValue.size(); ++polygonPointIndexValue)
        {
            const QPointF polygonPointValue = entityPolygonPointsLocalValue.at(polygonPointIndexValue);
            const QPointF scaledPolygonPointValue(polygonPointValue.x() * scaleXValue,
                                                  polygonPointValue.y() * scaleYValue);
            scaledEntityPolygonPointsLocalValue.append(scaledPolygonPointValue);
        }

        entityPolygonPointsLocalValue = scaledEntityPolygonPointsLocalValue;
    }
}
/*void EntityItem::resize(const QSizeF &newSize)
{
	ItemBase::resize(newSize);
	//The following line should be commented
	//((WorksheetScene *)scene())->setEntityItemGeometry(getItemSeqNo(), pos(), newSize, zValue(), getRotationAngle(), getEntityNamePos());
}*/

/*
void EntityItem::flipHorizontal()
{
	if(canRotate)
	{
		horizontalFlip = !horizontalFlip;
		QString orgStr = "<g transform=\"translate(0,0) scale(1,1)\">";
		if(svgRenderer.isValid())
		{
			QByteArray svgData = appData->objectImages.getFileData(appData->vaastuRules().entities.getData(itemType).getEntitySvgFileName());
			QRectF viewBoxRect = svgRenderer.viewBoxF();
            svgData.replace(orgStr, getFlipString(viewBoxRect).toLatin1());
			loadImage(svgData, rect().size());
		}
		update();
	}
}
*/

void EntityItem::flip()
{
	if(canFlip)
	{
//		verticalFlip = !verticalFlip;
        //QString orgStr = "<g transform=\"translate(0,0) scale(1,1)\">"; //cannot replace string to bArray
        QByteArray orgStr = "<g transform=\"translate(0,0) scale(1,1)\">";
		if(svgRenderer.isValid())
		{
			QByteArray svgData = appData->objectImages.getFileData(appData->vaastuRules().entities.getData(itemType).getEntitySvgFileName());
			QRectF viewBoxRect = svgRenderer.viewBoxF();
            svgData.replace(orgStr, getFlipString(viewBoxRect).toLatin1());
			loadImage(svgData, rect().size());
			//((WorksheetScene *)scene())->setEntityItemFlips(getItemSeqNo(), horizontalFlip, verticalFlip);
			update();
			emit itemFlipped(horizontalFlip, verticalFlip);
		}
	}
}

void EntityItem::drawVaastuPurush()
{
#if 0
	//calculate and set vaastu purush rect size
	QPointF vaastuPurushPos;
	QSizeF vaastuPurushSize;
	double vaastuPurushNorthAngle = 0;
	LayoutData *layoutData = ((WorksheetScene*) scene())->get

	Graphics g;
	g.calculateVaastuPurushPosAndSize(layoutData->getNorthAngle(), layoutData->getShape(), layoutData->getSubShape(),
		shapePolygon, layoutData->getVaastuGridAreaConsideration(), layoutData->getDirectionTiltConsideration(), false,
		vaastuPurushPos, vaastuPurushSize, vaastuPurushNorthAngle);

	LogDebug("VaastuPurush pos: " + posStr(vaastuPurushPos));
	LogDebug("VaastuPurush size: " + sizeStr(vaastuPurushSize));
	LogDebug("Angle: " + QString::number(layoutData->getNorthAngle()));

	vaastuPurush->resize(vaastuPurushSize);
	vaastuPurush->setPosition(vaastuPurushPos);
	vaastuPurush->setNorthAngle(vaastuPurushNorthAngle);
	vaastuPurush->updateVaastuPurush();
	vaastuPurush->directionTiltConsiderationChanged(layoutData->getDirectionTiltConsideration());
#endif
}
