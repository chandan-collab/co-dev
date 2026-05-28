#ifndef WORKSHEETSCENE_H
#define WORKSHEETSCENE_H

#include <QGraphicsScene>

#include "LayoutData.h"
#include "PlotItem.h"
#include "TextItem.h"
#include "EntityItem.h"
#include "ObjectItem.h"
#include "LineItem.h"
#include "Compass.h"

//#include <QUndoStack>
#include "UndoStack.h"

#include "EntityManager.h"
#include "ObjectManager.h"
#include "LineManager.h"
#include "TextManager.h"


class WorksheetScene : public QGraphicsScene
{
	Q_OBJECT

public:
	//enum Mode { InsertItem, InsertLine, InsertText, MoveItem, InsertRoom };
	enum Mode{MoveItem, InsertText, InsertEntity, InsertObject, InsertLine};

	WorksheetScene(LayoutData* _layoutData, QMenu *itemMenu, const int &_viewWindowType, QObject *parent = 0);
	~WorksheetScene();

	QFont font() const
	{ return myFont; }
	QColor textColor() const
	{ return myTextColor; }
/*	
	QColor itemColor() const
	{ return myItemColor; }
	QColor lineColor() const
	{ return myLineColor; }
	void setLineColor(const QColor &color);
	void setItemColor(const QColor &color);
	*/
	void setTextColor(const QColor &color);
	void setFont(const QFont &font);

	void setCurrentObjectAngle(const double &degreeAngle);
	void setCurrentEntityAngle(const double &degreeAngle);

	void setCurrentEntityFlip(const bool &horFlipped, const bool &verFlipped);
	void setCurrentObjectFlip(const bool &horFlipped, const bool &verFlipped);
	
	void setCurrentItemGeometry(const QRectF &newGeometry);
	//void insertText(const QPointF &itemPos);	//Moved to TextManager
	//void insertEntity(const QPointF &itemPos); //Moved to Entity Manager

	//void insertObject(const QPointF &itemPos);	//Moved to ObjectManager
	//void insertLine(const QPointF &itemPos);	//Moved to LineManager
	//Prashant
	void insertObject(const QRectF& itemRect, const double &angle, const bool &horFlip, const bool &verFlip);
	void insertEntity(const QRectF& itemRect, const int &itemType, const double &angle, const bool &horFlip, const bool &verFlip);

	void cloneObjectInEntityMode(const ObjectItem &objectItem);
	void cloneTextInEntityMode(const TextItem &textItem);
	void cloneLineInEntityMode(const LineItem &lineItem);

	PlotItem *getPlot() const;
	QGraphicsItem* getCurrentItem();
	void setCurrentItem(QGraphicsItem *item);
	void resetCurrentItem();
	int getEntityModeEntityId() const;
	void removeAllItems();
	void hideAllItems();

	void setViewMode(const int &viewMode);
	int getViewMode() const;
	int getViewWindowType() const;

	EntityItem* getEntityModeEntity() const;
	EntityItem* getPlotModeEntity() const;

	int getEntityModeScale();

	bool showFloorLayout(const int &floorNo, const bool &showObjects = true);
	bool addEntityInPlotMode(const EntityData &entData, const bool &showObjects, const bool &selectIt);
	bool addObjectInEntityMode(const ObjectData &objData, const bool &showObjects, const bool &selectIt);
	bool addLine(const LineData &lineData, const int &mode, const bool &selectIt);
	bool addText(const TextData &textData, const int &mode, const bool &selectIt);

	/* //Moved to Entity Manager
	void setEntityItemGeometry(const int &seqNo, const QPointF &entPos, const QSizeF &entSize, const double &entZValue, const double &entRotationAngle, const QPointF &entNamePos);
	*/

	/* Moved to ObjectManager
	void setObjectItemGeometry(const int &entSeqNo, const int &objSeqNo, const QPointF &objPos, const QSizeF &objSize, const double &objZValue, const double &objRotationAngle);
	*/

	/* Moved to Entity Manager
	void setEntityItemFlips(const int &entSeqNo, const bool &horFlip, const bool &verFlip);
	*/

