#include "EntityManager.h"
#include "WorksheetScene.h"
#include "Global.h"
#include "Spelling_vv.h"
#include "FormPosition.h"
#include "FormSize.h"
#include "FormInput.h"

EntityManager::EntityManager(LayoutData *_layout, WorksheetScene *_worksheetScene)
{
	layoutData = _layout;
	worksheetScene = _worksheetScene;
}

EntityManager::~EntityManager()
{

}

EntityItem * EntityManager::addEntity(const int &floorNo, const int &entityType, const QPointF &entityPos, const int &viewWindowType, const int &seqNo)
{
	EntityItem *entityItem = new EntityItem(viewWindowType, worksheetScene->getPlot());
	entityItem->setItemType(entityType);
	
	//currentItem = entityItem;
	EntityData entData;
	if(seqNo < 0)
		entData.setSequenceNo(layoutData->getNextItemSequenceNo());
	else
		entData.setSequenceNo(seqNo);

	entData.setEntityType(entityType);
	entData.setSize(entityItem->boundingRect().size());
	entData.setPos(worksheetScene->mapToPlot(entityPos));
	entData.setZValue(entityItem->zValue());

	entityItem->setItemSeqNo(entData.getSequenceNo());
	layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.appendData(entData);
	entityItem->setPos(worksheetScene->mapToPlot(entityPos));

	QObject::connect(entityItem, SIGNAL(itemGeometryChanged()), worksheetScene, SLOT(itemChanged()));
	QObject::connect(entityItem, SIGNAL(viewModeChanged(int)), worksheetScene, SLOT(viewModeChanged(int)));
    QObject::connect(entityItem, SIGNAL(itemRotated(double)), worksheetScene, SIGNAL(entityRotated(double)));
    QObject::connect(entityItem, SIGNAL(itemFlipped(bool,bool)), worksheetScene, SIGNAL(entityFlipped(bool,bool)));

	worksheetScene->setCurrentItem(entityItem);
	setEntityAuspiciousness(entityItem);
	return entityItem;
}

EntityData EntityManager::deleteEntity(const int &entitySeqNo, const int &floorNo)
{
	EntityData entityData;
	EntityItem *entityItem = worksheetScene->getEntityItem(entitySeqNo);
	if(entityItem != NULL)
	{
		int sequenceNo = entityItem->getItemSeqNo();
		entityData = layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.getData(sequenceNo);
		if(entityData.getSequenceNo() == sequenceNo)
		{
			layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.deleteData(sequenceNo);
			worksheetScene->removeItem(entityItem);
			worksheetScene->resetCurrentItem();
			delete entityItem;
			entityItem = NULL;
		}
	}
	return entityData;
}

QPointF EntityManager::moveEntity(EntityItem *entityItem)
{
	QRectF itemGeometry = entityItem->rect();
	itemGeometry = entityItem->mapRectToParent(itemGeometry);
	QPointF entPos = entityItem->pos();
	QPointF posDiff = itemGeometry.topLeft() - entPos;

	QPointF posInInches = appData->mapPosToInch(itemGeometry.topLeft(), worksheetScene->getPlot()->getPixelPerInch());
	QPointF posInSelectedUnit = appData->mapPosFromInchToUnit(posInInches, layoutData->getMeasurementUnit());

	FormPosition formPos((QWidget*)appData->mainWindow);
	formPos.setPos(posInSelectedUnit, layoutData->getMeasurementUnit());
	if (formPos.exec() == QDialog::Accepted)
	{
		QPointF newPos = formPos.getPos();
		newPos = appData->mapPosFromUnitToInch(newPos, layoutData->getMeasurementUnit());
		newPos = appData->mapPosFromInch(newPos, worksheetScene->getPlot()->getPixelPerInch());
		entPos  = newPos - posDiff;
	}	

	//setEntityItemGeometry(entityItem->getItemSeqNo(), entPos, entityItem->rect().size() , entityItem->zValue(), entityItem->getRotationAngle(), entityItem->getEntityNamePos());

	return entPos;
}

