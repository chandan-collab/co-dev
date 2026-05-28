#include "EntityAddCommand.h"
#include "EntityData.h"
#include "EntityManager.h"

EntityAddCommand::EntityAddCommand(EntityManager *_entityManager, const int &_floorNo, const int &_entityType, const QPointF &_entityPos, const int &_viewWindowType, QUndoCommand * parent)
	: UndoCommand("Add New Entity", parent)
{
	entityManager = _entityManager;
	floorNo = _floorNo;
	entityType = _entityType; 
	entityPos = _entityPos;
	viewWindowType = _viewWindowType;
	entitySeqNo = -1;
}

EntityAddCommand::~EntityAddCommand()
{

}

int EntityAddCommand::id() const
{
	return Command_AddEntity;
}


void EntityAddCommand::redo()
{
	switchFloorIfRequired();
	EntityItem* entityItem = entityManager->addEntity(floorNo, entityType, entityPos, viewWindowType, entitySeqNo);
	entitySeqNo = entityItem->getItemSeqNo();
	LogDebug(QString("FloorNo.: " ) + QString::number(floorNo) + QString("Entity Type: ") + QString::number(entityType) + " Entity Seq No.:" + QString::number(entitySeqNo) + " " + posStr(entityPos));
}

void EntityAddCommand::undo()
{
	switchFloorIfRequired();
	entityManager->deleteEntity(entitySeqNo, floorNo);
	LogDebug(QString("FloorNo.: " ) + QString::number(floorNo) + QString("Entity Type: ") + QString::number(entityType) + " Entity Seq No.:" + QString::number(entitySeqNo) + " " + posStr(entityPos));
}

