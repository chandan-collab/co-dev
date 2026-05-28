#include "LayoutData.h"
#include "ApplicationData.h"

#ifdef Feature_SW_SECURITY
#include "Security.h"
#endif

LayoutData::LayoutData()
{
	category = Category_Undefined;
	shape = Shape_Undefined;
	subShape = SubShape_Regular;
	for(int i=0; i<MaxSides; i++)
	{
		sidesLength[i] = 0;
		roads[i] = false;
		setbacks[i] = 0;
	}
	roads[0] = true;
	noOfSides = 0;
	noOfDiagonals = 0;
	//unit = Unit_Feet;	//Moved to calsoptions
	northAngle = 0;
	propertyName = "";
	ownerName = "";
	address = "";
	notes = "";

	calcOptions.directionAndTiltConsideration = appData->options().calculationOptions.directionAndTiltConsideration;
	calcOptions.gridAreaConsideration = appData->options().calculationOptions.gridAreaConsideration;
	calcOptions.extendOuterPadas = appData->options().calculationOptions.extendOuterPadas;
	calcOptions.unit = appData->options().calculationOptions.unit;
	calcOptions.ignoreTiltUpto = appData->options().calculationOptions.ignoreTiltUpto;

	version = ApplicationVersion;
	creationDate = 0.0;
	lastModifiedDate = 0.0;
	nextItemSeqNo = 1;

	FloorLayout firstFloor;
	firstFloor.setFloorNo(0);
	firstFloor.setFloorName("Ground Floor");
	floors.appendData(firstFloor);
	floorsDataInInch.appendData(firstFloor);
	activeFloor = 0;

    lastShapeMode = ShapeMode_Predefined;   // NEW: remember Shape tab

    // NEW: Vaastu mandala default
    m_vaastuMandalaType = VaastuMandala_EkasheetiPada;
}

LayoutData::LayoutData(const LayoutData& data)
{
	copyData(data);
}

LayoutData& LayoutData::operator=(const LayoutData& data)
{
	copyData(data);
	return *this;
}

void LayoutData::copyData(const LayoutData& data)
{
	category = data.category;
	shape = data.shape;
	subShape = data.subShape;
	noOfSides = data.noOfSides;
	noOfDiagonals = data.noOfDiagonals;
	
	for(int i=0 ;i<MaxSides; i++)
	{
		sidesLength[i] = data.sidesLength[i];
		roads[i] = data.roads[i];
		setbacks[i] = data.setbacks[i];
	}

	for(int i=0 ;i<MaxDiagonals; i++)
		diagonalsLength[i] = data.diagonalsLength[i];
	
	//unit = data.unit;
	northAngle = data.northAngle;

	propertyName = data.propertyName;
	ownerName = data.ownerName;
	address = data.address;
	notes = data.notes;

/*
	entities = data.entities;
	texts = data.texts;
*/
	floors = data.floors;
	floorsDataInInch = data.floorsDataInInch;
//	basements = data.basements;

	creationDate = data.creationDate;
	lastModifiedDate = data.lastModifiedDate;
	nextItemSeqNo = data.nextItemSeqNo;

	calcOptions = data.calcOptions;
	activeFloor = data.activeFloor;

    lastShapeMode = data.lastShapeMode;     // NEW
    // NEW
    m_vaastuMandalaType = data.m_vaastuMandalaType;

    propertyImage = data.propertyImage;


    // CS: Copy Custom shape fields
    m_customUnit = data.m_customUnit;
    m_customPixelsPerFoot = data.m_customPixelsPerFoot;
    m_customShapePoints = data.m_customShapePoints;
    m_customEdgeCurved = data.m_customEdgeCurved;
    m_customEdgeCtrl = data.m_customEdgeCtrl;
}

bool LayoutData::isValidLayout() const
{
	int floorsCount = floorsDataInInch.count();
	for(int i=0; i<floorsCount; i++)
	{
		FloorLayout floorLayout = floorsDataInInch.at(i);
		int entitiesCount = floorLayout.entities.count();
		for(int j=0; j<entitiesCount; j++)
		{
			EntityData entData = floorLayout.entities[j];
			if(isValidEntity(entData.getEntityType()) == false)
				return false;

			int objectsCount = entData.objects.count();
			for(int k=0; k<objectsCount; k++)
			{
				ObjectData objData = entData.objects[k];
				if(isValidObject(objData.getObjectType()) == false)
					return false;
			}
		}
	}
	return true;
}

