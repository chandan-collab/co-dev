#include "VastuFile.h"
#include "ApplicationData.h"
#include "Cipher.h"
#include <cmath>
#include <limits>

VastuFile::VastuFile(LayoutData *_layoutData)
{
	layoutData = _layoutData;
}

static double safeToDouble(const QString &s, double fallback = 0.0)
{
    bool ok = false;
    double v = s.toDouble(&ok);
    return (ok && std::isfinite(v)) ? v : fallback;
}

static QStringList splitTokens(const QString &s)
{
    QStringList parts;
    QString cur;
    for (int i = 0; i < s.size(); ++i) {
        QChar ch = s.at(i);
        if (ch.isSpace() || ch == ',' || ch == ';') {
            if (!cur.isEmpty()) {
                parts.append(cur);
                cur.clear();
            }
        } else {
            cur.append(ch);
        }
    }
    if (!cur.isEmpty()) parts.append(cur);
    return parts;
}

void VastuFile::saveFile(const QString &filePath)
{
	QDomElement tag,rootElement,parentElement;
	QDomText textNode;
	QString xml;
	rootElement = createElement(XMLTagVastuData);
	appendChild(rootElement);
	addInformation(rootElement);
	addOptions(rootElement);//Naren 04Sep2009
	addLayout(rootElement);
	/*
	addEntities(rootElement);
		addTexts(rootElement);*/
	addFloors(rootElement);
	//addBasements(rootElement);

	xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>";
/*
	QFile file(filePath);
	QTextStream stream(&file);
	stream<<xml<<"\n";
	if(file.open(QIODevice::WriteOnly | QIODevice::Text))
		save(stream, 2);
*/

	Cipher cipher;
    cipher.writeDecompressedDecryptedFileData(xml.toLatin1() + toByteArray(2), filePath);

}

void VastuFile::addInformation(QDomElement &rootElement)
{
	QDomElement infoElement = createElement(XMLTagInformation);
	rootElement.appendChild(infoElement);

	//Add application version to information section
	QDomElement child = createElement(XMLTagVersion);
	child.appendChild(createTextNode(ApplicationVersion));	//Always save the current application version irrespective of what was saved in existing .vas file in edit mode
	infoElement.appendChild(child);

	//Add Category to information section
	child = createElement(XMLTagCategory);
	child.appendChild(createTextNode(QString::number((int)layoutData->getCategory())));
	infoElement.appendChild(child);

	//Add Property Name to information section
	child = createElement(XMLTagPropertyName);
	child.appendChild(createTextNode(layoutData->getPropertyName()));
	infoElement.appendChild(child);

    //Add Property Image to information section
    child = createElement(XMLTagPropertyImage);
    child.appendChild(createTextNode(layoutData->getPropertyImageEncoded()));
    infoElement.appendChild(child);

    //Add Owner Name to information section
	child = createElement(XMLTagOwnerName);
	child.appendChild(createTextNode(layoutData->getOwnerName()));
	infoElement.appendChild(child);

	//Add Address to information section
	child = createElement(XMLTagAddress);
	child.appendChild(createTextNode(layoutData->getAddress()));
	infoElement.appendChild(child);

	//Add Notes to information section
	child = createElement(XMLTagNotes);
	child.appendChild(createTextNode(layoutData->getNotes()));
	infoElement.appendChild(child);

	//Add Creation date time to information section
	child = createElement(XMLTagCreationDate);
	if(layoutData->getCreationDateTime() == 0.0)
		layoutData->setCreationDateTime(appData->dateTimeToDouble(QDateTime::currentDateTime()));
	child.appendChild(createTextNode(QString::number(layoutData->getCreationDateTime(), 'g', 16)));
	infoElement.appendChild(child);

	//Add Last modified date time to information section
	child = createElement(XMLTagLastModifyDate);
	layoutData->setModifiedDateTime(appData->dateTimeToDouble(QDateTime::currentDateTime()));
	child.appendChild(createTextNode(QString::number(layoutData->getModifiedDateTime(), 'g', 16)));
	infoElement.appendChild(child);
}

//Naren 04Sep2009
void VastuFile::addOptions(QDomElement &rootElement)
{
	QDomElement infoElement = createElement(XMLTagOptions);
	rootElement.appendChild(infoElement);

	//Add Vaastu Grid Area to options section
	QDomElement child = createElement(XMLTagVaastuGridArea);
	child.appendChild(createTextNode(QString::number(layoutData->getVaastuGridAreaConsideration())));
	infoElement.appendChild(child);

	//Add Direction and Tilt Consideration to options section
	child = createElement(XMLTagDirectionTiltConsideration);
	child.appendChild(createTextNode(QString::number(layoutData->getDirectionTiltConsideration())));
	infoElement.appendChild(child);

	//Add Extend outer padas to options section
	child = createElement(XMLTagExtendOuterPadas);
	child.appendChild(createTextNode(QString::number(layoutData->getExtendOutPadas())));
	infoElement.appendChild(child);

	//Add Ignore Tilt upto to options section
	child = createElement(XMLTagIgnoreTiltUpto);
	child.appendChild(createTextNode(appData->number(layoutData->getIgnoreTiltUpto())));
	infoElement.appendChild(child);


	//Add Measurement Unit to Options section
	child = createElement(XMLTagMeasurementUnit);
	child.appendChild(createTextNode(QString::number(layoutData->getMeasurementUnit())));
	infoElement.appendChild(child);
}