QPointF EntityManager::moveEntity(const int &floorNo, const int &entitySeqNo, const QPointF &newPos)
{
	EntityItem *entityItem = worksheetScene->getEntityItem(entitySeqNo);
	if(entityItem != NULL)
	{
		setEntityItemGeometry(floorNo, entityItem->getItemSeqNo(), newPos, entityItem->rect().size() , entityItem->zValue(), entityItem->getRotationAngle(), entityItem->getEntityNamePos());
		entityItem->setPos(newPos);
	}
	return newPos;
}

QPointF EntityManager::moveEntity(const int &floorNo, const int &entitySeqNo, const double &dx, const double &dy)
{
	QPointF entPos;
	EntityItem *entityItem = worksheetScene->getEntityItem(entitySeqNo);
	if(entityItem != NULL)
	{
		entPos = entityItem->pos();
		entPos.setX(entPos.x() + dx);
		entPos.setY(entPos.y() + dy);

		setEntityItemGeometry(floorNo, entityItem->getItemSeqNo(), entPos, entityItem->rect().size() , entityItem->zValue(), entityItem->getRotationAngle(), entityItem->getEntityNamePos());
		entityItem->setPos(entPos);
	}
	return entPos;
}

QSizeF EntityManager::resizeEntity(EntityItem *entityItem)
{
	QRectF itemGeometry = entityItem->rect();
	QSizeF entSize = itemGeometry.size();

	QRectF rectInInches = appData->mapRectToInch(itemGeometry, worksheetScene->getPlot()->getPixelPerInch());
	QRectF rectInSelectedUnit = appData->mapRectFromInchToUnit(rectInInches, layoutData->getMeasurementUnit());

	FormSize formSize((QWidget*)appData->mainWindow);
	formSize.setSize(rectInSelectedUnit.width(), rectInSelectedUnit.height(), layoutData->getMeasurementUnit());
	
	//Calculate min and max range
	QRectF childrenRect = entityItem->childrenBoundingRect();
	QRectF childrenRectInInches = appData->mapRectToInch(childrenRect, worksheetScene->getPlot()->getPixelPerInch());
	QRectF childrenRectInSelectedUnit = appData->mapRectFromInchToUnit(childrenRectInInches, layoutData->getMeasurementUnit());

	QRectF plotRect = worksheetScene->getPlot()->boundingRect();
	QRectF plotRectInInches = appData->mapRectToInch(plotRect, worksheetScene->getPlot()->getPixelPerInch());
	QRectF plotRectInSelectedUnit = appData->mapRectFromInchToUnit(plotRectInInches, layoutData->getMeasurementUnit());

	formSize.setWidthRange(childrenRectInSelectedUnit.width(), plotRectInSelectedUnit.width());
	formSize.setLengthRange(childrenRectInSelectedUnit.height(), plotRectInSelectedUnit.height());
	//Done min/max range calculation
	
	if (formSize.exec() == QDialog::Accepted)
	{
		QRectF newRect(QPointF(0,0), formSize.getSize());
		newRect = appData->mapRectFromUnitToInch(newRect, layoutData->getMeasurementUnit());
		newRect = appData->mapRectFromInch(newRect, worksheetScene->getPlot()->getPixelPerInch());
		entSize  = newRect.size();
	}

// 	setEntityItemGeometry(entityItem->getItemSeqNo(), entityItem->pos(), entSize, entityItem->zValue(), entityItem->getRotationAngle(), entityItem->getEntityNamePos());
// 	entityItem->resize(entSize);
	
	return entSize;
}

QSizeF EntityManager::resizeEntity(const int &floorNo, const int &entitySeqNo, const QSizeF &newSize)
{
	EntityItem *entityItem = worksheetScene->getEntityItem(entitySeqNo);
	if(entityItem != NULL)
	{
		setEntityItemGeometry(floorNo, entityItem->getItemSeqNo(), entityItem->pos(), newSize , entityItem->zValue(), entityItem->getRotationAngle(), entityItem->getEntityNamePos());
		worksheetScene->setCurrentItem(entityItem);
		entityItem->resize(newSize);
	}
	return newSize;
}