QString LayoutData::getVersion() const
{
	return version;
}

short int LayoutData::getActiveFloorNumber() const
{
	return activeFloor;
}

short int LayoutData::getActiveFloorIndex()
{
	return getFloorIndex(activeFloor);
}

//This is not a const method because it will increment nextSeqNo by 1
int LayoutData::getNextItemSequenceNo()	
{
	return nextItemSeqNo++;
}

QString LayoutData::getPropertyImageEncoded() const
{
    QString resultStr;
    if(propertyImage.isNull())  //If no custome Image
        return resultStr;

    QByteArray ba;
    QBuffer buffer(&ba);
    buffer.open(QIODevice::WriteOnly | QIODevice::ReadOnly);
    propertyImage.save(&buffer, "PNG");

    resultStr += buffer.data().toBase64();
    return resultStr;
}

void LayoutData::setPropertyImageEncoded(const QString &imgData)
{
    if(imgData.isEmpty())
        return;

    propertyImage.loadFromData(QByteArray::fromBase64(imgData.toLatin1()), "PNG", Qt::ColorOnly);
}

/*

int LayoutData::getNoOfEntities() const
{
return entities.size();
}

void LayoutData::addEntity(const EntityData &entity)
{
entities.append(entity);
}

EntityData LayoutData::getEntity(const unsigned short int &entityNo) const
{
if(entityNo < entities.count())
{
return entities.at(entityNo);
}

return EntityData();
}

EntityData LayoutData::getEntityBySequenceNo(const unsigned short int &sequenceNo) const
{
EntityData entity;
int entitiesCount = entities.size();
for(int i=0; i<entitiesCount; i++)
{
if(entities.at(i).getSequenceNo() == sequenceNo)
{
entity = entities.at(i);
break;
}
}
return entity;
}

bool LayoutData::updateEntity(const EntityData &entity)
{
	bool returnValue = false;
	EntityData entityData;
	int entitiesCount = entities.size();
	for(int i=0; i<entitiesCount; i++)
	{
		entityData = entities.at(i);
		if(entityData.getSequenceNo() == entity.getSequenceNo())
		{
			entities.replace(i,entity);
			returnValue = true;
			break;
		}
	}
	return returnValue;
}

bool LayoutData::deleteEntity(const unsigned short int &sequenceNo)
{
	bool returnValue = false;
	EntityData entityData;
	int entitiesCount = entities.size();
	for(int i=0; i<entitiesCount; i++)
	{
		entityData = entities.at(i);
		if(entityData.getSequenceNo() == sequenceNo)
		{
			entities.removeAt(i);
			returnValue = true;
			break;
		}
	}
	return returnValue;
}

bool LayoutData::deleteEntity(const EntityData &entity)
{
	bool returnValue = false;
	EntityData entityData;
	int entitiesCount = entities.size();
	for(int i=0; i<entitiesCount; i++)
	{
		entityData = entities.at(i);
		if(entityData.getSequenceNo() == entity.getSequenceNo())
		{
			entities.removeAt(i);
			returnValue = true;
			break;
		}
	}
	return returnValue;
}
*/
void LayoutData::resetNoOfSides()
{
	switch(shape)
	{
	case Shape_Rectangle:
	case Shape_Square:
		{
			noOfDiagonals = 0;
			switch(subShape)
			{
			case SubShape_Regular:
				noOfSides = 4;
				break;
			case SubShape_TLR:
			case SubShape_TRR:
			case SubShape_RTR:
			case SubShape_RBR:
			case SubShape_BRR:
			case SubShape_BLR:
			case SubShape_LBR:
			case SubShape_LTR:
				noOfSides = 6;
				break;
			case SubShape_TLT:
			case SubShape_TRT:
			case SubShape_RTT:
			case SubShape_RBT:
			case SubShape_BRT:
			case SubShape_BLT:
			case SubShape_LBT:
			case SubShape_LTT:
				noOfSides = 4;
				break;
			}
		}
		break;
	case Shape_ParallelogramLeft:
	case Shape_ParallelogramRight:
	case Shape_RhombusLeft:
	case Shape_RhombusRight:
//	case Shape_IrregularQuadrilateral:
	case Shape_GoumukhiTrapezoid:
	case Shape_SimhmukhiTrapezoid:
		noOfSides = 4;
		noOfDiagonals = (((noOfSides - 3) * noOfSides) / 2);
	break;
	default:
		noOfSides = 0;
		noOfDiagonals = 0;
	}
}



