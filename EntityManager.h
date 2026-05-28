#ifndef ENTITYMANAGER_H
#define ENTITYMANAGER_H

#include "EntityData.h"
#include "EntityItem.h"
#include "LayoutData.h"
#include <QPointF>
#include <QVector>

class WorksheetScene;

class EntityManager
{
public:
	EntityManager(LayoutData *_layout, WorksheetScene *_worksheetScene);
	~EntityManager();

	EntityItem * addEntity(const int &floorNo, const int &entityType, const QPointF &entityPos, const int &viewWindowType, const int &seqNo);
	EntityData deleteEntity(const int &entitySeqNo, const int &floorNo);

	QPointF moveEntity(EntityItem *entityItem);
	QPointF moveEntity(const int &floorNo, const int &entitySeqNo, const QPointF &newPos);
	QPointF moveEntity(const int &floorNo, const int &entitySeqNo, const double &dx, const double &dy);

	QSizeF resizeEntity(EntityItem *entityItem);
	QSizeF resizeEntity(const int &floorNo, const int &entitySeqNo, const QSizeF &newSize);

	double rotateEntity(EntityItem *entityItem);
	double rotateEntity(const int &floorNo, const int &entitySeqNo, const double &newAngle);

	bool flipEntityHorizontally(const int &floorNo, const int &entitySeqNo, const bool &newFlip);
	bool flipEntityVertically(const int &floorNo, const int &entitySeqNo, const bool &newFlip);

	double changeEntityZValue(const int &floorNo, const int &entitySeqNo, const double &newZValue);

	QPointF moveEntityNamePos(const int &floorNo, const int &entitySeqNo, const QPointF &newPos);

    // Multi-corner entity polygon (local coords, in pixels at runtime).
    void setEntityPolygonPointsLocal(const int &floorNo, const int &entitySeqNo, const QVector<QPointF> &entityPolygonPointsLocalValue);

	void setEntityItemGeometry(const int &floorNo, const int &seqNo, const QPointF &entPos, const QSizeF &entSize, const double &entZValue, const double &entRotationAngle, const QPointF &entNamePos);

	//TODO: the following method should update the LayoutData
	EntityItem * addEntityWithObjects(const EntityData &entData, const int &floorNo, const bool &showObjects, const bool &selectIt, const bool &isGroupCommand);
	EntityItem * addEntityInPlotMode(const EntityData &entData, const bool &showObjects, const bool &selectIt);

	void setEntityAuspiciousness(EntityItem *entityItem);

private:
	LayoutData *layoutData;
	WorksheetScene *worksheetScene;
	
};

#endif // ENTITYMANAGER_H
