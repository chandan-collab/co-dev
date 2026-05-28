#include "EntityData.h"
#include <qtransform.h>
#include "ApplicationData.h"
#include "VastuRules.h"

EntityData::EntityData(void)
{
	sequenceNo = 0;
	entityType = 0;
	pos.setX(0);
	pos.setY(0);
	//If entityNamePos default is changed then change the default vale of entityNamePos in EntityItem with same value;
	entityNamePos.setX(20);
	entityNamePos.setY(2);

	size.setHeight(0);
	size.setWidth(0);
	angle = 0;
	zValue = 0;

	horizontalFlip = false;
	verticalFlip = false;
}

/*
EntityData::EntityData(const unsigned short int &_sequenceNo, const unsigned short int &_entityType,
												 const QPointF &_pos, const QSizeF &_size)
{
	if(setData(_sequenceNo, _entityType, _pos, _size) == false)
	{
		sequenceNo = 0;
		entityType = 0;
		pos.setX(0);
		pos.setY(0);
		size.setHeight(0);
		size.setWidth(0);
	}
}*/


EntityData::EntityData(const EntityData &entity)
{
	copyData(entity);
}

EntityData& EntityData::operator=(const EntityData &entity)
{
	copyData(entity);
	return *this;
}

void EntityData::copyData(const EntityData &entity)
{
	sequenceNo = entity.sequenceNo;
	entityType = entity.entityType;
	pos.setX(entity.getPos().x());
	pos.setY(entity.getPos().y());
	entityNamePos.setX(entity.getEntityNamePos().x());
	entityNamePos.setY(entity.getEntityNamePos().y());
	size.setHeight(entity.getSize().height());
	size.setWidth(entity.getSize().width());	
	auspeciousness = entity.auspeciousness;
	angle = entity.angle;
	zValue = entity.zValue;
	objects = entity.objects;
	texts = entity.texts;
	lines = entity.lines;
	horizontalFlip = entity.horizontalFlip;
	verticalFlip = entity.verticalFlip;

    entityPolygonPointsLocalValue = entity.entityPolygonPointsLocalValue;
}

bool EntityData::setData(const unsigned short int &_sequenceNo, const unsigned short int &_entityType,
						 const QPointF &_pos, const QSizeF &_size)
{
	bool returnValue = false;

	if(_sequenceNo > 0)
	{
		sequenceNo = _sequenceNo;
		entityType = _entityType;
		pos = _pos;
		size = _size;
	
		returnValue = true;
	}
	return returnValue;
}

void EntityData::setSequenceNo(const unsigned short int &_sequenceNo)
{
	sequenceNo = _sequenceNo;
}

void EntityData::setEntityType(const unsigned short int &_entityType)
{
	entityType = _entityType;
}

void EntityData::setSize(const QSizeF &_size)
{
	size = _size;
}

void EntityData::setPos(const QPointF &_pos)
{
	pos = _pos;
}

void EntityData::setEntityNamePos(const QPointF &_pos)
{
	entityNamePos = _pos;
}

void EntityData::setAngle(const double &_angle)
{
	angle = _angle;
}

double EntityData::getAngle() const
{
	return angle;
}

unsigned short int EntityData::getSequenceNo() const
{
	return sequenceNo;
}

unsigned short int EntityData::getEntityType() const
{
	return entityType;
}

QSizeF EntityData::getSize() const
{
	return size;
}

QPointF EntityData::getPos() const
{
	return pos;
}

QPointF EntityData::getEntityNamePos() const
{
	return entityNamePos;
}

QString EntityData::getEntityName() const
{
	return appData->vaastuRules().entities.getData(entityType).getFullName();
}

QString EntityData::getEntityEnglishName() const
{
	return appData->vaastuRules().entities.getData(entityType).getEnglishName();
}


void EntityData::log() const
{
	QString logStr = QString("Entity type= ") + QString::number(entityType);
	logStr += QString(" SeqNo= ") + QString::number(sequenceNo);
	logStr += QString(" pos= ") + posStr(pos);
	logStr += QString(" NamePos= ") + posStr(entityNamePos);
	logStr += QString(" Size= ") + sizeStr(size);
	LogDebug(logStr);
}


byte EntityData::getEntityAuspeciousness() const
{
	return auspeciousness;
}