void VastuFile::loadCustomShape(QDomElement &parent)
{
    // Find the CustomShape node inside the document (or change to getNode(parent,...) for local scope)
    QDomElement cs = elementsByTagName(XMLTagCustomShape).item(0).toElement();
    if (cs.isNull()) {
        // No custom-shape block present
        return;
    }

    // Parse optional ppf/unit
    double parsedPpf = std::numeric_limits<double>::quiet_NaN();
    {
        QString ppfStr = getChildText(cs, XMLTagCustomPixelsPerFoot);
        if (!ppfStr.isEmpty()) parsedPpf = safeToDouble(ppfStr, std::numeric_limits<double>::quiet_NaN());
    }
    int parsedUnit = getChildText(cs, XMLTagCustomUnit).toInt(); // optional

    QVector<QPointF> parsedPoints;
    QVector<int> parsedCurved;    // use int here to match setter expectations
    QVector<QPointF> parsedCtrls;

    // Points: <Points><Point><X>..</X><Y>..</Y></Point>...</Points>
    QDomElement ptsNode = getNode(cs, XMLTagCustomPoints);
    if (!ptsNode.isNull()) {
        QDomNodeList pts = ptsNode.childNodes();
        for (int i = 0; i < pts.count(); ++i) {
            QDomElement pEl = pts.item(i).toElement();
            if (pEl.isNull()) continue;

            double px = std::numeric_limits<double>::quiet_NaN();
            double py = std::numeric_limits<double>::quiet_NaN();

            // Try explicit X/Y children
            QString sx = getChildText(pEl, XMLTagPointX);
            QString sy = getChildText(pEl, XMLTagPointY);
            if (!sx.isEmpty() || !sy.isEmpty()) {
                px = safeToDouble(sx, std::numeric_limits<double>::quiet_NaN());
                py = safeToDouble(sy, std::numeric_limits<double>::quiet_NaN());
            } else {
                // fallback: try comma/space-separated text content "x,y" or "x y"
                QString t = pEl.text().trimmed();
                if (!t.isEmpty()) {
                    QStringList parts = splitTokens(t);
                    if (parts.size() >= 2) {
                        px = safeToDouble(parts.at(0), std::numeric_limits<double>::quiet_NaN());
                        py = safeToDouble(parts.at(1), std::numeric_limits<double>::quiet_NaN());
                    }
                }
            }

            if (std::isfinite(px) && std::isfinite(py)) {
                parsedPoints.append(QPointF(px, py));
            }
        }
    } else {
        // Alternate: CSV text under XMLTagCustomPointsCSV (optional)
        QString ptsText = getChildText(cs, XMLTagCustomPointsCSV);
        if (!ptsText.isEmpty()) {
            QStringList tokens = splitTokens(ptsText);
            for (int i = 0; i + 1 < tokens.size(); i += 2) {
                double px = safeToDouble(tokens.at(i), std::numeric_limits<double>::quiet_NaN());
                double py = safeToDouble(tokens.at(i+1), std::numeric_limits<double>::quiet_NaN());
                if (std::isfinite(px) && std::isfinite(py))
                    parsedPoints.append(QPointF(px, py));
            }
        }
    }

    // Edge curved flags: <EdgeCurved><Flag>0</Flag>...</EdgeCurved>
    QDomElement curvedNode = getNode(cs, XMLTagCustomEdgeCurved);
    if (!curvedNode.isNull()) {
        QDomNodeList flagNodes = curvedNode.childNodes();
        parsedCurved.resize(flagNodes.count());
        for (int k = 0; k < flagNodes.count(); ++k) {
            QString f = flagNodes.item(k).toElement().text().trimmed();
            parsedCurved[k] = (f.toInt() != 0) ? 1 : 0;
        }
    } else {
        // Optional CSV form
        QString flagsCsv = getChildText(cs, XMLTagCustomEdgeCurvedCSV);
        if (!flagsCsv.isEmpty()) {
            QStringList parts = splitTokens(flagsCsv);
            parsedCurved.resize(parts.size());
            for (int k = 0; k < parts.size(); ++k) parsedCurved[k] = (parts.at(k).toInt() != 0) ? 1 : 0;
        }
    }

    // Control points: <EdgeCtrls><Ctrl><CtrlX>..</CtrlX><CtrlY>..</CtrlY></Ctrl>...</EdgeCtrls>
    QDomElement ctrlsNode = getNode(cs, XMLTagCustomEdgeCtrls);
    if (!ctrlsNode.isNull()) {
        QDomNodeList ctrlNodes = ctrlsNode.childNodes();
        for (int k = 0; k < ctrlNodes.count(); ++k) {
            QDomElement cEl = ctrlNodes.item(k).toElement();
            if (cEl.isNull()) continue;
            double cx = std::numeric_limits<double>::quiet_NaN();
            double cy = std::numeric_limits<double>::quiet_NaN();
            QString sx = getChildText(cEl, XMLTagCustomEdgeCtrlX);
            QString sy = getChildText(cEl, XMLTagCustomEdgeCtrlY);
            if (!sx.isEmpty() || !sy.isEmpty()) {
                cx = safeToDouble(sx, std::numeric_limits<double>::quiet_NaN());
                cy = safeToDouble(sy, std::numeric_limits<double>::quiet_NaN());
            } else {
                QString t = cEl.text().trimmed();
                if (!t.isEmpty()) {
                    QStringList parts = splitTokens(t);
                    if (parts.size() >= 2) {
                        cx = safeToDouble(parts.at(0), std::numeric_limits<double>::quiet_NaN());
                        cy = safeToDouble(parts.at(1), std::numeric_limits<double>::quiet_NaN());
                    }
                }
            }
            if (std::isfinite(cx) && std::isfinite(cy)) parsedCtrls.append(QPointF(cx, cy));
        }
    }

    // If nothing parsed then do not overwrite existing layoutData fields
    if (parsedPoints.isEmpty() && parsedCurved.isEmpty() && parsedCtrls.isEmpty() && !std::isfinite(parsedPpf)) {
        qDebug() << "[VastuFile::loadCustomShape] no custom-shape data found";
        return;
    }

    // Install parsed data onto layoutData
    layoutData->setShape(Shape_Custom);
    if (!parsedPoints.isEmpty()) layoutData->setCustomShapePoints(parsedPoints);
    if (!parsedCurved.isEmpty()) layoutData->setCustomEdgeCurved(parsedCurved); // expects QVector<int>
    if (!parsedCtrls.isEmpty()) layoutData->setCustomEdgeCtrls(parsedCtrls);
    if (std::isfinite(parsedPpf) && parsedPpf > 0.0) layoutData->setCustomPixelsPerFoot(parsedPpf);
    // Optional: layoutData->setCustomUnit(parsedUnit);

    qDebug() << "[VastuFile::loadCustomShape] loaded custom shape pts=" << layoutData->customShapePoints().size()
             << "flags=" << layoutData->customEdgeCurved().size()
             << "ctrls=" << layoutData->customEdgeCtrls().size()
             << "ppf=" << layoutData->customPixelsPerFoot();
}

void VastuFile::addCustomShape(QDomElement &parentElement)
{
    QDomElement customEl = createElement(XMLTagCustomShape);
    parentElement.appendChild(customEl);

    QDomElement child;
    // PixelsPerFoot
    child = createElement(XMLTagCustomPixelsPerFoot);
    child.appendChild(createTextNode(QString::number(layoutData->customPixelsPerFoot())));
    customEl.appendChild(child);

    // Unit
    child = createElement(XMLTagCustomUnit);
    child.appendChild(createTextNode(QString::number(layoutData->customUnit())));
    customEl.appendChild(child);

    // Points
    QDomElement pointsEl = createElement(XMLTagCustomPoints);
    customEl.appendChild(pointsEl);
    const QVector<QPointF> pts = layoutData->customShapePoints();
    for (int i = 0; i < pts.size(); ++i) {
        QDomElement pEl = createElement(XMLTagPoint);
        QDomElement xEl = createElement(XMLTagPointX);
        xEl.appendChild(createTextNode(QString::number(pts.at(i).x(), 'g', 16)));
        pEl.appendChild(xEl);
        QDomElement yEl = createElement(XMLTagPointY);
        yEl.appendChild(createTextNode(QString::number(pts.at(i).y(), 'g', 16)));
        pEl.appendChild(yEl);
        pointsEl.appendChild(pEl);
    }

    // Curved flags
    const QVector<char> curved = layoutData->customEdgeCurved();
    if (!curved.isEmpty()) {
        QDomElement curvedEl = createElement(XMLTagCustomEdgeCurved);
        customEl.appendChild(curvedEl);
        for (int i = 0; i < curved.size(); ++i) {
            QDomElement fEl = createElement(XMLTagCustomEdgeCurvedFlag);
            fEl.appendChild(createTextNode(QString::number((int)curved.at(i))));
            curvedEl.appendChild(fEl);
        }
    }

    // Control points
    const QVector<QPointF> ctrls = layoutData->customEdgeCtrls();
    if (!ctrls.isEmpty()) {
        QDomElement ctrlsEl = createElement(XMLTagCustomEdgeCtrls);
        customEl.appendChild(ctrlsEl);
        for (int i = 0; i < ctrls.size(); ++i) {
            QDomElement cEl = createElement(XMLTagCustomEdgeCtrl);
            QDomElement cx = createElement(XMLTagCustomEdgeCtrlX);
            cx.appendChild(createTextNode(QString::number(ctrls.at(i).x(), 'g', 16)));
            cEl.appendChild(cx);
            QDomElement cy = createElement(XMLTagCustomEdgeCtrlY);
            cy.appendChild(createTextNode(QString::number(ctrls.at(i).y(), 'g', 16)));
            cEl.appendChild(cy);
            ctrlsEl.appendChild(cEl);
        }
    }

    /*qDebug() << "[VastuFile::addCustomShape] wrote custom shape pts=" << pts.size()
             << "curved=" << curved.size()
             << "ctrls=" << ctrls.size()
             << "ppf=" << layoutData->customPixelsPerFoot();*/
}

