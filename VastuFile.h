#ifndef VASTUFILE_H
#define VASTUFILE_H

#include <QtXml>

//#include "Global.h"
#include "LayoutData.h"

#define XMLTagVastuData	"VastuData"
#define XMLTagVersion	"Version"
#define XMLTagInformation "Information"
#define XMLTagCategory "Category"
#define XMLTagPropertyName "PropertyName"
#define XMLTagOwnerName "Owner"
#define XMLTagAddress "Address"
#define XMLTagNotes "Notes"
#define XMLTagCreationDate "CreationDate"
#define XMLTagLastModifyDate "LastModifyDate"

#define XMLTagOptions "Options"
#define XMLTagVaastuGridArea "VaastuGridArea"
#define XMLTagDirectionTiltConsideration "DirectionTiltConsideration"
#define XMLTagExtendOuterPadas "ExtendOuterPadas"
#define XMLTagIgnoreTiltUpto "IgnoreTiltUpto"
#define XMLTagMeasurementUnit "MeasurementUnit"

#define XMLTagLayout "Layout"
#define XMLTagShape "Shape"
#define XMLTagSubShape "SubShape"
#define XMLTagSides "Sides"
#define XMLTagDiagonal "Diagonals"
#define XMLTagRoads "Roads"
#define XMLTagSetBacks "SetBacks"
//#define XMLTagUnit "Unit"
#define XMLTagNorthAngle "NorthAngle"
#define XMLTagVaastuMandalaType "VaastuMandalaType"

#define XMLTagFloors "Floors"
#define XMLTagFloor	"Floor"
/*
#define XMLTagBasements "Basements"
#define XMLTagBasement "Basement"
*/
#define XMLTagNumber "Number"
#define XMLTagFloorName "Name"
#define XMLTagFloorDescription "Description"
#define XMLTagZValue	"ZValue"


#define XMLTagEntities "Entities"
#define XMLTagEntity "Entity"
//#define XMLTagEntityId "EntityId"
#define XMLTagEntityType "EntityType"
#define XMLTagEntityDimension "EntityDimension"
#define XMLTagEntityDimensionX "X"
#define XMLTagEntityDimensionY "Y"
#define XMLTagEntityDimensionWidth "Width"
#define XMLTagEntityDimensionHeight "Height"
#define XMLTagEntityNamePos "EntityNamePos"
#define XMLTagEntityNameX "X"
#define XMLTagEntityNameY "Y"
#define XMLTagEntityRotationAngle	"EntityAngle"
#define XMLTagEntityHorizontalFlip	"EntityHorizontalFlip"
#define XMLTagEntityVerticalFlip	"EntityVerticalFlip"

// --- Multi-corner entity polygon tags (optional; backward compatible) ---
#define XMLTagEntityPolygon        "EntityPolygon"
#define XMLTagEntityPolygonPoint   "Point"
#define XMLTagEntityPolygonPointX  "X"
#define XMLTagEntityPolygonPointY  "Y"
// --- end entity polygon tags ---

#define XMLTagObjects "Objects"
#define XMLTagObject "Object"
//#define XMLTagObjectId "ObjectId"
#define XMLTagObjectType "ObjectType"
#define XMLTagObjectFacing "ObjectFacing"
#define XMLTagObjectDimension "ObjectDimension"
#define XMLTagObjectDimensionX "X"
#define XMLTagObjectDimensionY "Y"
#define XMLTagObjectDimensionWidth "Width"
#define XMLTagObjectDimensionHeight "Height" 
#define XMLTagObjectRotationAngle	"ObjectAngle"
#define XMLTagObjectHorizontalFlip	"ObjectHorizontalFlip"
#define XMLTagObjectVerticalFlip	"ObjectVerticalFlip"

#define XMLTagEntityTexts "EntityTexts"
#define XMLTagTexts "Texts"
#define XMLTagText "Text"
#define XMLTagTextString "TextString"
#define XMLTagTextAngle "Angle"
#define XMLTagTextFontName "FontName"
#define XMLTagTextFontSize "FontSize"
#define XMLTagTextBold "Bold"
#define XMLTagTextItalic "Italic"
#define XMLTagTextUnderline "Underline"
#define XMLTagTextDimension "TextDimension"
#define XMLTagTextDimensionX "X"
#define XMLTagTextDimensionY "Y"
#define XMLTagTextDimensionWidth "Width"
#define XMLTagTextDimensionHeight "Height" 

