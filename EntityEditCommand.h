#ifndef ENTITYEDITCOMMAND_H
#define ENTITYEDITCOMMAND_H

#include "EntityItem.h"
#include "EntityData.h"
#include <QPointF>
#include <QSizeF>
#include "UndoCommand.h"
#include <QVector>

class EntityManager;

class EntityEditCommand : public UndoCommand
{
public:
	EntityEditCommand(EntityManager *_entityManager, const int &_floorNo, const EntityItem *_entityItem, const int &_commandId, QUndoCommand * parent = 0);
	~EntityEditCommand();

	int id() const;
	void undo();
	void redo();

private:
	EntityManager *entityManager;
	EntityData entityData;
	int entitySeqNo;

// 	QVariant newValue;
// 	QVariant oldValue;
	QPointF newPos;
	QSizeF newSize;
	double newAngle;
	QPointF newNamePos;
	bool newHorFlip;
	bool newVerFlip;
	double newZValue;

    QVector<QPointF> newEntityPolygonPointsLocalValue;

	QPointF oldPos;
	QSizeF oldSize;
	double oldAngle;
	QPointF oldNamePos;
	bool oldHorFlip;
	bool oldVerFlip;
	double oldZValue;

    QVector<QPointF> oldEntityPolygonPointsLocalValue;

	int commandId;
};

#endif // ENTITYEDITCOMMAND_H