void VastuFile::addLayout(QDomElement &rootElement)
{
	QDomElement element = createElement(XMLTagLayout);
	rootElement.appendChild(element);

	//Add Shape to Layout section
	QDomElement child = createElement(XMLTagShape);
	child.appendChild(createTextNode(QString::number(layoutData->getShape())));
	element.appendChild(child);

	//Add Sub Shape to Layout section
	child = createElement(XMLTagSubShape);
	child.appendChild(createTextNode(QString::number(layoutData->getSubShape())));
	element.appendChild(child);

	//Add Sides to Layout section
	child = createElement(XMLTagSides);
	element.appendChild(child);
	addSides(child);

	//Add Diagonals to Layout section
	child = createElement(XMLTagDiagonal);
	element.appendChild(child);
	addDiagonals(child);

	//Add Roads to Layout section
	child = createElement(XMLTagRoads);
	element.appendChild(child);
	addRoads(child);
	
	//Add Setbacks to Layout section
	child = createElement(XMLTagSetBacks);
	element.appendChild(child);
	addSetBacks(child);

/*	//Moved to Options
	//Add Measurement Unit to Layout section
	child = createElement(XMLTagUnit);
	child.appendChild(createTextNode(QString::number((int)layoutData->getMeasurementUnit())));
	element.appendChild(child);
*/

	//Add North Angle to Layout section
	child = createElement(XMLTagNorthAngle);
	child.appendChild(createTextNode(QString::number(layoutData->getNorthAngle())));
	element.appendChild(child);

    // Save Vaastu Mandala selection (0=Ekasheeti Pada, 1=Shakti Chakra) so .vas reopens in same render mode.
    child = createElement(XMLTagVaastuMandalaType);
    child.appendChild(createTextNode(QString::number(static_cast<int>(layoutData->getVaastuMandalaType()))));
    element.appendChild(child);

    if (layoutData->getShape() == Shape_Custom) {
        addCustomShape(element);
    }
}

void VastuFile::addSides(QDomElement &parentElement)
{
	QString sideName;
	QDomElement child;
	int noOfSides = layoutData->getNoOfSides();
	for (int i=0; i<noOfSides; i++)
	{
		sideName = QString(QChar(65+i));	//Start from A
		child = createElement(sideName);
		child.appendChild(createTextNode(QString::number(layoutData->getSideLength(i))));
		parentElement.appendChild(child);
	}
}

void VastuFile::addDiagonals(QDomElement &parentElement)
{
	QString diagonalName;
	QDomElement child;
	int noOfDiagonals = layoutData->getNoOfDiagonals();
	for (int i=0; i<noOfDiagonals; i++)
	{
		diagonalName = QString(QChar(65+i));	//Start from A
		child = createElement(diagonalName);
		child.appendChild(createTextNode(QString::number(layoutData->getDiagonalLength(i))));
		parentElement.appendChild(child);
	}
}

void VastuFile::addRoads(QDomElement &parentElement)
{
	QString roadName;
	QDomElement child;
	int noOfRoads = layoutData->getNoOfSides();
	for (int i=0; i<noOfRoads; i++)
	{
		roadName = QString(QChar(65+i));	//Start from A
		child = createElement(roadName);
		child.appendChild(createTextNode(QString::number(layoutData->getRoad(i))));
		parentElement.appendChild(child);
	}
}

void VastuFile::addSetBacks(QDomElement &parentElement)
{
	QString setbackName;
	QDomElement child;
	int noOfSides = layoutData->getNoOfSides();
	for (int i=0; i<noOfSides; i++)
	{
		setbackName = QString(QChar(65+i));	//Start from A
		child = createElement(setbackName);
		child.appendChild(createTextNode(QString::number(layoutData->getSetback(i))));
		parentElement.appendChild(child);
	}
}




void VastuFile::addFloors(QDomElement &parentElement)
{
	QDomElement floorsElement = createElement(XMLTagFloors);
	parentElement.appendChild(floorsElement);
	int noOfFloors = layoutData->floorsDataInInch.count();
	for(int i = 0; i<noOfFloors; i++)
		addFloor(floorsElement, i);
}

void VastuFile::addFloor(QDomElement &parentElement,int floorIndex)
{
	QDomElement child, floorElement;
	floorElement = createElement(XMLTagFloor);
	parentElement.appendChild(floorElement);

	//Add Floor No.
	child = createElement(XMLTagNumber);
	child.appendChild(createTextNode(QString::number(layoutData->floorsDataInInch[floorIndex].getFloorNo())));
	floorElement.appendChild(child);

	//Add Floor Name
	child = createElement(XMLTagFloorName);
	child.appendChild(createTextNode(layoutData->floorsDataInInch[floorIndex].getFloorName()));
	floorElement.appendChild(child);

	//Add Floor Description
	child = createElement(XMLTagFloorDescription);
	child.appendChild(createTextNode(layoutData->floorsDataInInch[floorIndex].getFloorDescription()));
	floorElement.appendChild(child);

	//Add Entities of floor
	addEntities(floorElement, floorIndex);

	//Add Texts of floor
	addTexts(floorElement, floorIndex);

	//Add Lines of floor
	addLines(floorElement, floorIndex);
}

/*
void VastuFile::addBasements(QDomElement &parentElement)
{
	QDomElement basementsElement = createElement(XMLTagBasements);
	parentElement.appendChild(basementsElement);
	int noOfBasements = layoutData->basements.count();
	for(int i = 0; i<noOfBasements; i++)
		addBasement(basementsElement, i);
}

void VastuFile::addBasement(QDomElement &parentElement,int basementNo)
{
	QDomElement child, basementElement;
	basementElement = createElement(XMLTagFloor);
	parentElement.appendChild(basementElement);

	//Add Floor No.
	child = createElement(XMLTagNumber);
	child.appendChild(createTextNode(QString::number((basementNo + 1) * -1)));
	basementElement.appendChild(child);

	//Add Floor Name
	child = createElement(XMLTagFloorName);
	child.appendChild(createTextNode(layoutData->basements[basementNo].getFloorName()));
	basementElement.appendChild(child);

	//Add Floor Description
	child = createElement(XMLTagFloorDescription);
	child.appendChild(createTextNode(layoutData->basements[basementNo].getFloorDescription()));
	basementElement.appendChild(child);

	//Add Entities of basement
	addEntities(basementElement, (basementNo + 1) * -1);

	//Add Texts of basement
	addTexts(basementElement, (basementNo + 1) * -1);
}

*/


void VastuFile::addEntities(QDomElement &parentElement, int floorIndex)
{
	QDomElement entitiesElement = createElement(XMLTagEntities);
	parentElement.appendChild(entitiesElement);
	int noOfEntities = layoutData->floorsDataInInch[floorIndex].entities.count();;
/*
	if(floorNo >= 0)	//for floor no. 0, 1, 2, 3 .....
		noOfEntities = layoutData->floorsDataInInch[floorNo].entities.count();
	else	//For floor no. -1, -2, -3 .....
		noOfEntities = layoutData->basements[(floorNo * -1) - 1].entities.count();
*/

	for(int i = 0; i<noOfEntities; i++)
		addEntity(entitiesElement, floorIndex, i);
}