	/* Moved to Object Manager
	void setObjectItemFlips(const int &entSeqNo, const int &objSeqNo, const bool &horFlip, const bool &verFlip);
	*/

	void setTextItemText(const int &entSeqNo, const int &txtSeqNo, const QString &txtString, const QString &fontName, const double &fontSize, const bool &bold, const bool &italic, const bool &underline);
	void setTextItemGeometry(const int &entSeqNo, const int &txtSeqNo, const QPointF &txtPos, const QSizeF &txtSize, const double &objZValue, const double &txtRotationAngle);
	void setLineItemGeometry(const int &entSeqNo, const int &lineSeqNo, const QPointF &linePos, const QLineF &line, const double &lineZValue, const double &lineRotationAngle);


	//Note: Don't use setCurrentEntity anywhere else other then when getting image of entity in entity mode for a report.
	bool setCurrentEntity(const int &entSeqNo);
	bool scaleEntity(const double &newScale);
	void setIsPrinting(const bool &printing);
	bool getIsPrinting();

	/* //Moved to ObjectManager
	QPointF moveObject(const ObjectItem* objItem);
	QSizeF resizeObject(ObjectItem* objItem);
	QPointF moveObject(ObjectItem* objItem, const double &dx, const double &dy);
	*/

	/* //Moved to Entity Manager
	QPointF moveEntity(const EntityItem* entItem);
	QSizeF resizeEntity(EntityItem* entItem);
	//Use to move the items by arrow keys on keyboard
	QPointF moveEntity(EntityItem* entItem, const double &dx, const double &dy);
	*/


	void editEntity(EntityItem* entItem, QUndoCommand *parent);
// 	void moveEntity(EntityItem* entItem, const QPointF &newPos, QUndoCommand *parent);
// 	void resizeEntity(EntityItem* entItem, const QSizeF &newSize, QUndoCommand *parent);
// 	void rotateEntity(EntityItem* entItem, const double &newAngle, QUndoCommand *parent);
	void moveEntityNamePos(EntityItem* entItem, QUndoCommand *parent);

	void editObject(ObjectItem* objItem, QUndoCommand *parent);
// 	void moveObject(ObjectItem* objItem, const QPointF &newPos, QUndoCommand *parent);
// 	void resizeObject(ObjectItem* objItem, const QSizeF &newSize, QUndoCommand *parent);
// 	void rotateObject(ObjectItem* objItem, const double &newAngle, QUndoCommand *parent);
	void moveLine(LineItem* objItem, const QPointF &newPos, QUndoCommand *parent);
	void resizeLine(LineItem* objItem, const QLineF &newLine, QUndoCommand *parent);
	void moveText(TextItem* textItem, QUndoCommand *parent);
	void rotateText(TextItem* textItem, QUndoCommand *parent);

	//QPointF moveText(const TextItem* textItem);

	//QPointF moveText(TextItem* textItem, const double &dx, const double &dy);
	//QPointF moveLine(LineItem* lineItem, const double &dx, const double &dy);
	bool deleteSelectedItems();

	EntityItem* getEntityItem(const int &entityItemSeqNo);
	ObjectItem* getObjectItem(const int &parentEntitySeqNo, const int &objectItemSeqNo);
	LineItem* getLineItem(const int &parentEntitySeqNo, const int &lineItemSeqNo);
	TextItem* getTextItem(const int &parentEntitySeqNo, const int &textItemSeqNo);

	QPointF mapToPlot(const QPointF &scenePos);

	UndoStack *getUndoStack();
	void mergeUndoStacks();
	//void cloneAndAppendCommand(const QUndoCommand *command, QUndoCommand *parent);

	void pasteEntity(const EntityData &entityData, QUndoCommand *parent);
	void pasteObject(const ObjectData &objectData, QUndoCommand *parent);
	void pasteLine(const LineData &lineData, QUndoCommand *parent);
	void pasteText(const TextData &textData, QUndoCommand *parent);

	void setEntityAuspiciousness(EntityItem *eItem);

public slots:
	void setMode(const Mode &_mode);
	void setMode(const Mode &_mode, const int &_itemType);
	void itemsSelectionChanged();
	void deleteItems();

private slots:
	void plotSizeChanged();
	//void setItemType(DiagramItem::DiagramType type);
	void editorLostFocus(TextItem *item);
	void itemChanged();
	void viewModeChanged(const int &newMode);

