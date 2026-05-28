#ifndef LAYOUTDATA_H
#define LAYOUTDATA_H

#include <QString>
#include <QPixmap>
#include "Global.h"
#include "EntityData.h"
#include "TextData.h"
#include "ItemDataList.h"
#include "Options.h"
#include "FloorLayout.h"
#include "FloorManager.h"
#include "BhoomiVicharData.h"
#include "ApplicationData.h"


// Which tab/mode was last used on the Shape page
enum ShapeMode {
    ShapeMode_Predefined = 0,
    ShapeMode_Custom     = 1,
    ShapeMode_AI         = 2
};
// NEW: Vaastu Mandala selection (Data Entry -> Vaastu Mandala page)
enum VaastuMandalaType {
    VaastuMandala_EkasheetiPada = 0,
    VaastuMandala_ShaktiChakra  = 1
};


class LayoutData
{
public:
	LayoutData();
	LayoutData(const LayoutData& data);
	LayoutData& operator=(const LayoutData& data);
    // NEW: Vaastu Mandala selection
    void setVaastuMandalaType(const VaastuMandalaType& t) { m_vaastuMandalaType = t; }
    VaastuMandalaType getVaastuMandalaType() const { return m_vaastuMandalaType; }

public:
	//ItemDataList<FloorLayout> floors;
	FloorManager floors;	//Data in pixels always
	FloorManager floorsDataInInch;	//Data in inches always

private:
	Category category;
	Shape shape;
	SubShape subShape;
	byte noOfSides;
	byte noOfDiagonals;
	double sidesLength[MaxSides];
	double diagonalsLength[MaxDiagonals];
	bool roads[MaxSides];
	double setbacks[MaxSides];
	double northAngle;
	
	QString propertyName;
	QString ownerName;
	QString address;
	QString notes;
	QString version;
	double creationDate;
	double lastModifiedDate;
	short int activeFloor;

	/* nextItemSeqNo: This will keep the seq no. to be assigned to next item added to this 
	 * layout. The item includes all entities, objects and text etc. Anything that we will
	 * keep in the layout;
	 */
	int nextItemSeqNo;	

	Options::CalculationOptions calcOptions;
	BhoomiVicharData bhoomiVicharData;
    QPixmap propertyImage;
    int    m_customUnit = 0;              // CS: 0=Feet,1=Meters,2=Yards,3=Inches (match CustomPolygonView::Unit)
    double m_customPixelsPerFoot = 10.0;  // CS: scale used on the canvas
    QVector<QPointF> m_customShapePoints;   // saved polygon points
    QVector<char>    m_customEdgeCurved;    // per-edge curve flag
    QVector<QPointF> m_customEdgeCtrl;      // per-edge control points

    QVector<QPointF> m_aiBoundaryPoints;
    QPointF          m_aiImgCenter;
    QPointF          m_aiCanvasCenter;
    double           m_aiImgToCanvasScale = 0.0;
    ShapeMode lastShapeMode;   // NEW: remember Shape tab

    // NEW (default Ekasheeti Pada)
    VaastuMandalaType m_vaastuMandalaType = VaastuMandala_EkasheetiPada;


public:
	void copyData(const LayoutData& data);
	bool isValidLayout() const;
    void setCustomShapePoints(const QVector<QPointF>& pts) { m_customShapePoints = pts; }
    const QVector<QPointF>& customShapePoints() const { return m_customShapePoints; }
    void clearCustomShapePoints() { m_customShapePoints.clear(); }