void VastuFile::addEntity(QDomElement &parentElement, int floorIndex, int entityNo)
{
	QDomElement child, entityElement;
	entityElement = createElement(XMLTagEntity);
	parentElement.appendChild(entityElement);

	//Add Entity Id of Entity
	//No need to add Entity Sequence No
	/*child=createElement(XMLTagEntityId);
	child.appendChild(createTextNode(QString::number(layoutData->getEntity(entityNo).getEntityId())));
	entityElement.appendChild(child); */


	//Add Entity Type of Entity
	child = createElement(XMLTagEntityType);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex, entityNo).getEntityType())));
	entityElement.appendChild(child);

	//Add rotation angle of the Entity
	child = createElement(XMLTagEntityRotationAngle);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).getAngle())));
	entityElement.appendChild(child);

	//Add ZValue of Entity
	child = createElement(XMLTagZValue);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex, entityNo).getZValue())));
	entityElement.appendChild(child);

	//Add Hor Flip of Entity
	child = createElement(XMLTagEntityHorizontalFlip);
	child.appendChild(createTextNode(QString::number((int)layoutData->getEntityByFloorIndex(floorIndex, entityNo).isHorizontalFlipped())));
	entityElement.appendChild(child);

	//Add Ver Flip of Entity
	child = createElement(XMLTagEntityVerticalFlip);
	child.appendChild(createTextNode(QString::number((int)layoutData->getEntityByFloorIndex(floorIndex, entityNo).isVerticalFlipped())));
	entityElement.appendChild(child);

	//Add Dimensions of Entity
	child = createElement(XMLTagEntityDimension);
	entityElement.appendChild(child);
	addEntityDimensionParameters(child, floorIndex, entityNo);

	//Add Entity Name Pos of Entity
	child = createElement(XMLTagEntityNamePos);
	entityElement.appendChild(child);
	addEntityNamePos(child, floorIndex, entityNo);

    // Save optional multi-corner entity polygon (local coordinates). Empty => rectangle.
    const QVector<QPointF> entityPolygonPointsLocalValue =
        layoutData->getEntityByFloorIndex(floorIndex, entityNo).getEntityPolygonPointsLocal();
    if (!entityPolygonPointsLocalValue.isEmpty())
    {
        QDomElement entityPolygonElementValue = createElement(XMLTagEntityPolygon);
        entityElement.appendChild(entityPolygonElementValue);

        for (int polygonPointIndexValue = 0; polygonPointIndexValue < entityPolygonPointsLocalValue.size(); ++polygonPointIndexValue)
        {
            const QPointF polygonPointValue = entityPolygonPointsLocalValue.at(polygonPointIndexValue);

            QDomElement polygonPointElementValue = createElement(XMLTagEntityPolygonPoint);

            QDomElement polygonPointXElementValue = createElement(XMLTagEntityPolygonPointX);
            polygonPointXElementValue.appendChild(createTextNode(QString::number(polygonPointValue.x(), 'g', 16)));
            polygonPointElementValue.appendChild(polygonPointXElementValue);

            QDomElement polygonPointYElementValue = createElement(XMLTagEntityPolygonPointY);
            polygonPointYElementValue.appendChild(createTextNode(QString::number(polygonPointValue.y(), 'g', 16)));
            polygonPointElementValue.appendChild(polygonPointYElementValue);

            entityPolygonElementValue.appendChild(polygonPointElementValue);
        }
    }

	//Add Objects of Entity
	addObjects(entityElement, floorIndex, entityNo);

	//Add Texts of Entity
	addTextsInEntity(entityElement, floorIndex, entityNo);

	//Add Lines of entity
	addLinesInEntity(entityElement, floorIndex, entityNo);
}

void VastuFile::addEntityDimensionParameters(QDomElement &parentElement, int floorIndex, int entityNo)
{
	//Add X value of entity Dimension
	QDomElement child = createElement(XMLTagEntityDimensionX);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).getPos().x()))));
	parentElement.appendChild(child);

	//Add Y value of entity Dimension
	child = createElement(XMLTagEntityDimensionY);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).getPos().y()))));
	parentElement.appendChild(child);

	//Add Width value of entity Dimension
	child = createElement(XMLTagEntityDimensionWidth);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).getSize().width()))));
	parentElement.appendChild(child);

	//Add Height value of entity Dimension
	child = createElement(XMLTagEntityDimensionHeight);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).getSize().height()))));
	parentElement.appendChild(child);
}

void VastuFile::addEntityNamePos(QDomElement &parentElement, int floorIndex, int entityNo)
{
	//Add X value of entity Name
	QDomElement child = createElement(XMLTagEntityNameX);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).getEntityNamePos().x()))));
	parentElement.appendChild(child);

	//Add Y value of entity Name
	child = createElement(XMLTagEntityNameY);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).getEntityNamePos().y()))));
	parentElement.appendChild(child);
}

void VastuFile::addObjects(QDomElement &parentElement, int floorIndex, int entityNo)
{
	QDomElement objectsElement = createElement(XMLTagObjects);
	parentElement.appendChild(objectsElement);
	
	int noOfObjects = layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects.count();
	for(int i=0; i<noOfObjects; i++)
		addObject(objectsElement, floorIndex, entityNo, i);
}

void VastuFile::addObject(QDomElement &parentElement, int floorIndex, int entityNo, int objectNo)
{
	QDomElement child, objectElement;
	objectElement = createElement(XMLTagObject);
	parentElement.appendChild(objectElement);

	//Add Id of the Object
	//No need to add Object Sequence no.
	/*child = createElement(XMLTagObjectId);
	child.appendChild(createTextNode(QString::number(layoutData->getEntity(entityNo).getObject(objectNo).getObjectId())));
	objectElement.appendChild(child);*/

	//Add Type of the Object
	child = createElement(XMLTagObjectType);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].getObjectType())));
	objectElement.appendChild(child);
	
	//Add Facing of the Object
	child = createElement(XMLTagObjectFacing);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].getFacing())));
	objectElement.appendChild(child);

	//Add rotation angle of the Object
	child = createElement(XMLTagObjectRotationAngle);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].getAngle())));
	objectElement.appendChild(child);

	//Add ZValue of the Object
	child = createElement(XMLTagZValue);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].getZValue())));
	objectElement.appendChild(child);

	//Add Hor Flip of the Object
	child = createElement(XMLTagObjectHorizontalFlip);
	child.appendChild(createTextNode(QString::number((int)layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].isHorizontalFlipped())));
	objectElement.appendChild(child);

	//Add Ver Flip of the Object
	child = createElement(XMLTagObjectVerticalFlip);
	child.appendChild(createTextNode(QString::number((int)layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].isVerticalFlipped())));
	objectElement.appendChild(child);

	//Add Dimension of the Object
	child = createElement(XMLTagObjectDimension);
	objectElement.appendChild(child);
	addObjectDimensionParameters(child, floorIndex, entityNo,objectNo);
}

void VastuFile::addObjectDimensionParameters(QDomElement &parentElement, int floorIndex, int entityNo, int objectNo)
{
	//Add X value of object Dimension
	QDomElement child = createElement(XMLTagObjectDimensionX);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].getPos().x())));
	parentElement.appendChild(child);

	//Add Y value of object Dimension
	child = createElement(XMLTagObjectDimensionY);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].getPos().y())));
	parentElement.appendChild(child);

	//Add width value of object Dimension
	child = createElement(XMLTagObjectDimensionWidth); 
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].getSize().width())));
	parentElement.appendChild(child);

	//Add Height value of object Dimension
	child = createElement(XMLTagObjectDimensionHeight);
	child.appendChild(createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).objects[objectNo].getSize().height())));
	parentElement.appendChild(child);
}

///Texts in Entity

void VastuFile::addTextsInEntity(QDomElement &parentElement, int floorIndex, int entityNo)
{
	QDomElement textsElement = createElement(XMLTagEntityTexts);
	parentElement.appendChild(textsElement);
	int noOfTexts = layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts.count();
	for(int i=0; i<noOfTexts; i++)
		addTextInEntity(textsElement, floorIndex, entityNo, i);
}