void EntityData::setEntityAuspeciousness(const byte &ausp)
{
	auspeciousness = ausp;
}


void EntityData::setZValue(const double &_zValue)
{
	zValue = _zValue;
}

double EntityData::getZValue() const
{
	return zValue;
}

QRectF EntityData::getGeometryAfterRotation() const
{
	QSizeF rotatedSize;
	QTransform rectTransform;
	QRectF currentRect(QPointF(0,0), size);
	QPointF centerPoint(size.width()/2, size.height()/2);

	rectTransform.translate(centerPoint.x(),centerPoint.y()).rotate(angle).translate(-centerPoint.x(), -centerPoint.y());
	QRectF rotatedRect = rectTransform.mapRect(currentRect);
	rotatedRect.moveTopLeft(QPointF(rotatedRect.topLeft().x() + pos.x(), rotatedRect.topLeft().y() + pos.y()));

	return QRectF(rotatedRect.topLeft(),rotatedRect.size());
}

bool EntityData::isHorizontalFlipped() const
{
	return horizontalFlip;
}

void EntityData::setHorizontalFlip(const bool &flipped)
{
	horizontalFlip = flipped;
}

bool EntityData::isVerticalFlipped() const
{
	return verticalFlip;
}

void EntityData::setVerticalFlip(const bool &flipped)
{
	verticalFlip = flipped;
}


void EntityData::setEntityPolygonPointsLocal(const QVector<QPointF> &entityPolygonPointsLocalValue)
{
    this->entityPolygonPointsLocalValue = entityPolygonPointsLocalValue;
}

QVector<QPointF> EntityData::getEntityPolygonPointsLocal() const
{
    return entityPolygonPointsLocalValue;
}

bool EntityData::hasEntityPolygonPointsLocal() const
{
    return !entityPolygonPointsLocalValue.isEmpty();
}

void EntityData::clearEntityPolygonPointsLocal()
{
    entityPolygonPointsLocalValue.clear();
}

/*
int EntityData::getNoOfObjects() const
{
	return objects.size();
}

void EntityData::addObject(const ObjectData &obj)
{
	objects.append(obj);
}

bool EntityData::updateObject(const ObjectData &obj)
{
	bool returnValue = false;
	ObjectData objData;
	int objectsCount = objects.size();
	for(int i=0; i<objectsCount; i++)
	{
		objData = objects.at(i);
		if(objData.getSequenceNo() == obj.getSequenceNo())
		{
			objects.replace(i,obj);
			returnValue = true;
			break;
		}
	}
	return returnValue;
}

bool EntityData::deleteObject(const unsigned short int &_sequenceNo)
{
	bool returnValue = false;
	ObjectData objData;
	int objectsCount = objects.size();
	for(int i=0; i<objectsCount; i++)
	{
		objData = objects.at(i);
		if(objData.getSequenceNo() == _sequenceNo)
		{
			objects.removeAt(i);
			returnValue = true;
			break;
		}
	}
	return returnValue;
}


bool EntityData::deleteObject(const ObjectData &obj)
{
	bool returnValue = false;
	ObjectData objData;
	int objectsCount = objects.size();
	for(int i=0; i<objectsCount; i++)
	{
		objData = objects.at(i);
		if(objData.getSequenceNo() == obj.getSequenceNo())
		{
			objects.removeAt(i);
			returnValue = true;
			break;
		}
	}
	return returnValue;
}


ObjectData EntityData::getObject(const unsigned short int &objectNo)
{
	if(objectNo < objects.count())
	{
		return objects.at(objectNo);
	}

	return ObjectData();
}
*/

/* Function: ObjectData getObjectBySequenceNo(const unsigned short int &_sequenceNo)
 * Note: Calling function must check the sequence No of the returned object
 *				to ensure that a valid object is returned. An object is valid if
 *				its sequence No is greater then 0 (>0).
 */
// ObjectData EntityData::getObjectBySequenceNo(const unsigned short int &_sequenceNo)
// {
// 	ObjectData objData;
// 	int objectsCount = objects.size();
// 	for(int i=0; i<objectsCount; i++)
// 	{
// 		objData = objects.at(i);
// 		if(objData.getSequenceNo() == _sequenceNo)
// 			break;
// 	}
// 	return objData;
// }