    void setCustomEdges(const QVector<char>& curved, const QVector<QPointF>& ctrls) {
        m_customEdgeCurved = curved; m_customEdgeCtrl = ctrls;
    }
    const QVector<char>& customEdgeCurved() const { return m_customEdgeCurved; }
    const QVector<QPointF>& customEdgeCtrls() const { return m_customEdgeCtrl; }
    void clearCustomEdges() { m_customEdgeCurved.clear(); m_customEdgeCtrl.clear(); }
    void setCustomEdgeCtrls(const QVector<QPointF>& ctrls) { m_customEdgeCtrl = ctrls; }
    void setCustomEdgeCurved(const QVector<int>& flags) {
        m_customEdgeCurved.resize(flags.size());
        for (int i = 0; i < flags.size(); ++i)
            m_customEdgeCurved[i] = static_cast<char>(flags[i] != 0);
    }

    // NEW – AI boundary polygon in IMAGE coordinates
    const QVector<QPointF>& aiBoundaryPoints() const { return m_aiBoundaryPoints; }
    void setAiBoundaryPoints(const QVector<QPointF>& pts) { m_aiBoundaryPoints = pts; }

    void clearAiBoundaryPoints() { m_aiBoundaryPoints.clear(); }

    // Optionally: if you later have curved edges / extra data for AI
    // const QVector<bool>& aiBoundaryCurved() const;
    // void setAiBoundaryCurved(const QVector<bool>&);

    void setAiImageTransform(const QPointF& imgCenter,
                             const QPointF& canvasCenter,
                             double scale)
    {
        m_aiImgCenter        = imgCenter;
        m_aiCanvasCenter     = canvasCenter;
        m_aiImgToCanvasScale = scale;
    }

    QPointF aiImgCenter() const        { return m_aiImgCenter; }
    QPointF aiCanvasCenter() const     { return m_aiCanvasCenter; }
    double  aiImgToCanvasScale() const { return m_aiImgToCanvasScale; }



public:
	void setCategory(const Category &_category);
	void setShape(const Shape &_shape);
	void setSubShape(const SubShape &_subShape);
	bool setSideLength(int side, double length);
	bool setDiagonalLength(int dia, double length);
	bool setRoad(int side, bool present);
	bool setSetback(int side, double size);
	void setMeasurementUnit(const int _unit);
	void setNorthAngle(double angle);
	void setPropertyName(QString _propertyName);
	void setOwnerName(QString _ownerName);
	void setAddress(QString _address);
	void setNotes(QString _notes);
	void setCreationDateTime(const double &dateTime);
	void setModifiedDateTime(const double &dateTime);
	void setVersion(const QString &_version);
	void setVaastuGridArea(const int &vaastuGridArea);
	void setDirectionTiltConsideration(const int &directionTiltConsideration);
	void setExtendOuterPadas(const bool &extend);
	void setIgnoreTiltUpto(const double &angle);
	void setCalculationOptions(const Options::CalculationOptions &calcOpt);
	void setActiveFloor(const short int &activeFloorNo);
	void setBhoomiVicharData(const BhoomiVicharData &bhoomiVicharData);
    void setPropertyImage(const QPixmap &img);
    void setPropertyImageEncoded(const QString &imgData);

	Category getCategory() const;
	Shape getShape() const;
	SubShape getSubShape() const;
	double getSideLength(int side) const;
	double* getSidesLength() const;
	double getDiagonalLength(int dia) const;
	double* getDiagonalsLength() const;
	bool getRoad(int side) const;
	double getSetback(int side) const;
	MeasurementUnit getMeasurementUnit() const;
	double getNorthAngle() const;
	QString getPropertyName()const;
	QString getOwnerName() const;
	QString getAddress() const;
	QString getNotes() const;
	byte getNoOfSides() const;
	byte getNoOfDiagonals() const;
	double getCreationDateTime() const;
	double getModifiedDateTime() const;
	QString getVersion() const;
	short int getActiveFloorNumber() const;
	short int getActiveFloorIndex();

	GridAreaConsideration getVaastuGridAreaConsideration() const;
	DirectionTiltConsideration getDirectionTiltConsideration() const;
	bool getExtendOutPadas() const;
	double getIgnoreTiltUpto() const;
	Options::CalculationOptions getCalculationOptions() const;
	BhoomiVicharData getBhoomiVicharData() const;
    QPixmap getPropertyImage() const;
    QString getPropertyImageEncoded() const;
	