#define XMLTagEntityLines "EntityLines"
#define XMLTagLines "Lines"
#define XMLTagLine "Line"
#define XMLTagLineAngle "Angle"
#define XMLTagLinePos "LinePos"
#define XMLTagLinePosX "X"
#define XMLTagLinePosY "Y"
#define XMLTagLinePoint1 "LinePoint1"
#define XMLTagLinePoint1X "P1X"
#define XMLTagLinePoint1Y "P1Y" 
#define XMLTagLinePoint2 "LinePoint2"
#define XMLTagLinePoint2X "P2X"
#define XMLTagLinePoint2Y "P2Y" 

#define XMLTagPropertyImage "PropertyImage"

// --- Custom shape XML tags (added) ---
#define XMLTagCustomShape            "CustomShape"
#define XMLTagCustomPoints           "Points"
#define XMLTagPoint                  "Point"
#define XMLTagPointX                 "X"
#define XMLTagPointY                 "Y"
#define XMLTagCustomPointsCSV        "PointsCSV"

#define XMLTagCustomEdgeCurved       "EdgeCurved"
#define XMLTagCustomEdgeCurvedFlag   "Flag"
#define XMLTagCustomEdgeCurvedCSV    "EdgeCurvedCSV"

#define XMLTagCustomEdgeCtrls        "EdgeCtrls"
#define XMLTagCustomEdgeCtrl         "Ctrl"
#define XMLTagCustomEdgeCtrlX        "CtrlX"
#define XMLTagCustomEdgeCtrlY        "CtrlY"

#define XMLTagCustomPixelsPerFoot    "PixelsPerFoot"
#define XMLTagCustomUnit             "Unit"
// --- end custom shape tags ---

class VastuFile : public QDomDocument
{
public:
	VastuFile(LayoutData *_layoutData);
	
	void saveFile(const QString &filePath);
	int loadFile(const QString &filePath);

private:
	void addInformation(QDomElement &parent);
	void addOptions(QDomElement &rootElement);//Naren 04Sep2009
	void addLayout(QDomElement &parent);

	void addFloors(QDomElement &parent);
	void addFloor(QDomElement &parent,int floorIndex);
// 	void addBasements(QDomElement &parent);
// 	void addBasement(QDomElement &parent,int basementNo);

	void addEntities(QDomElement &parent, int floorIndex);
	void addEntity(QDomElement &parent, int floorIndex, int entityNo);
	void addEntityDimensionParameters(QDomElement &parent, int floorIndex, int entityNo); //
	void addEntityNamePos(QDomElement &parent, int floorIndex, int entityNo); //
	void addTexts(QDomElement &parent, int floorIndex);
	void addText(QDomElement &parent, int floorIndex, int textNo);
	void addTextDimensionParameters(QDomElement &parent, int floorIndex, int textNo); //
	
	void addLines(QDomElement &parent, int floorIndex);
	void addLine(QDomElement &parent, int floorIndex, int lineNo);
	void addLinePosAndPoints(QDomElement &parent, int floorIndex, int lineNo); //


	void addSides(QDomElement &parent);
	void addDiagonals(QDomElement &parent);
	void addRoads(QDomElement &parent);
	void addSetBacks(QDomElement &parent);
	void addObjects(QDomElement &parent, int floorIndex, int entityNo);
	void addObject(QDomElement &parent, int floorIndex,int entityNo, int objectNo);
	void addObjectDimensionParameters(QDomElement &parent, int floorIndex, int entityNo, int objectNo);	//
	void addTextsInEntity(QDomElement &parent, int floorIndex,int entityNo);
	void addTextInEntity(QDomElement &parent, int floorIndex,int entityNo, int textNo);
	void addTextDimensionParametersInEntity(QDomElement &parent, int floorIndex, int entityNo, int textNo);	//
	void addLinesInEntity(QDomElement &parent, int floorIndex,int entityNo);
	void addLineInEntity(QDomElement &parent, int floorIndex,int entityNo, int lineNo);
	void addLinePosAndPointsInEntity(QDomElement &parent, int floorIndex, int entityNo, int lineNo);	//


	QDomElement getNode(QDomElement& parent, QString childName);
	QString getChildText(QDomElement parent, QString tagName);

	void loadInformation(QDomElement &parent);
	void loadOptions(QDomElement &parent);
	void loadLayout(QDomElement &parent);
	void loadFloors(QDomElement &parent);
// 	void loadBasements(QDomElement &parent);
	void loadEntities(QDomElement &parent, int floorNo);
	void loadTexts(QDomElement &parent, int floorNo);
	void loadLines(QDomElement &parent, int floorNo);

    // Custom-shape saver/loader
    void addCustomShape(QDomElement &parentElement);
    void loadCustomShape(QDomElement &parentElement);

private:
	LayoutData *layoutData;
};

#endif