void VastuFile::addTextInEntity(QDomElement &parentElement, int floorIndex, int entityNo, int textNo)
{
	QDomElement child, textElement;
	textElement = createElement(XMLTagText);
	parentElement.appendChild(textElement);

	//Add Text of TextData
	child=createElement(XMLTagTextString);
	child.appendChild(createTextNode(layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getText()));
	textElement.appendChild(child);

	//Add FontName of TextData
	child=createElement(XMLTagTextFontName);
	child.appendChild(createTextNode(layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getFontName()));
	textElement.appendChild(child);

	//Add FontSize of TextData
	child=createElement(XMLTagTextFontSize);
	child.appendChild(createTextNode(appData->number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getFontSize())));
	textElement.appendChild(child);

	//Add Bold of TextData
	child=createElement(XMLTagTextBold);
	child.appendChild(createTextNode(QString::number((int)layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getBold())));
	textElement.appendChild(child);

	//Add Italic of TextData
	child=createElement(XMLTagTextItalic);
	child.appendChild(createTextNode(QString::number((int)layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getItalic())));
	textElement.appendChild(child);

	//Add underline of TextData
	child=createElement(XMLTagTextUnderline);
	child.appendChild(createTextNode(QString::number((int)layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getUnderline())));
	textElement.appendChild(child);


	//Add Text Angle
	child = createElement(XMLTagTextAngle);
	child.appendChild(createTextNode(appData->number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getAngle())));
	textElement.appendChild(child);

	//Add Dimensions of TextData
	child=createElement(XMLTagTextDimension);
	textElement.appendChild(child);
	addTextDimensionParametersInEntity(child, floorIndex, entityNo, textNo);
}

void VastuFile::addTextDimensionParametersInEntity(QDomElement &parentElement, int floorIndex, int entityNo, int textNo)
{
	//Add X value of entity Dimension
	QDomElement child = createElement(XMLTagTextDimensionX);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getPos().x()))));
	parentElement.appendChild(child);

	//Add Y value of entity Dimension
	child = createElement(XMLTagTextDimensionY);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getPos().y()))));
	parentElement.appendChild(child);

	//Add Width value of entity Dimension
	child = createElement(XMLTagTextDimensionWidth);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getSize().width()))));
	parentElement.appendChild(child);

	//Add Height value of entity Dimension
	child = createElement(XMLTagTextDimensionHeight);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).texts[textNo].getSize().height()))));
	parentElement.appendChild(child);
}

/// End texts in entity


///Lines in Entity

void VastuFile::addLinesInEntity(QDomElement &parentElement, int floorIndex, int entityNo)
{
	QDomElement linesElement = createElement(XMLTagEntityLines);
	parentElement.appendChild(linesElement);
	int noOfLines = layoutData->getEntityByFloorIndex(floorIndex,entityNo).lines.count();
	for(int i=0; i<noOfLines; i++)
		addLineInEntity(linesElement, floorIndex, entityNo, i);
}

void VastuFile::addLineInEntity(QDomElement &parentElement, int floorIndex, int entityNo, int lineNo)
{
	QDomElement child, lineElement;
	lineElement = createElement(XMLTagLine);
	parentElement.appendChild(lineElement);

	//Add Line Angle
	child = createElement(XMLTagLineAngle);
	child.appendChild(createTextNode(appData->number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).lines[lineNo].getAngle())));
	lineElement.appendChild(child);

	//Add Pos and Points of Line
	addLinePosAndPointsInEntity(lineElement, floorIndex, entityNo, lineNo);
// 	child=createElement(XMLTagTextDimension);
// 	lineElement.appendChild(child);
// 	addTextDimensionParametersInEntity(child, floorIndex, entityNo, textNo);
}

void VastuFile::addLinePosAndPointsInEntity(QDomElement &parentElement, int floorIndex, int entityNo, int lineNo)
{
	QDomElement child, subElement;
	
	//Add Line Pos
	subElement = createElement(XMLTagLinePos);
	parentElement.appendChild(subElement);

	//Add X value of Line Pos
	child = createElement(XMLTagLinePosX);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).lines[lineNo].getPos().x()))));
	subElement.appendChild(child);

	//Add Y value of Line pos
	child = createElement(XMLTagLinePosY);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).lines[lineNo].getPos().y()))));
	subElement.appendChild(child);

	//Add Point 1 of Line
	subElement = createElement(XMLTagLinePoint1);
	parentElement.appendChild(subElement);

	child = createElement(XMLTagLinePoint1X);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).lines[lineNo].getLine().p1().x()))));
	subElement.appendChild(child);

	child = createElement(XMLTagLinePoint1Y);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).lines[lineNo].getLine().p1().y()))));
	subElement.appendChild(child);

	//Add Point 2 of Line
	subElement = createElement(XMLTagLinePoint2);
	parentElement.appendChild(subElement);

	child = createElement(XMLTagLinePoint2X);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).lines[lineNo].getLine().p2().x()))));
	subElement.appendChild(child);

	child = createElement(XMLTagLinePoint2Y);
	child.appendChild((createTextNode(QString::number(layoutData->getEntityByFloorIndex(floorIndex,entityNo).lines[lineNo].getLine().p2().y()))));
	subElement.appendChild(child);
}

/// End lines in entity



// Add texts in Floor
void VastuFile::addTexts(QDomElement &parentElement, int floorIndex)
{
	QDomElement textsElement = createElement(XMLTagTexts);
	parentElement.appendChild(textsElement);

	int noOfTexts = layoutData->floorsDataInInch[floorIndex].texts.count();
/*
	if(floorNo >= 0)
		noOfTexts = layoutData->floorsDataInInch[floorNo].texts.count();
	else
		noOfTexts = layoutData->basements[(floorNo * -1) - 1].texts.count();
*/
	for(int i = 0; i<noOfTexts; i++)
		addText(textsElement, floorIndex, i);
}

void VastuFile::addText(QDomElement &parentElement, int floorIndex, int textNo)
{
	QDomElement child, textElement;
	textElement = createElement(XMLTagText);
	parentElement.appendChild(textElement);

	//Add Text of TextData
	child = createElement(XMLTagTextString);
	child.appendChild(createTextNode(layoutData->getTextByFloorIndex(floorIndex, textNo).getText()));
	textElement.appendChild(child);

	//Add FontName of TextData
	child = createElement(XMLTagTextFontName);
	child.appendChild(createTextNode(layoutData->getTextByFloorIndex(floorIndex, textNo).getFontName()));
	textElement.appendChild(child);

	//Add FontSize of TextData
	child = createElement(XMLTagTextFontSize);
	child.appendChild(createTextNode(QString::number(layoutData->getTextByFloorIndex(floorIndex, textNo).getFontSize(),'f',2)));
	textElement.appendChild(child);

	//Add Bold of TextData
	child=createElement(XMLTagTextBold);
	child.appendChild(createTextNode(QString::number((int)layoutData->getTextByFloorIndex(floorIndex, textNo).getBold())));
	textElement.appendChild(child);

	//Add Italic of TextData
	child=createElement(XMLTagTextItalic);
	child.appendChild(createTextNode(QString::number((int)layoutData->getTextByFloorIndex(floorIndex, textNo).getItalic())));
	textElement.appendChild(child);

	//Add underline of TextData
	child=createElement(XMLTagTextUnderline);
	child.appendChild(createTextNode(QString::number((int)layoutData->getTextByFloorIndex(floorIndex, textNo).getUnderline())));
	textElement.appendChild(child);


	//Add Text Angle
	child = createElement(XMLTagTextAngle);
	child.appendChild(createTextNode(appData->number(layoutData->getTextByFloorIndex(floorIndex, textNo).getAngle())));
	textElement.appendChild(child);


	//Add Dimensions of Text
	child=createElement(XMLTagTextDimension);
	textElement.appendChild(child);
	addTextDimensionParameters(child, floorIndex, textNo);
}

void VastuFile::addTextDimensionParameters(QDomElement &parentElement, int floorIndex, int textNo)
{
	//Add X value of entity Dimension
	QDomElement child = createElement(XMLTagTextDimensionX);
	child.appendChild((createTextNode(QString::number(layoutData->getTextByFloorIndex(floorIndex, textNo).getPos().x()))));
	parentElement.appendChild(child);

	//Add Y value of entity Dimension
	child = createElement(XMLTagTextDimensionY);
	child.appendChild((createTextNode(QString::number(layoutData->getTextByFloorIndex(floorIndex, textNo).getPos().y()))));
	parentElement.appendChild(child);

	//Add Width value of entity Dimension
	child = createElement(XMLTagTextDimensionWidth);
	child.appendChild((createTextNode(QString::number(layoutData->getTextByFloorIndex(floorIndex, textNo).getSize().width()))));
	parentElement.appendChild(child);

	//Add Height value of entity Dimension
	child = createElement(XMLTagTextDimensionHeight);
	child.appendChild((createTextNode(QString::number(layoutData->getTextByFloorIndex(floorIndex, textNo).getSize().height()))));
	parentElement.appendChild(child);
}
//End texts in floor