	int getNextItemSequenceNo();	//This is not a const method because it will increment nextSeqNo by 1

	EntityData getEntityByFloorIndex(const int &floorIndex, const int &entityNo, const bool &inPixel = false);
	TextData getTextByFloorIndex(const int &floorIndex, const int &textNo, const bool &inPixel = false);
	LineData getLineByFloorIndex(const int &floorIndex, const int &lineNo, const bool &inPixel = false);

	EntityData getEntityByFloorNo(const int &floorNo, const int &entityNo, const bool &inPixel = false);
	TextData getTextByFloorNo(const int &floorNo, const int &textNo, const bool &inPixel = false);
	LineData getLineByFloorNo(const int &floorNo, const int &lineNo, const bool &inPixel = false);

	EntityData getEntityOfActiveFloor(const int &entityNo, const bool &inPixel = false);
	TextData getTextOfActiveFloor(const int &textNo, const bool &inPixel = false);
	LineData getLineOfActiveFloor(const int &lineNo, const bool &inPixel = false);

	int getFloorIndex(const int &floorNo);
	int getActiveEntityIndex() const;
	int getActiveObjectIndex() const;
	
	void convertInchDataToPixel(const double &pixelPerInch);
	void convertPixelDataToInch(const double &pixelPerInch);
    // CS: Set/get/clear
    // void setCustomShapePoints(const QVector<QPointF>& pts) { m_customShapePoints = pts; }
    // const QVector<QPointF>& customShapePoints() const { return m_customShapePoints; }

    void setCustomUnit(int u) { m_customUnit = u; }
    int customUnit() const { return m_customUnit; }

    void setCustomPixelsPerFoot(double v) { m_customPixelsPerFoot = v; }
    double customPixelsPerFoot() const { return m_customPixelsPerFoot; }
    void setLastShapeMode(ShapeMode m) { lastShapeMode = m; }
    ShapeMode lastShapeModeValue() const { return lastShapeMode; }

    // Call when Shape page changes shape/mode and user presses Next
    void clearDimensionDataForShapeChange();

    // Call when Dimension page changes dimensions and user presses Next
    void clearDirectionDataForDimensionChange();

    // Remove any AI‑materialized rooms (inch entities) from all floors
    void clearAiRooms();

private:
	void resetNoOfSides();
};



inline void LayoutData::setCategory(const Category &_category)
{
	category = _category;
}

inline void LayoutData::setShape(const Shape &_shape)
{
	shape = _shape;
	resetNoOfSides();
}

inline void LayoutData::setSubShape(const SubShape &_subShape)
{
	subShape = _subShape;
	resetNoOfSides();
}

inline bool LayoutData::setSideLength(int side, double length)
{
	bool returnValue = false;
	if(side >=0 && side < MaxSides)
	{
		sidesLength[side] = length;
		returnValue = true;
	}
	return returnValue;
}

inline bool LayoutData::setDiagonalLength(int dia, double length)
{
	bool returnValue = false;
	if(dia >= 0 && dia < MaxDiagonals)
	{
		diagonalsLength[dia] = length;
		returnValue = true;
	}
	return returnValue;
}

inline bool LayoutData::setRoad(int side, bool present)
{
	bool returnValue = false;
	if(side >=0 && side < MaxSides)
	{
		roads[side] = present;
		returnValue = true;
	}
	return returnValue;
}

inline bool LayoutData::setSetback(int side, double size)
{
	bool returnValue = false;
	if(side >=0 && side < MaxSides)
	{
		setbacks[side] = size;
		returnValue = true;
	}
	return returnValue;
}

inline void LayoutData::setMeasurementUnit(const int _unit)
{
	calcOptions.unit = _unit;
}