double EntityManager::rotateEntity(EntityItem *entityItem)
{
	double newAngle = 0;
	bool isOk;
	newAngle = FormInput::getDouble((QWidget*)appData->mainWindow, "Rotate Entity", appData->spelling.getColonText(Spl_Angle), entityItem->getRotationAngle(), -359, 359, 1, &isOk);
	return newAngle;
}

double EntityManager::rotateEntity(const int &floorNo, const int &entitySeqNo, const double &newAngle)
{
	EntityItem *entityItem = worksheetScene->getEntityItem(entitySeqNo);
	if(entityItem != NULL)
	{
		setEntityItemGeometry(floorNo, entitySeqNo, entityItem->pos(), entityItem->rect().size() , entityItem->zValue(), newAngle, entityItem->getEntityNamePos());
		worksheetScene->setCurrentItem(entityItem);
		entityItem->setRotationAngle(newAngle, false);
	}
	return newAngle;
}

bool EntityManager::flipEntityHorizontally(const int &floorNo, const int &entitySeqNo, const bool &newFlip)
{
	EntityItem *entityItem = worksheetScene->getEntityItem(entitySeqNo);
	entityItem->flipHorizontal();
	EntityData entData = layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.getData(entitySeqNo);
	entData.setHorizontalFlip(newFlip);
	layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.updateData(entData);
	return newFlip;
}

bool EntityManager::flipEntityVertically(const int &floorNo, const int &entitySeqNo, const bool &newFlip)
{
	EntityItem *entityItem = worksheetScene->getEntityItem(entitySeqNo);
	entityItem->flipHorizontal();
	EntityData entData = layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.getData(entitySeqNo);
	entData.setVerticalFlip(newFlip);
	layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.updateData(entData);
	return newFlip;
}

double EntityManager::changeEntityZValue(const int &floorNo, const int &entitySeqNo, const double &newZValue)
{
	EntityItem *entityItem = worksheetScene->getEntityItem(entitySeqNo);
	entityItem->setZValue(newZValue);
	EntityData entData = layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.getData(entitySeqNo);
	entData.setZValue(newZValue);
	layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.updateData(entData);
	return newZValue;
}

QPointF EntityManager::moveEntityNamePos(const int &floorNo, const int &entitySeqNo, const QPointF &newPos)
{
	EntityItem *entityItem = worksheetScene->getEntityItem(entitySeqNo);
	if(entityItem != NULL)
	{
		setEntityItemGeometry(floorNo, entitySeqNo, entityItem->pos(), entityItem->rect().size() , entityItem->zValue(), entityItem->getRotationAngle(), newPos);
		entityItem->setEntityNamePos(newPos);
		entityItem->update();
	}
	return newPos;
}

void EntityManager::setEntityPolygonPointsLocal(const int &floorNo, const int &entitySeqNo, const QVector<QPointF> &entityPolygonPointsLocalValue)
{
    EntityData entityDataValue = layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.getData(entitySeqNo);
    if (entityDataValue.getSequenceNo() == entitySeqNo)
    {
        entityDataValue.setEntityPolygonPointsLocal(entityPolygonPointsLocalValue);
        layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.updateData(entityDataValue);
    }

    EntityItem *entityItemValue = worksheetScene->getEntityItem(entitySeqNo);
    if (entityItemValue)
    {
        entityItemValue->setEntityPolygonPointsLocal(entityPolygonPointsLocalValue);
        entityItemValue->update();
    }
}

EntityItem * EntityManager::addEntityWithObjects(const EntityData &entData, const int &floorNo, const bool &showObjects, const bool &selectIt, const bool &isGroupCommand)
{
	//TODO: This method should update the LayoutData - DONE
	if(isGroupCommand == false)
		worksheetScene->clearSelection();

	EntityItem *entityItem = addEntityInPlotMode(entData, showObjects, selectIt);
	setEntityAuspiciousness(entityItem);

	layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.appendData(entData);
	return entityItem;
}

