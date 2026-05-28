#include "EntityEditCommand.h"
#include "EntityManager.h"

EntityEditCommand::EntityEditCommand(EntityManager *_entityManager, const int &_floorNo, const EntityItem *_entityItem, const int &_commandId, QUndoCommand * parent)
	: UndoCommand("Update Entity", parent)
{
	entityManager = _entityManager;
	floorNo = _floorNo;
	entitySeqNo = _entityItem->getItemSeqNo();
	commandId = _commandId;
	
	if(commandId == Command_EditEntity)
	{
		oldPos = _entityItem->getPrevPos();
		oldSize = _entityItem->getPrevSize();
		oldAngle = _entityItem->getPrevRotationAngle();
		oldHorFlip = _entityItem->getPrevHorizontalFlip();
		oldVerFlip = _entityItem->getPrevVerticalFlip();
		oldZValue = _entityItem->getPrevZValue();
        oldEntityPolygonPointsLocalValue = _entityItem->getEntityPolygonPointsLocal();

		newPos = _entityItem->pos();
		newSize = _entityItem->rect().size();
		newAngle = _entityItem->getRotationAngle();
		newHorFlip = _entityItem->isHorizontalFlip();
		newVerFlip = _entityItem->isVerticalFlip();
		newZValue = _entityItem->zValue();
        newEntityPolygonPointsLocalValue = _entityItem->getEntityPolygonPointsLocal();
	}
	else if(commandId == Command_MoveEntityNamePos)
	{
		oldNamePos = _entityItem->getPrevEntityNamePos();
		newNamePos = _entityItem->getEntityNamePos();
	}
}

EntityEditCommand::~EntityEditCommand()
{

}

int EntityEditCommand::id() const
{
	return commandId;
}

void EntityEditCommand::redo()
{
	LogDebug(QString("FloorNo.: " ) + QString::number(floorNo) + QString("Entity Seq No.:") + QString::number(entitySeqNo) + " " + posStr(newPos) + " " + sizeStr(newSize));
	switchFloorIfRequired();
	if(commandId == Command_EditEntity)
	{
		if(newPos != oldPos)
			entityManager->moveEntity(floorNo, entitySeqNo, newPos);

		if(newSize != oldSize)
			entityManager->resizeEntity(floorNo, entitySeqNo, newSize);
		
		if(newAngle != oldAngle)
			entityManager->rotateEntity(floorNo, entitySeqNo, newAngle);

		if(newHorFlip != oldHorFlip)
			entityManager->flipEntityHorizontally(floorNo, entitySeqNo, newHorFlip);

		if(newVerFlip != oldVerFlip)
			entityManager->flipEntityVertically(floorNo, entitySeqNo, newVerFlip);

		if(newZValue != oldZValue)
			entityManager->changeEntityZValue(floorNo, entitySeqNo, newZValue);

        if (newEntityPolygonPointsLocalValue != oldEntityPolygonPointsLocalValue)
            entityManager->setEntityPolygonPointsLocal(floorNo, entitySeqNo, newEntityPolygonPointsLocalValue);
	}
	else if(commandId == Command_MoveEntityNamePos)
	{
		entityManager->moveEntityNamePos(floorNo, entitySeqNo, newNamePos);
	}
}

void EntityEditCommand::undo()
{
	LogDebug(QString("FloorNo.: " ) + QString::number(floorNo) + QString("Entity Seq No.:") + QString::number(entitySeqNo) + " " + posStr(newPos) + " " + sizeStr(newSize));
	switchFloorIfRequired();
	if(commandId == Command_EditEntity)
	{
		if(newPos != oldPos)
			entityManager->moveEntity(floorNo, entitySeqNo, oldPos);
	
		if(newSize != oldSize)
			entityManager->resizeEntity(floorNo, entitySeqNo, oldSize);
	
		if(newAngle != oldAngle)
			entityManager->rotateEntity(floorNo, entitySeqNo, oldAngle);

		if(newHorFlip != oldHorFlip)
			entityManager->flipEntityHorizontally(floorNo, entitySeqNo, oldHorFlip);

		if(newVerFlip != oldVerFlip)
			entityManager->flipEntityVertically(floorNo, entitySeqNo, oldVerFlip);

		if(newZValue != oldZValue)
			entityManager->changeEntityZValue(floorNo, entitySeqNo, oldZValue);

        if (newEntityPolygonPointsLocalValue != oldEntityPolygonPointsLocalValue)
            entityManager->setEntityPolygonPointsLocal(floorNo, entitySeqNo, oldEntityPolygonPointsLocalValue);
	}
	else 	if(commandId == Command_MoveEntityNamePos)
	{
		entityManager->moveEntityNamePos(floorNo, entitySeqNo, oldNamePos);
	}
}