inline void LayoutData::setNorthAngle(double angle)
{
	northAngle = angle
#ifdef Feature_SW_SECURITY
		- (appData->sec_sysID - appData->gaaf_sysID)
#endif
		;
}

inline void LayoutData::setPropertyName(QString _propertyName)
{
	propertyName = _propertyName;
}

inline void LayoutData::setOwnerName(QString _ownerName)
{
	ownerName = _ownerName;
}

inline void LayoutData::setAddress(QString _address)
{
	address = _address;
}

inline void LayoutData::setNotes(QString _notes)
{
	notes = _notes;
}

inline void LayoutData::setCreationDateTime(const double &dateTime)
{
	creationDate = dateTime;
}

inline void LayoutData::setModifiedDateTime(const double &dateTime)
{
	lastModifiedDate = dateTime;
}

inline void LayoutData::setVersion(const QString &_version)
{
	version = _version;
}

inline void LayoutData::setVaastuGridArea(const int &vaastuGridArea)
{
	calcOptions.gridAreaConsideration = vaastuGridArea;
}

inline void LayoutData::setDirectionTiltConsideration(const int &directionTiltConsideration)
{
	calcOptions.directionAndTiltConsideration = directionTiltConsideration;
}

inline void LayoutData::setExtendOuterPadas(const bool &extend)
{
	calcOptions.extendOuterPadas = extend;
}

inline void LayoutData::setIgnoreTiltUpto(const double &angle)
{
	calcOptions.ignoreTiltUpto = angle;
}

inline void LayoutData::setCalculationOptions(const Options::CalculationOptions &option)
{
	calcOptions = option;
}

inline void LayoutData::setBhoomiVicharData(const BhoomiVicharData &bhoomiVicharData)
{
	this->bhoomiVicharData = bhoomiVicharData;
}

inline void LayoutData::setPropertyImage(const QPixmap &img)
{
    this->propertyImage = img;
}

inline void LayoutData::setActiveFloor(const short int &activeFloorNo)
{
	this->activeFloor = activeFloorNo;
}

inline Options::CalculationOptions LayoutData::getCalculationOptions() const
{
	return calcOptions;
}

inline BhoomiVicharData LayoutData::getBhoomiVicharData() const
{
	return bhoomiVicharData;
}

inline QPixmap LayoutData::getPropertyImage() const
{
    return propertyImage;
}

inline Category LayoutData::getCategory() const
{
	return category;
}

inline Shape LayoutData::getShape() const
{
	return shape;
}

inline SubShape LayoutData::getSubShape() const
{
	return subShape;
}

inline double LayoutData::getSideLength(int side) const
{
	int secSuccess;	//For successful calculation it must be zero.

#ifdef Feature_SW_SECURITY
	secSuccess = KEYVALUE_A_11+KEYVALUE_B_7+KEYVALUE_C_12+
		KEYVALUE_D_1+KEYVALUE_E_0+KEYVALUE_F_14+
		KEYVALUE_G_min3+KEYVALUE_H_4-11-7-12-1-0-14-(-3)-4
	+ appData->sec_sysID - appData->gaaf_sysID;	//If security check is pass, then this should be zero.
#else
	secSuccess = 0;
#endif

	VV_ASSERT(secSuccess == 0);
	side += secSuccess;

	if(side >=0 && side < MaxSides)
		return secSuccess + sidesLength[side];

	return secSuccess;
}

inline double * LayoutData::getSidesLength() const
{
	int secSuccess;	//For successful calculation it must be zero.

#ifdef Feature_SW_SECURITY
	secSuccess = KEYVALUE_A_11+KEYVALUE_B_7+KEYVALUE_C_12+
		KEYVALUE_D_1+KEYVALUE_E_0+KEYVALUE_F_14+
		KEYVALUE_G_min3+KEYVALUE_H_4-11-7-12-1-0-14-(-3)-4
	+ appData->sumOfChksum2 - appData->sumOfChksum1;	//If security check is pass, then this should be zero.
#else
	secSuccess = 0;
#endif

	VV_ASSERT(secSuccess == 0);

	return (double*)(sidesLength /*+ secSuccess*/);
}