// Add Lines in Floor
void VastuFile::addLines(QDomElement &parentElement, int floorIndex)
{
	QDomElement linesElement = createElement(XMLTagLines);
	parentElement.appendChild(linesElement);

	int noOfLines = layoutData->floorsDataInInch[floorIndex].lines.count();
	for(int i = 0; i<noOfLines; i++)
		addLine(linesElement, floorIndex, i);
}

void VastuFile::addLine(QDomElement &parentElement, int floorIndex, int lineNo)
{
	QDomElement child, lineElement;
	lineElement = createElement(XMLTagLine);
	parentElement.appendChild(lineElement);

	//Add Line Angle
	child = createElement(XMLTagLineAngle);
	child.appendChild(createTextNode(appData->number(layoutData->getLineByFloorIndex(floorIndex, lineNo).getAngle())));
	lineElement.appendChild(child);


	//Add Pos and points of Line
	addLinePosAndPoints(lineElement, floorIndex, lineNo);
// 
// 	child=createElement(XMLTagLinePos);
// 	lineElement.appendChild(child);
// 	addTextDimensionParameters(child, floorIndex, textNo);
}

void VastuFile::addLinePosAndPoints(QDomElement &parentElement, int floorIndex, int lineNo)
{
	QDomElement child, subElement;
	
	//Add Line pos
	subElement = createElement(XMLTagLinePos);
	parentElement.appendChild(subElement);

	//Add X value of line Position
	child = createElement(XMLTagLinePosX);
	child.appendChild((createTextNode(QString::number(layoutData->getLineByFloorIndex(floorIndex, lineNo).getPos().x()))));
	subElement.appendChild(child);

	//Add Y value of line Position
	child = createElement(XMLTagLinePosY);
	child.appendChild((createTextNode(QString::number(layoutData->getLineByFloorIndex(floorIndex, lineNo).getPos().y()))));
	subElement.appendChild(child);

	//Add Point1 value of line
	subElement = createElement(XMLTagLinePoint1);
	parentElement.appendChild(subElement);
	
	child = createElement(XMLTagLinePoint1X);
	child.appendChild((createTextNode(QString::number(layoutData->getLineByFloorIndex(floorIndex, lineNo).getLine().p1().x()))));
	subElement.appendChild(child);

	child = createElement(XMLTagLinePoint1Y);
	child.appendChild((createTextNode(QString::number(layoutData->getLineByFloorIndex(floorIndex, lineNo).getLine().p1().y()))));
	subElement.appendChild(child);

	//Add Point2 value of line
	subElement = createElement(XMLTagLinePoint2);
	parentElement.appendChild(subElement);

	child = createElement(XMLTagLinePoint2X);
	child.appendChild((createTextNode(QString::number(layoutData->getLineByFloorIndex(floorIndex, lineNo).getLine().p2().x()))));
	subElement.appendChild(child);

	child = createElement(XMLTagLinePoint2Y);
	child.appendChild((createTextNode(QString::number(layoutData->getLineByFloorIndex(floorIndex, lineNo).getLine().p2().y()))));
	subElement.appendChild(child);
}
//End lines in floor

///////////////////// Load XML file into LayoutData object /////////////
int VastuFile::loadFile(const QString &filePath)
{
	int returnValue = SUCCESS;

	QString error;
	int errorLine = 0, errorColumn = 0;
	
// 	QFile file(filePath);
// 	QTextStream stream(&file);
	Cipher cipher;
	QByteArray decryptedFileData = cipher.getDecompressedDecryptedFileData(filePath);
	//if(file.open(QIODevice::ReadOnly))
	if(decryptedFileData.length() > 0)
	{
		QTextStream stream(decryptedFileData);
        //if(setContent(stream.readAll(), &error, &errorLine, &errorColumn))
        QDomDocument::ParseResult result = setContent(stream.readAll());
        if (result)
		{
			QDomElement child, rootElement;
			//Load root element			
			rootElement = documentElement();

			//Load Information section
			child = elementsByTagName(XMLTagInformation).item(0).toElement();
			loadInformation(child);

			//Load Options section
			child = elementsByTagName(XMLTagOptions).item(0).toElement();
			loadOptions(child);


			//Load Layout section
			child = elementsByTagName(XMLTagLayout).item(0).toElement();
			loadLayout(child);

			//Load Floors section
			child = elementsByTagName(XMLTagFloors).item(0).toElement();
			layoutData->floorsDataInInch.clear();
			layoutData->floors.clear();
			loadFloors(child);

/*
			//Load basement section
			child = elementsByTagName(XMLTagBasements).item(0).toElement();
			loadBasements(child);
*/

			
/*
			//Load Entities section
			child = elementsByTagName(XMLTagEntities).item(0).toElement();
			loadEntities(child);


			//Load Texts section
			child = elementsByTagName(XMLTagTexts).item(0).toElement();
			loadTexts(child);
*/
		}
		else
			returnValue = Err_ParsingVastuFileFail;
            // errorLine   = result.errorLine;
            // errorColumn = result.errorColumn;
            // error       = result.errorMessage;
	}
	else
		returnValue = Err_VastuFileDoesNotExist;

	return returnValue;
}

QString VastuFile::getChildText(QDomElement parent, QString tagName)
{
	QDomNodeList nodeList;
	nodeList = parent.elementsByTagName(tagName);
	if(nodeList.count() > 0)
		return (nodeList.item(0).toElement().text());
	else
		return QString("");
}

void VastuFile::loadInformation(QDomElement &parent)
{
	layoutData->setVersion(getChildText(parent, XMLTagVersion));
	layoutData->setCategory((Category)getChildText(parent, XMLTagCategory).toInt());
	layoutData->setPropertyName(getChildText(parent, XMLTagPropertyName));
    layoutData->setPropertyImageEncoded(getChildText(parent, XMLTagPropertyImage));
    layoutData->setOwnerName(getChildText(parent, XMLTagOwnerName));
	layoutData->setAddress(getChildText(parent, XMLTagAddress));
	layoutData->setNotes(getChildText(parent, XMLTagNotes));
	layoutData->setCreationDateTime(getChildText(parent, XMLTagCreationDate).toDouble());
	layoutData->setModifiedDateTime(getChildText(parent, XMLTagLastModifyDate).toDouble());

	appData->doubleToDateTime(layoutData->getModifiedDateTime());
}


void VastuFile::loadOptions(QDomElement &parent)
{
	layoutData->setVaastuGridArea(getChildText(parent, XMLTagVaastuGridArea).toInt());
	layoutData->setDirectionTiltConsideration(getChildText(parent, XMLTagDirectionTiltConsideration).toInt());
	layoutData->setExtendOuterPadas(getChildText(parent, XMLTagExtendOuterPadas).toInt());
	layoutData->setIgnoreTiltUpto(getChildText(parent, XMLTagIgnoreTiltUpto).toDouble());
	layoutData->setMeasurementUnit(getChildText(parent, XMLTagMeasurementUnit).toInt());
}

QDomElement VastuFile::getNode(QDomElement &parent, QString childName)
{
	QDomNodeList nodeList;
	QDomElement childElement;
	nodeList = parent.elementsByTagName(childName);
	if (nodeList.count() > 0)
		childElement = nodeList.item(0).toElement();

	return childElement;
}