EntityData LayoutData::getEntityByFloorIndex(const int &floorIndex, const int &entityNo, const bool &inPixel) 
{
	EntityData entityData;

	if(inPixel == true)
	{
		if(floorIndex >= 0 && floorIndex < floors.count())
			entityData = floors[floorIndex].entities[entityNo];
	}
	else
	{
		if(floorIndex >= 0 && floorIndex < floorsDataInInch.count())
			entityData = floorsDataInInch[floorIndex].entities[entityNo];
	}

	return entityData;
}


EntityData LayoutData::getEntityByFloorNo(const int &floorNo, const int &entityNo, const bool &inPixel) 
{
	EntityData entityData;

	if(inPixel == true)
	{
		for(int i=0; i < floors.count(); i++)
		{
			if(floors[i].getFloorNo() == floorNo)
			{
				entityData = floors[i].entities[entityNo];
				break;
			}
		}
	}
	else
	{
		for(int i=0; i < floorsDataInInch.count(); i++)
		{
			if(floorsDataInInch[i].getFloorNo() == floorNo)
			{
				entityData = floorsDataInInch[i].entities[entityNo];
				break;
			}
		}
	}

	return entityData;
}

EntityData LayoutData::getEntityOfActiveFloor(const int &entityNo, const bool &inPixel) 
{
	return getEntityByFloorNo(activeFloor, entityNo, inPixel);
}


TextData LayoutData::getTextByFloorIndex(const int &floorIndex, const int &textNo, const bool &inPixel) 
{
	TextData textData;

	if(inPixel == true)
	{
		if(floorIndex >= 0 && floorIndex < floors.count())
			textData = floors[floorIndex].texts[textNo];
	}
	else
	{
		if(floorIndex >= 0 && floorIndex < floorsDataInInch.count())
			textData = floorsDataInInch[floorIndex].texts[textNo];
	}

	return textData;
}

TextData LayoutData::getTextByFloorNo(const int &floorNo, const int &textNo, const bool &inPixel) 
{
	TextData textData;

	if(inPixel == true)
	{
		for(int i=0; i < floors.count(); i++)
		{
			if(floors[i].getFloorNo() == floorNo)
			{
				textData = floors[i].texts[textNo];
				break;
			}
		}
	}
	else
	{
		for(int i=0; i < floorsDataInInch.count(); i++)
		{
			if(floorsDataInInch[i].getFloorNo() == floorNo)
			{
				textData = floorsDataInInch[i].texts[textNo];
				break;
			}
		}
	}
	return textData;
}

TextData LayoutData::getTextOfActiveFloor(const int &textNo, const bool &inPixel) 
{
	return getTextByFloorNo(activeFloor, textNo, inPixel);
}


LineData LayoutData::getLineByFloorIndex(const int &floorIndex, const int &lineNo, const bool &inPixel) 
{
	LineData lineData;

	if(inPixel == true)
	{
		if(floorIndex >= 0 && floorIndex < floors.count())
			lineData = floors[floorIndex].lines[lineNo];
	}
	else
	{
		if(floorIndex >= 0 && floorIndex < floorsDataInInch.count())
			lineData = floorsDataInInch[floorIndex].lines[lineNo];
	}

	return lineData;
}

LineData LayoutData::getLineByFloorNo(const int &floorNo, const int &lineNo, const bool &inPixel) 
{
	LineData lineData;

	if(inPixel == true)
	{
		for(int i=0; i < floors.count(); i++)
		{
			if(floors[i].getFloorNo() == floorNo)
			{
				lineData = floors[i].lines[lineNo];
				break;
			}
		}
	}
	else
	{
		for(int i=0; i < floorsDataInInch.count(); i++)
		{
			if(floorsDataInInch[i].getFloorNo() == floorNo)
			{
				lineData = floorsDataInInch[i].lines[lineNo];
				break;
			}
		}
	}
	return lineData;
}

LineData LayoutData::getLineOfActiveFloor(const int &lineNo, const bool &inPixel) 
{
	return getLineByFloorNo(activeFloor, lineNo, inPixel);
}