inline double LayoutData::getDiagonalLength(int dia) const
{
	int secSuccess;	//For successful calculation it must be zero.

#ifdef Feature_SW_SECURITY
	secSuccess = KEYVALUE_A_11+KEYVALUE_B_7+KEYVALUE_C_12+
		KEYVALUE_D_1+KEYVALUE_E_0+KEYVALUE_F_14+
		KEYVALUE_G_min3+KEYVALUE_H_4-11-7-12-1-0-14-(-3)-4
	+ appData->sec_sysID - appData->gaaf_sysID;	//If security check is pass, then this should be zero.
#else
	secSuccess = 0;
#endif

	VV_ASSERT(secSuccess == 0);

	dia += secSuccess;

	if(dia >=0 && dia < MaxDiagonals)
		return secSuccess + diagonalsLength[dia];

	return secSuccess;
}

inline double * LayoutData::getDiagonalsLength() const
{
	int secSuccess;	//For successful calculation it must be zero.

#ifdef Feature_SW_SECURITY
// 	LogDebug("appData->dayOfYearForSha1= " + QString::number(appData->dayOfYearForSha1));
// 	LogDebug("appData->currentDayOfYear= " + QString::number(appData->currentDayOfYear));
// 	LogDebug("appData->sumOfChksum2= " + QString::number(appData->sumOfChksum2));
// 	LogDebug("appData->sumOfChksum1= " + QString::number(appData->sumOfChksum1));

	secSuccess = appData->dayOfYearForSha1 - appData->currentDayOfYear
			+ appData->sumOfChksum2 - appData->sumOfChksum1;	//If security check is pass, then this should be zero.
#else
	secSuccess = 0;
#endif

	VV_ASSERT(secSuccess == 0);

	return (double*)(diagonalsLength /*+ secSuccess*/);
}

inline bool LayoutData::getRoad(int side) const
{
	if(side >=0 && side < MaxSides)
		return roads[side];

	return false;
}

inline double LayoutData::getSetback(int side) const
{
	if(side >=0 && side < MaxSides)
		return setbacks[side];

	return 0;
}

inline MeasurementUnit LayoutData::getMeasurementUnit() const
{
	return (MeasurementUnit)calcOptions.unit;
}

inline double LayoutData::getNorthAngle() const
{
	return fmod(northAngle 
#ifdef Feature_SW_SECURITY
		+ (appData->sumOfChksum2 - appData->sumOfChksum1)
#endif
		,360.0);
}

inline QString LayoutData::getPropertyName()const
{
	return propertyName;
}

inline QString LayoutData::getOwnerName() const
{
	return ownerName;
}

inline QString LayoutData::getAddress() const
{
	return address;
}

inline QString LayoutData::getNotes() const
{
	return notes;
}

inline byte LayoutData::getNoOfSides() const
{
	return noOfSides;
}

inline byte LayoutData::getNoOfDiagonals() const
{
	return noOfDiagonals;
}


inline double LayoutData::getCreationDateTime() const
{
	return creationDate;
}

inline double LayoutData::getModifiedDateTime() const
{
	return lastModifiedDate;
}

inline GridAreaConsideration LayoutData::getVaastuGridAreaConsideration() const
{
	return (GridAreaConsideration)calcOptions.gridAreaConsideration;
}

inline DirectionTiltConsideration LayoutData::getDirectionTiltConsideration() const
{
	return (DirectionTiltConsideration)calcOptions.directionAndTiltConsideration;
}

inline bool LayoutData::getExtendOutPadas() const
{
	return calcOptions.extendOuterPadas;
}

inline double LayoutData::getIgnoreTiltUpto() const
{
	return calcOptions.ignoreTiltUpto;
}



#endif
