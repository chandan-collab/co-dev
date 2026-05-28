#ifndef ENTITYDATA_H
#define ENTITYDATA_H

#include <QList>
#include "ObjectData.h"
#include "TextData.h"
#include "LineData.h"
#include "ItemDataList.h"
#include <QVector>

class EntityData
{
public:
	EntityData(void);
// 	EntityData(const unsigned short int &_sequenceNo, const unsigned short int &_entityType,
// 		const QPointF &_pos, const QSizeF &_size);
	EntityData(const EntityData &entity);
	EntityData& operator=(const EntityData& entity);

	ItemDataList<ObjectData> objects;
	ItemDataList<TextData> texts;
	ItemDataList<LineData> lines;

private:
	void copyData(const EntityData &entity);

public:
	bool setData(const unsigned short int &_sequenceNo, const unsigned short int &_entityType,
		const QPointF &_pos, const QSizeF &_size);
	void setSequenceNo(const unsigned short int &_sequenceNo);
	void setEntityType(const unsigned short int &_entityType);
	void setSize(const QSizeF &_size);
	void setPos(const QPointF &_pos);
	void setEntityNamePos(const QPointF &_pos);
	void setZValue(const double &_zValue);
	void setAngle(const double &_angle);

    // Multi-corner entity polygon (local coordinates inside entity rect). Empty => rectangle (backward compatible).
    void setEntityPolygonPointsLocal(const QVector<QPointF> &entityPolygonPointsLocalValue);
    QVector<QPointF> getEntityPolygonPointsLocal() const;
    bool hasEntityPolygonPointsLocal() const;
    void clearEntityPolygonPointsLocal();

	unsigned short int getSequenceNo() const;
	unsigned short int getEntityType() const;
	QSizeF getSize() const;
	QPointF getPos() const;
	QPointF getEntityNamePos() const;
	double getZValue() const;
	QString getEntityName() const;
	QString getEntityEnglishName() const;
	double getAngle() const;
	void log() const;	//Use for testing only

	byte getEntityAuspeciousness() const;
	void setEntityAuspeciousness(const byte &ausp);

	QRectF getGeometryAfterRotation() const;

	bool isHorizontalFlipped() const;
	void setHorizontalFlip(const bool &flipped);
	bool isVerticalFlipped() const;
	void setVerticalFlip(const bool &flipped);

private:
	unsigned short int sequenceNo;
	unsigned short int entityType;
	QSizeF size;
	QPointF pos;
	QPointF entityNamePos;
	byte auspeciousness;	//This is used only when setting layout for any floor for first time or floor is changed. It will not be updated regularly. So do not use this anywhere else.
	double angle;
	double zValue;

	bool horizontalFlip;
	bool verticalFlip;

    QVector<QPointF> entityPolygonPointsLocalValue;
};

#endif