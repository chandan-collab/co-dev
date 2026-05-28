#ifndef ENTITYADDCOMMAND_H
#define ENTITYADDCOMMAND_H

#include <QPointF>
#include "UndoCommand.h"

class EntityManager;

class EntityAddCommand : public UndoCommand
{
public:
	EntityAddCommand(EntityManager *_entityManager, const int &_floorNo, const int &_entityType, const QPointF &_entityPos, const int &_viewWindowType, QUndoCommand * parent = 0);
	~EntityAddCommand();

	int id() const;
	void undo();
	void redo();

private:
	EntityManager *entityManager;
	int entityType;
	QPointF entityPos;
	int viewWindowType;
	int entitySeqNo;
};

#endif // ENTITYADDCOMMAND_H