EntityItem * EntityManager::addEntityInPlotMode(const EntityData &entData, const bool &showObjects, const bool &selectIt)
{
	EntityItem *entityItem = new EntityItem(ViewWindowType_MainWindow, worksheetScene->getPlot());
	entityItem->setItemType(entData.getEntityType());
	entityItem->setItemSeqNo(entData.getSequenceNo());
	entityItem->setIsPrinting(worksheetScene->getIsPrinting());

	entityItem->setRect(0,0, entData.getSize().width(), entData.getSize().height());

    // Apply optional multi-corner polygon (local coords). If empty => rectangle.
    if (entData.hasEntityPolygonPointsLocal())
        entityItem->setEntityPolygonPointsLocal(entData.getEntityPolygonPointsLocal());
    else
        entityItem->clearEntityPolygonPointsLocal();

	entityItem->setRotationAngle(entData.getAngle(), true);
	entityItem->setEntityNamePos(entData.getEntityNamePos());
	entityItem->setZValue(entData.getZValue());
	entityItem->setPos(entData.getPos());
	entityItem->flipItem(entData.isHorizontalFlipped(), entData.isVerticalFlipped());
	entityItem->setEntityAuspiciousness(entData.getEntityAuspeciousness());

	bool showObjectsInEntityMode = showObjects;
#ifdef Feature_AllowOnlyDoorsAndWindows
	showObjectsInEntityMode = false;
#endif

	//if(showObjectsInEntityMode == true)
	{
		int j=0;
		int objectsCount = entData.objects.count();
		for(j=0; j<objectsCount; j++)
		{
			ObjectData objData = entData.objects.at(j);
			if(showObjectsInEntityMode == false)
			{
				if(isDoorOrWindow(objData.getObjectType()) == false)
					continue;
			}

			ObjectItem *objectItem = new ObjectItem(entityItem, ViewMode_Plot, ViewWindowType_MainWindow);
			objectItem->setItemType(objData.getObjectType());
			objectItem->setItemSeqNo(objData.getSequenceNo());
			objectItem->setRect(QRectF(0,0,objData.getSize().width(), objData.getSize().height()));
			objectItem->setRotationAngle(objData.getAngle(), true);
			objectItem->setZValue(objData.getZValue());
			objectItem->setPos(objData.getPos());
			objectItem->flipItem(objData.isHorizontalFlipped(), objData.isVerticalFlipped());

			QObject::connect(objectItem, SIGNAL(itemGeometryChanged()), worksheetScene, SLOT(itemChanged()));
            QObject::connect(objectItem, SIGNAL(itemRotated(double)), worksheetScene, SIGNAL(objectRotated(double)));
            QObject::connect(objectItem, SIGNAL(itemFlipped(bool,bool)), worksheetScene, SIGNAL(objectFlipped(bool,bool)));
		}

		int textsCount = entData.texts.count();
		for(j=0; j<textsCount; j++)
		{
			TextData textData = entData.texts.at(j);
			TextItem *textItem = new TextItem(entityItem, ViewMode_Plot);
			textItem->setPlainText(textData.getText());
			QFont textFont(textData.getFontName(), textData.getFontSize());
			textFont.setBold(textData.getBold());
			textFont.setItalic(textData.getItalic());
			textFont.setUnderline(textData.getUnderline());
			textItem->setFont(textFont);
			textItem->setFontPointSize(textData.getFontSize());
			textItem->setItemSeqNo(textData.getSequenceNo());
			textItem->setZValue(textData.getZValue());
			textItem->setRotationAngle(textData.getAngle(), true);
			textItem->setPos(textData.getPos());

            QObject::connect(textItem, SIGNAL(lostFocus(TextItem*)), worksheetScene, SLOT(editorLostFocus(TextItem*)));
		}


		int linesCount = entData.lines.count();
		for(j=0; j<linesCount; j++)
		{
			LineData lineData = entData.lines.at(j);
			LineItem *lineItem = new LineItem(entityItem, ViewMode_Plot);
			lineItem->setItemSeqNo(lineData.getSequenceNo());
			lineItem->setLine(lineData.getLine());
			lineItem->setZValue(lineData.getZValue());
			lineItem->setPos(lineData.getPos());
			lineItem->setPos(lineData.getPos());
			QObject::connect(lineItem, SIGNAL(itemGeometryChanged()), worksheetScene, SLOT(itemChanged()));
		}
	}

	QObject::connect(entityItem, SIGNAL(itemGeometryChanged()), worksheetScene, SLOT(itemChanged()));
	QObject::connect(entityItem, SIGNAL(viewModeChanged(int)), worksheetScene, SLOT(viewModeChanged(int)));
    QObject::connect(entityItem, SIGNAL(itemRotated(double)), worksheetScene, SIGNAL(entityRotated(double)));
    QObject::connect(entityItem, SIGNAL(itemFlipped(bool,bool)), worksheetScene, SIGNAL(entityFlipped(bool,bool)));

	if(selectIt)
	{
		entityItem->setSelected(true);
	}

	return entityItem;
}