int LayoutData::getFloorIndex(const int &floorNo)
{
	int pos = -1;
	for(int i=0; i < floorsDataInInch.count(); i++)
	//for(int i=0; i < floors.count(); i++)
	{
		if(floorsDataInInch[i].getFloorNo() == floorNo)
		//if(floors[i].getFloorNo() == floorNo)
		{
			pos = i;
			break;
		}
	}
	return pos;
}

int LayoutData::getActiveEntityIndex() const
{
	//TO BE IMPLEMENT
	return 0;
}

int LayoutData::getActiveObjectIndex() const
{
	//TO BE IMPLEMENT
	return 0;
}

//Call this function very carefully and only when we are loading data from file
void LayoutData::convertInchDataToPixel(const double &pixelPerInch)
{
	floors.clear();
	floors = floorsDataInInch;
	for(int floorIndex = 0; floorIndex < floors.count(); floorIndex++)
	{
		FloorLayout floorLayout = floors[floorIndex];
		int entitiesCount = floorLayout.entities.count();
		for(int i=0; i<entitiesCount; i++)
		{
			EntityData &entData = floorLayout.entities[i];
			entData.setPos(appData->mapPosFromInch(entData.getPos(), pixelPerInch));
			entData.setSize(appData->mapSizeFromInch(entData.getSize(), pixelPerInch));
			entData.setEntityNamePos(appData->mapPosFromInch(entData.getEntityNamePos(), pixelPerInch));

            // Convert optional multi-corner entity polygon points (local coords) from inches -> pixels.
            if (entData.hasEntityPolygonPointsLocal())
            {
                QVector<QPointF> entityPolygonPointsLocalValueInPixels;
                const QVector<QPointF> entityPolygonPointsLocalValueInInches = entData.getEntityPolygonPointsLocal();

                entityPolygonPointsLocalValueInPixels.reserve(entityPolygonPointsLocalValueInInches.size());
                for (int polygonPointIndexValue = 0; polygonPointIndexValue < entityPolygonPointsLocalValueInInches.size(); ++polygonPointIndexValue)
                {
                    const QPointF polygonPointValueInInches = entityPolygonPointsLocalValueInInches.at(polygonPointIndexValue);
                    const QPointF polygonPointValueInPixels = appData->mapPosFromInch(polygonPointValueInInches, pixelPerInch);
                    entityPolygonPointsLocalValueInPixels.append(polygonPointValueInPixels);
                }

                entData.setEntityPolygonPointsLocal(entityPolygonPointsLocalValueInPixels);
            }

			int objectsCount = entData.objects.count();
			int j=0;
			for(j=0; j<objectsCount; j++)
			{
				ObjectData &objData = entData.objects[j];
				objData.setPos(appData->mapPosFromInch(objData.getPos(),pixelPerInch));
				objData.setSize(appData->mapSizeFromInch(objData.getSize(),pixelPerInch));
				entData.objects.updateData(objData);
			}

			int textsCount = entData.texts.count();
			for(j=0; j<textsCount; j++)
			{
				TextData &txtData = entData.texts[j];
				txtData.setPos(appData->mapPosFromInch(txtData.getPos(),pixelPerInch));
				txtData.setSize(appData->mapSizeFromInch(txtData.getSize(),pixelPerInch));
				entData.texts.updateData(txtData);
			}

			int linesCount = entData.lines.count();
			for(j=0; j<linesCount; j++)
			{
				LineData &lineData = entData.lines[j];
				lineData.setPos(appData->mapPosFromInch(lineData.getPos(),pixelPerInch));
				QLineF lineInPix;
				lineInPix.setP1(appData->mapPosFromInch(lineData.getLine().p1(), pixelPerInch));
				lineInPix.setP2(appData->mapPosFromInch(lineData.getLine().p2(), pixelPerInch));
				lineData.setLine(lineInPix);
				entData.lines.updateData(lineData);
			}

			floorLayout.entities.updateData(entData);
		}


		int j=0;
		int textsCount = floorLayout.texts.count();
		for(j=0; j<textsCount; j++)
		{
			TextData &txtData = floorLayout.texts[j];
			txtData.setPos(appData->mapPosFromInch(txtData.getPos(),pixelPerInch));
			txtData.setSize(appData->mapSizeFromInch(txtData.getSize(),pixelPerInch));
			floorLayout.texts.updateData(txtData);
		}

		int linesCount = floorLayout.lines.count();
		for(j=0; j<linesCount; j++)
		{
			LineData &lineData = floorLayout.lines[j];
			lineData.setPos(appData->mapPosFromInch(lineData.getPos(),pixelPerInch));
			QLineF lineInPix;
			lineInPix.setP1(appData->mapPosFromInch(lineData.getLine().p1(), pixelPerInch));
			lineInPix.setP2(appData->mapPosFromInch(lineData.getLine().p2(), pixelPerInch));
			lineData.setLine(lineInPix);
			floorLayout.lines.updateData(lineData);
		}


		floors.updateData(floorLayout);
	}
}