	void onOptions();
	void onResize();
	void onMove();
	void onRotate();
	void onEntityNamePos();

	void onFlipHorizontal();
	void onFlipVertical();

signals:
	//void itemInserted(DiagramItem *item);
	void textInserted(QGraphicsTextItem *item);
	void lineInserted(QGraphicsLineItem *item);
	void entityInserted(EntityItem* item);
	void objectInserted(ObjectItem* item);
	void viewModeHasChanged(const int &newViewMode);

	//void textSelected(QGraphicsItem *item);
	//void entitySelected(QGraphicsItem *item);
	void singleItemSelected(bool isSingle);

	//void itemGeometryChanged(const QRectF &itemGeometry);
	void itemGeometryChanged();
	void plotPositionChanged(QPointF newPos, QPolygonF newPolygon);
	void entityModeEntityPositionChanged(QPointF newPos, QRectF entityRect);

	void objectRotated(const double &degreeAngle);
	void entityRotated(const double &degreeAngle);

	void entityFlipped(const bool &horFlip, const bool &verFlip);
	void objectFlipped(const bool &horFlip, const bool &verFlip);

	void plotResizeScaleChanged(QString scaleValue);

protected:
	void mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent);
	void mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent);
	void mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent);
	void mouseDoubleClickEvent(QGraphicsSceneMouseEvent * mouseEvent);
	void contextMenuEvent(QGraphicsSceneContextMenuEvent * contextEvent);
	void helpEvent(QGraphicsSceneHelpEvent * helpEvent);

private:
	void keyPressEvent(QKeyEvent *event);
	bool isItemChange(int type);
	QPointF mapToEntityModeEntity(const QPointF &scenePos);
	QPointF mapPosToEntity(const EntityItem *entityItem, const QPointF &itemPos);

	void scaleView(const double &scale);
	void clearPlot();
	void setAllItemsAuspeciousness(const int &floorNo);

	void prepareMenuActions();
	void prepareEntityContextMenu(const bool &canFlip);
	void prepareObjectContextMenu();
	void prepareTextContextMenu();
	void prepareOtherContextMenu();

private:
	UndoStack *undoStack;
//	UndoStack *entityModeUndoStack;

	EntityManager *entityManager;
	ObjectManager *objectManager;
	LineManager *lineManager;
	TextManager *textManager;

	bool usePrintOptions;

	//DiagramItem::DiagramType myItemType;
	QMenu *myItemMenu;
	Mode mode;
	int itemType;

	bool leftButtonDown;
	QPointF startPoint;
	//QGraphicsLineItem *line;
	QFont myFont;
	QColor myTextColor;
	QColor myItemColor;
	QColor myLineColor;

	EntityItem* entityModeEntity;
	EntityItem* plotModeEntity;
	int entityModeScale;	//It is in percentage. Default will be 100 for 100%

	QGraphicsItem* currentItem;
	PlotItem* plot;
	LayoutData *layoutData;

	int currentViewMode;
	int viewWindowType;
	int isPrinting;

	QMenu *contextMenu;
	QAction *cutAction;
	QAction *copyAction;
	QAction *pasteAction;
	QAction *moveAction;
	QAction *rotateAction;
	QAction *sendToBackAction;
	QAction *bringToFrontAction;
	QAction *resizeAction;
	QAction *entityNamePosAction;
	QAction *optionsAction;
	QAction *removeAction;

	QAction *flipHorizontalAction;
	QAction *flipVerticalAction;

// 	Compass *compass;
};

#endif

/* Conversions
* 1 Feet = 12 inch = 30.48 centimeter = 0.3048 meter = 0.3333 yard
* 1 Meter = 39.37 inch = 100 centimeter = 3.281 feet = 1.094 yard
* 1 Yard = 36 inch = 91.44 centimeter = 3 feet = 0.9144 meter
* 1 Inch = 2.54 centimeter = 0.08333 feet = 0.0254 meter = 0.02778 yard
* 1 Centimeter = 10 MilliMeter = 0.3937 inch
*/