void EntityManager::setEntityItemGeometry(const int &floorNo, const int &seqNo, const QPointF &entPos, const QSizeF &entSize, const double &entZValue, const double &entRotationAngle, const QPointF &entNamePos)
{
	int secSuccess;	//For successful calculation it must be zero.

#ifdef Feature_SW_SECURITY
	secSuccess = appData->dayOfYearForSha1 - appData->currentDayOfYear;	//If security check is pass, then this should be zero.
	secSuccess += appData->sumOfChksum2 - appData->sumOfChksum1;	//If security check is pass, then this should be zero.
#else
	secSuccess = 0;
#endif

	VV_ASSERT(secSuccess == 0);

	EntityData entData = layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.getData(seqNo);

	int multiplyer = QTime::currentTime().msec() % 10 + 1;
	QPointF newSecurePos = QPointF((multiplyer * secSuccess ) + entPos.x() + secSuccess, (multiplyer * secSuccess ) + entPos.y() - secSuccess);
	QSizeF newSecureSize = QSizeF(secSuccess + entSize.width() + (secSuccess * multiplyer), secSuccess + entSize.height() + (secSuccess * multiplyer));

	int entId = entData.getEntityType();
	entId -= (int)(secSuccess * 7.937);

	if(entId <= 0 && secSuccess)
		entId = 67 - (multiplyer * 2);

	entData.setEntityType(entId);

	entData.setPos(newSecurePos);
	entData.setSize(newSecureSize);
	entData.setZValue((secSuccess * multiplyer) + entZValue - (secSuccess * 1000));
	entData.setAngle(entRotationAngle);
	entData.setEntityNamePos(entNamePos);
	layoutData->floors[layoutData->getFloorIndex(floorNo)].entities.updateData(entData);
}

void EntityManager::setEntityAuspiciousness(EntityItem *entityItem)
{
	QRectF itemRect = entityItem->boundingRect();
	itemRect.moveTopLeft(entityItem->pos());

	//////////Testing
	QString tipStr = posStr(entityItem->mapToParent(entityItem->rect().topLeft())) + ","; 
	tipStr += posStr(entityItem->mapToParent(entityItem->rect().topRight())) + ",";
	tipStr += posStr(entityItem->mapToParent(entityItem->rect().bottomRight())) + ",";
	tipStr += posStr(entityItem->mapToParent(entityItem->rect().bottomLeft()));
//////////////////////
	//QPolygonF entityPolygon(entityItem->getGeometryAfterRotation());
	QPolygonF entityPolygon = appData->getRotatedRect(QRectF(entityItem->pos(), entityItem->rect().size()), entityItem->getRotationAngle());

	byte entityAuspiciousness = appData->getEntityAuspiciousness(entityItem->getItemType(), entityPolygon, worksheetScene->getPlot()->getGridCells(), worksheetScene->getPlot()->polygon());
	entityItem->setEntityAuspiciousness(entityAuspiciousness);
}