//Call this function very carefully and only when we are writing data to file
void LayoutData::convertPixelDataToInch(const double &pixelPerInch)
{
	floorsDataInInch.clear();
	floorsDataInInch = floors;
	for(int floorIndex = 0; floorIndex < floorsDataInInch.count(); floorIndex++)
	{
		FloorLayout floorLayout = floorsDataInInch[floorIndex];
		int entitiesCount = floorLayout.entities.count();
		for(int i=0; i<entitiesCount; i++)
		{
			EntityData &entData = floorLayout.entities[i];
			entData.setPos(appData->mapPosToInch(entData.getPos(), pixelPerInch));
			entData.setSize(appData->mapSizeToInch(entData.getSize(), pixelPerInch));
			entData.setEntityNamePos(appData->mapPosToInch(entData.getEntityNamePos(), pixelPerInch));

            // Convert optional multi-corner entity polygon points (local coords) from pixels -> inches.
            if (entData.hasEntityPolygonPointsLocal())
            {
                QVector<QPointF> entityPolygonPointsLocalValueInInches;
                const QVector<QPointF> entityPolygonPointsLocalValueInPixels = entData.getEntityPolygonPointsLocal();

                entityPolygonPointsLocalValueInInches.reserve(entityPolygonPointsLocalValueInPixels.size());
                for (int polygonPointIndexValue = 0; polygonPointIndexValue < entityPolygonPointsLocalValueInPixels.size(); ++polygonPointIndexValue)
                {
                    const QPointF polygonPointValueInPixels = entityPolygonPointsLocalValueInPixels.at(polygonPointIndexValue);
                    const QPointF polygonPointValueInInches = appData->mapPosToInch(polygonPointValueInPixels, pixelPerInch);
                    entityPolygonPointsLocalValueInInches.append(polygonPointValueInInches);
                }

                entData.setEntityPolygonPointsLocal(entityPolygonPointsLocalValueInInches);
            }

			int j=0;
			int objectsCount = entData.objects.count();
			for(j=0; j<objectsCount; j++)
			{
				ObjectData &objData = entData.objects[j];
				objData.setPos(appData->mapPosToInch(objData.getPos(),pixelPerInch));
				objData.setSize(appData->mapSizeToInch(objData.getSize(),pixelPerInch));
				entData.objects.updateData(objData);
			}

			int textsCount = entData.texts.count();
			for(j=0; j<textsCount; j++)
			{
				TextData &txtData = entData.texts[j];
				txtData.setPos(appData->mapPosToInch(txtData.getPos(),pixelPerInch));
				txtData.setSize(appData->mapSizeToInch(txtData.getSize(),pixelPerInch));
				entData.texts.updateData(txtData);
			}

			int linesCount = entData.lines.count();
			for(j=0; j<linesCount; j++)
			{
				LineData &lineData = entData.lines[j];
				lineData.setPos(appData->mapPosToInch(lineData.getPos(), pixelPerInch));
				QLineF lineInInch;
				lineInInch.setP1(appData->mapPosToInch(lineData.getLine().p1(), pixelPerInch));
				lineInInch.setP2(appData->mapPosToInch(lineData.getLine().p2(), pixelPerInch));
				lineData.setLine(lineInInch);
				entData.lines.updateData(lineData);
			}

			floorLayout.entities.updateData(entData);
		}

		int textsCount = floorLayout.texts.count();;
		int j=0;
		for(j=0; j<textsCount; j++)
		{
			TextData &txtData = floorLayout.texts[j];
			txtData.setPos(appData->mapPosToInch(txtData.getPos(),pixelPerInch));
			txtData.setSize(appData->mapSizeToInch(txtData.getSize(),pixelPerInch));
			floorLayout.texts.updateData(txtData);
		}

		int linesCount = floorLayout.lines.count();
		for(j=0; j<linesCount; j++)
		{
			LineData &lineData = floorLayout.lines[j];
			lineData.setPos(appData->mapPosToInch(lineData.getPos(), pixelPerInch));
			QLineF lineInInch;
			lineInInch.setP1(appData->mapPosToInch(lineData.getLine().p1(), pixelPerInch));
			lineInInch.setP2(appData->mapPosToInch(lineData.getLine().p2(), pixelPerInch));
			lineData.setLine(lineInInch);
			floorLayout.lines.updateData(lineData);
		}

		floorsDataInInch.updateData(floorLayout);
	}
}