void VastuFile::loadLayout(QDomElement &parent)
{
	QDomElement tempElement;
	QDomNodeList nodeList;
	int i;

	layoutData->setShape((Shape)getChildText(parent, XMLTagShape).toInt());
	layoutData->setSubShape((SubShape)getChildText(parent, XMLTagSubShape).toInt());
	
	//Load Sides length
	tempElement = getNode(parent, XMLTagSides);
	nodeList = tempElement.childNodes();
	for(i=0; i<nodeList.count(); i++)
	{
		layoutData->setSideLength(i, getChildText(tempElement, QString(QChar(65+i))).toDouble());
	}

	//Load Diagonals length
	tempElement = getNode(parent, XMLTagDiagonal);
	nodeList = tempElement.childNodes();
	for(i=0; i<nodeList.count(); i++)
	{
		layoutData->setDiagonalLength(i, getChildText(tempElement, QString(QChar(65+i))).toDouble());
	}

	//Load Roads presence
	tempElement = getNode(parent, XMLTagRoads);
	nodeList = tempElement.childNodes();
	for(i=0; i<nodeList.count(); i++)
	{
		layoutData->setRoad(i,getChildText(tempElement, QString(QChar(65+i))).toInt());
	}

	//Load Setback
	tempElement = getNode(parent, XMLTagSetBacks);
	nodeList = tempElement.childNodes();
	for(i=0; i<nodeList.count(); i++)
	{
		layoutData->setSetback(i, getChildText(tempElement,QString(QChar(65+i))).toDouble());
	}

	//layoutData->setMeasurementUnit((MeasurementUnit)getChildText(parent,XMLTagUnit).toInt()); //Moved to Options
	layoutData->setNorthAngle(getChildText(parent,XMLTagNorthAngle).toDouble());

    // Load Vaastu Mandala selection (backward compatible: if tag is missing, keep default Ekasheeti Pada).
    const QString vaastuMandalaTypeStringValue = getChildText(parent, XMLTagVaastuMandalaType);
    if (!vaastuMandalaTypeStringValue.isEmpty())
    {
        const int vaastuMandalaTypeValue = vaastuMandalaTypeStringValue.toInt();
        if (vaastuMandalaTypeValue == static_cast<int>(VaastuMandala_ShaktiChakra))
            layoutData->setVaastuMandalaType(VaastuMandala_ShaktiChakra);
        else
            layoutData->setVaastuMandalaType(VaastuMandala_EkasheetiPada);
    }

    loadCustomShape(parent);
}

void VastuFile::loadFloors(QDomElement &parent)
{
	FloorLayout floor;
	QString floorName;
	QString floorDescription;

	QDomElement element, subElement, child;

	QDomNodeList floorsNodeList;
	int i, noOfFloors;

	floorsNodeList = parent.childNodes();	
	noOfFloors = floorsNodeList.count();	//Get no. of floors count
	for (i=0; i<noOfFloors; i++)
	{
		element = floorsNodeList.item(i).toElement();
		floor.setFloorNo(getChildText(element,XMLTagNumber).toShort());
		floor.setFloorName(getChildText(element,XMLTagFloorName));
		floor.setFloorDescription(getChildText(element,XMLTagFloorDescription));

		layoutData->floorsDataInInch.appendData(floor);
		
		//Load Entities section
		child = getNode(element,XMLTagEntities);
		loadEntities(child, floor.getFloorNo());

		//Load Texts section
		child = getNode(element, XMLTagTexts);
		loadTexts(child, floor.getFloorNo());

		//Load Lines section
		child = getNode(element, XMLTagLines);
		loadLines(child, floor.getFloorNo());

	}
}

/*
void VastuFile::loadBasements(QDomElement &parent)
{
	FloorLayout floor;
	QString floorName;
	QString floorDescription;

	QDomElement element, subElement, child;

	QDomNodeList basementsNodeList;
	int i, noOfBasements;

	basementsNodeList = parent.childNodes();	
	noOfBasements = basementsNodeList.count();	//Get no. of floors count
	for (i=0; i<noOfBasements; i++)
	{
		element = basementsNodeList.item(i).toElement();
		floor.setFloorNo(getChildText(element,XMLTagNumber).toShort());
		floor.setFloorName(getChildText(element,XMLTagFloorName));
		floor.setFloorDescription(getChildText(element,XMLTagFloorDescription));

		layoutData->basements.appendData(floor);

		//Load Entities section
		child = getNode(element,XMLTagEntities);
		loadEntities(child, floor.getFloorNo());

		//Load Texts section
		child = getNode(element, XMLTagTexts);
		loadTexts(child, floor.getFloorNo());
	}
}
*/