void LayoutData::clearDimensionDataForShapeChange()
{
    // 1) Clear all side/diagonal lengths
    for (int i = 0; i < MaxSides; ++i)
        setSideLength(i, 0.0);
    for (int i = 0; i < MaxDiagonals; ++i)
        setDiagonalLength(i, 0.0);

    // 2) Clear roads on sides (Dimension page)
    for (int i = 0; i < MaxSides; ++i)
        setRoad(i, 0);  // 0 = "No road" (or your default)

    // 3) Any Dimension-only flags can be reset here as well if you have them
    // e.g. custom offset, auto-scale flags, etc.
}

void LayoutData::clearDirectionDataForDimensionChange()
{
    // Direction / vastu-related state that depends on final dimensions

    // Example: clear plot rotation / north angle override
    // (Only if you store such info in LayoutData; adjust to your fields.)
    // setNorthAngle(0.0);
    // setEffectiveNorthAngle(0.0);

    // Clear any per-cell colors / direction analysis caches if they exist
    // e.g. gridCells, cell colors, marma points, etc. (These are normally
    // recomputed from shape + dimensions in Graphics/EkashitiGrid, so you
    // mostly need to ensure nothing stale is persisted.)

    // If you have any "recommended room positions" or "favourable zones"
    // cached in LayoutData, clear them here as well.
}

void LayoutData::clearAiRooms()
{
    for (int i = 0; i < floorsDataInInch.count(); ++i) {
        floorsDataInInch[i].entities.clear();
    }
}

// Text Data related methods
/*
void LayoutData::addText(const TextData &text)
{
	texts.append(text);
}

bool LayoutData::updateText(const TextData &text)
{
	bool returnValue = false;
	TextData textData;
	int textCount = texts.size();
	for(int i=0; i<textCount; i++)
	{
		textData = texts.at(i);
		if(textData.getSequenceNo() == text.getSequenceNo())
		{
			texts.replace(i,text);
			returnValue = true;
			break;
		}
	}
	return returnValue;
}

bool LayoutData::deleteText(const unsigned short int &sequenceNo)
{
	bool returnValue = false;
	TextData textData;
	int textCount = texts.size();
	for(int i=0; i<textCount; i++)
	{
		textData = texts.at(i);
		if(textData.getSequenceNo() == sequenceNo)
		{
			texts.removeAt(i);
			returnValue = true;
			break;
		}
	}
	return returnValue;
}

bool LayoutData::deleteText(const TextData &text)
{
	bool returnValue = false;
	TextData textData;
	int textCount = texts.size();
	for(int i=0; i<textCount; i++)
	{
		textData = texts.at(i);
		if(textData.getSequenceNo() == text.getSequenceNo())
		{
			texts.removeAt(i);
			returnValue = true;
			break;
		}
	}
	return returnValue;
}

TextData LayoutData::getText(const int &textNo) const
{
	if(textNo < texts.count())
	{
		return texts.at(textNo);
	}

	return TextData();
}

TextData LayoutData::getTextBySequenceNo(const unsigned short int &sequenceNo) const
{
	TextData textData;
	int textCount = texts.size();
	for(int i=0; i<textCount; i++)
	{
		if(texts.at(i).getSequenceNo() == sequenceNo)
		{
			textData = texts.at(i);
			break;
		}
	}
	return textData;
}

int LayoutData::getNoOfTexts() const
{
	return texts.size();
}
*/