void VastuFile::loadEntities(QDomElement &parent, int floorNo)
{
	ObjectData object;
	TextData textData;
	LineData lineData;
	QPointF pos;
	QPointF p1, p2;	//Used Only for Lines

	QSizeF size;
	QLineF line;
	QDomElement entityElement, element, subElement, childElement;

	QDomNodeList entitiesNodeList, objectsNodeList, textsNodeList, linesNodeList;
	int i,j, noOfEntities, noOfObjects, noOfTexts, noOfLines;
	
	entitiesNodeList = parent.childNodes();	
	noOfEntities = entitiesNodeList.count();	//Get no. of entities count
	for (i=0; i<noOfEntities; i++)
	{
		EntityData entity;
		entityElement = entitiesNodeList.item(i).toElement();
		//entity.setEntityId(getChildText(element,XMLTagEntityId).toInt());
		entity.setSequenceNo(layoutData->getNextItemSequenceNo());
		entity.setEntityType(getChildText(entityElement,XMLTagEntityType).toInt());
		entity.setAngle(getChildText(entityElement,XMLTagEntityRotationAngle).toDouble());
		entity.setZValue(getChildText(entityElement,XMLTagZValue).toDouble());
		entity.setHorizontalFlip(getChildText(entityElement, XMLTagEntityHorizontalFlip).toInt());
		entity.setVerticalFlip(getChildText(entityElement, XMLTagEntityVerticalFlip).toInt());

		subElement = getNode(entityElement,XMLTagEntityDimension);
		pos.setX(getChildText(subElement,XMLTagEntityDimensionX).toDouble());
		pos.setY(getChildText(subElement,XMLTagEntityDimensionY).toDouble());
		size.setWidth(getChildText(subElement,XMLTagEntityDimensionWidth).toDouble());
		size.setHeight(getChildText(subElement,XMLTagEntityDimensionHeight).toDouble());
		entity.setPos(pos);
		entity.setSize(size);

		subElement = getNode(entityElement,XMLTagEntityNamePos);
		pos.setX(getChildText(subElement,XMLTagEntityNameX).toDouble());
		pos.setY(getChildText(subElement,XMLTagEntityNameY).toDouble());
		entity.setEntityNamePos(pos);

        // Load optional multi-corner entity polygon (backward compatible: if missing => rectangle).
        {
            QDomElement entityPolygonElementValue = getNode(entityElement, XMLTagEntityPolygon);
            if (!entityPolygonElementValue.isNull())
            {
                QVector<QPointF> entityPolygonPointsLocalValue;

                QDomNodeList polygonPointNodeListValue = entityPolygonElementValue.childNodes();
                for (int polygonPointIndexValue = 0; polygonPointIndexValue < polygonPointNodeListValue.count(); ++polygonPointIndexValue)
                {
                    QDomElement polygonPointElementValue = polygonPointNodeListValue.item(polygonPointIndexValue).toElement();
                    if (polygonPointElementValue.isNull())
                        continue;

                    const double polygonPointXValue = getChildText(polygonPointElementValue, XMLTagEntityPolygonPointX).toDouble();
                    const double polygonPointYValue = getChildText(polygonPointElementValue, XMLTagEntityPolygonPointY).toDouble();

                    entityPolygonPointsLocalValue.append(QPointF(polygonPointXValue, polygonPointYValue));
                }

                if (entityPolygonPointsLocalValue.size() >= 3)
                    entity.setEntityPolygonPointsLocal(entityPolygonPointsLocalValue);
            }
        }

		element = getNode(entityElement,XMLTagObjects);
		objectsNodeList = element.childNodes();
		noOfObjects = objectsNodeList.count();
		for (j=0; j<noOfObjects; j++)
		{
			subElement = objectsNodeList.item(j).toElement();
			//object.setObjectId(getChildText(subElement,XMLTagObjectId).toInt());
			object.setSequenceNo(layoutData->getNextItemSequenceNo());
			object.setObjectType(getChildText(subElement,XMLTagObjectType).toInt());
			object.setFacing((Direction)getChildText(subElement,XMLTagObjectFacing).toInt());
			object.setAngle(getChildText(subElement,XMLTagObjectRotationAngle).toDouble());
			object.setZValue(getChildText(subElement,XMLTagZValue).toDouble());
			object.setHorizontalFlip(getChildText(subElement, XMLTagObjectHorizontalFlip).toInt());
			object.setVerticalFlip(getChildText(subElement, XMLTagObjectVerticalFlip).toInt());

			childElement = getNode(subElement,XMLTagObjectDimension);
			pos.setX(getChildText(childElement,XMLTagObjectDimensionX).toDouble());
			pos.setY(getChildText(childElement,XMLTagObjectDimensionY).toDouble());
			size.setWidth(getChildText(childElement,XMLTagObjectDimensionWidth).toDouble());
			size.setHeight(getChildText(childElement,XMLTagObjectDimensionHeight).toDouble());
			object.setPos(pos);
			object.setSize(size);
			//entity.addObject(object);
			entity.objects.appendData(object);
		}

		element = getNode(entityElement,XMLTagEntityTexts);
		textsNodeList = element.childNodes();
		noOfTexts = textsNodeList.count();
		for (j=0; j<noOfTexts; j++)
		{
			subElement = textsNodeList.item(j).toElement();
			textData.setSequenceNo(layoutData->getNextItemSequenceNo());
			textData.setText(getChildText(subElement,XMLTagTextString));
			textData.setFontName(getChildText(subElement,XMLTagTextFontName));
			textData.setFontSize(getChildText(subElement, XMLTagTextFontSize).toDouble());
			textData.setBold(getChildText(subElement, XMLTagTextBold).toInt());
			textData.setItalic(getChildText(subElement, XMLTagTextItalic).toInt());
			textData.setUnderline(getChildText(subElement, XMLTagTextUnderline).toInt());
			textData.setAngle(getChildText(subElement,XMLTagTextAngle).toDouble());
			textData.setZValue(getChildText(subElement,XMLTagZValue).toDouble());

			childElement = getNode(subElement,XMLTagTextDimension);
			pos.setX(getChildText(childElement,XMLTagTextDimensionX).toDouble());
			pos.setY(getChildText(childElement,XMLTagTextDimensionY).toDouble());
 			size.setWidth(getChildText(childElement,XMLTagTextDimensionWidth).toDouble());
 			size.setHeight(getChildText(childElement,XMLTagTextDimensionHeight).toDouble());
			textData.setPos(pos);
			textData.setSize(size);
			entity.texts.appendData(textData);
		}


		element = getNode(entityElement,XMLTagEntityLines);
		linesNodeList = element.childNodes();
		noOfLines = linesNodeList.count();
		for (j=0; j<noOfLines; j++)
		{
			subElement = linesNodeList.item(j).toElement();
			lineData.setSequenceNo(layoutData->getNextItemSequenceNo());
			lineData.setAngle(getChildText(subElement,XMLTagLineAngle).toDouble());
			//lineData.setZValue(getChildText(subElement,XMLTagZValue).toDouble());

			childElement = getNode(subElement,XMLTagLinePos);
			pos.setX(getChildText(childElement,XMLTagLinePosX).toDouble());
			pos.setY(getChildText(childElement,XMLTagLinePosY).toDouble());
			
			childElement = getNode(subElement,XMLTagLinePoint1);
			p1.setX(getChildText(childElement,XMLTagLinePoint1X).toDouble());
			p1.setY(getChildText(childElement,XMLTagLinePoint1Y).toDouble());

			childElement = getNode(subElement,XMLTagLinePoint2);
			p2.setX(getChildText(childElement,XMLTagLinePoint2X).toDouble());
			p2.setY(getChildText(childElement,XMLTagLinePoint2Y).toDouble());

			lineData.setPos(pos);
			lineData.setLine(QLineF(p1,p2));
			entity.lines.appendData(lineData);
		}


		//layoutData->entities.appendData(entity);
		layoutData->floorsDataInInch[layoutData->getFloorIndex(floorNo)].entities.appendData(entity);
	}
}


void VastuFile::loadTexts(QDomElement &parent, int floorNo)
{
	TextData text;
	QPointF pos;
	QSizeF size;
	QDomElement element, subElement, childElement;

	QDomNodeList textsNodeList;
	int i, noOfTexts;

	textsNodeList = parent.childNodes();	
	noOfTexts = textsNodeList.count();	//Get no. of texts count
	for (i=0; i < noOfTexts; i++)
	{
		element = textsNodeList.item(i).toElement();
		text.setSequenceNo(layoutData->getNextItemSequenceNo());
		text.setText(getChildText(element, XMLTagTextString));
		text.setFontName(getChildText(element,XMLTagTextFontName));
		text.setFontSize(getChildText(element, XMLTagTextFontSize).toDouble());
		text.setBold(getChildText(element, XMLTagTextBold).toInt());
		text.setItalic(getChildText(element, XMLTagTextItalic).toInt());
		text.setUnderline(getChildText(element, XMLTagTextUnderline).toInt());

		text.setAngle(getChildText(element, XMLTagTextAngle).toDouble());

		subElement = getNode(element, XMLTagTextDimension);
		pos.setX(getChildText(subElement, XMLTagTextDimensionX).toDouble());
		pos.setY(getChildText(subElement, XMLTagTextDimensionY).toDouble());
		size.setWidth(getChildText(subElement, XMLTagTextDimensionWidth).toDouble());
		size.setHeight(getChildText(subElement, XMLTagTextDimensionHeight).toDouble());
		text.setPos(pos);
		text.setSize(size);

		//layoutData->texts.appendData(text);
		layoutData->floorsDataInInch[layoutData->getFloorIndex(floorNo)].texts.appendData(text);
	}
}

void VastuFile::loadLines(QDomElement &parent, int floorNo)
{
	LineData line;
	QPointF pos;
	QPointF p1;
	QPointF p2;
	QDomElement element, subElement, childElement;

	QDomNodeList linesNodeList;
	int i, noOfLines;

	linesNodeList = parent.childNodes();	
	noOfLines = linesNodeList.count();	//Get no. of lines count
	for (i=0; i < noOfLines; i++)
	{
		element = linesNodeList.item(i).toElement();
		line.setSequenceNo(layoutData->getNextItemSequenceNo());
		line.setAngle(getChildText(element, XMLTagLineAngle).toDouble());

		subElement = getNode(element, XMLTagLinePos);
		pos.setX(getChildText(subElement, XMLTagLinePosX).toDouble());
		pos.setY(getChildText(subElement, XMLTagLinePosY).toDouble());
		line.setPos(pos);

		subElement = getNode(element, XMLTagLinePoint1);
		p1.setX(getChildText(subElement, XMLTagLinePoint1X).toDouble());
		p1.setY(getChildText(subElement, XMLTagLinePoint1Y).toDouble());
	
		subElement = getNode(element, XMLTagLinePoint2);
		p2.setX(getChildText(subElement, XMLTagLinePoint2X).toDouble());
		p2.setY(getChildText(subElement, XMLTagLinePoint2Y).toDouble());

		line.setLine(QLineF(p1,p2));

		layoutData->floorsDataInInch[layoutData->getFloorIndex(floorNo)].lines.appendData(line);
	}
}
