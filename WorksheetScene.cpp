#include <QGraphicsSceneMouseEvent>
#include <QGraphicsView>

#include "Graphics.h"
#include "EkashitiGridBestFit.h"
#include "EkashitiGridCompressFit.h"
#include "EkashitiGridZeroTilt.h"
#include "FormSize.h"
#include "FormPosition.h"
#include "FormOptionsDialog.h"

#include "WorksheetScene.h"
#include "MainWindow.h"
#include "ApplicationData.h"
#include "FormInput.h"
#include "Spelling_vv.h"

#include "EntityAddCommand.h"
#include "EntityDeleteCommand.h"
#include "EntityEditCommand.h"
#include "EntityPasteCommand.h"

#include "ObjectAddCommand.h"
#include "ObjectDeleteCommand.h"
#include "ObjectEditCommand.h"
#include "ObjectPasteCommand.h"

#include "LineAddCommand.h"
#include "LineDeleteCommand.h"
#include "LineEditCommand.h"
#include "LinePasteCommand.h"

#include "TextAddCommand.h"
#include "TextDeleteCommand.h"
#include "TextEditCommand.h"
#include "TextPasteCommand.h"

#include "CompassItem.h"

#include "VastuRules.h"
#include "PlotItem.h"
#include <cmath>
#define VIEWWINSTR (" - ViewWindowType = " + QString::number(viewWindowType))

WorksheetScene::WorksheetScene(LayoutData* _layoutData, QMenu *itemMenu, const int &_viewWindowType, QObject *parent)
:QGraphicsScene(parent)
{
	contextMenu = NULL;
	moveAction = NULL;
	rotateAction = NULL;
	sendToBackAction = NULL;
	bringToFrontAction = NULL;
	resizeAction = NULL;
	optionsAction = NULL;
	removeAction = NULL;

	usePrintOptions = false;
	isPrinting = false;
	currentItem = NULL;
	currentViewMode = ViewMode_Plot;
	layoutData = _layoutData;
	viewWindowType = _viewWindowType;
	myItemMenu = itemMenu;
	entityManager =  new EntityManager(layoutData, this);
	objectManager = new ObjectManager(layoutData, this);
	lineManager = new LineManager(layoutData, this);
	textManager = new TextManager(layoutData, this);

	undoStack = new UndoStack();
	connect(undoStack, SIGNAL(canUndoChanged(bool)), appData->mainWindow, SLOT(canUndoChanged(bool)));
	connect(undoStack, SIGNAL(canRedoChanged(bool)), appData->mainWindow, SLOT(canRedoChanged(bool)));

	//entityModeUndoStack = new UndoStack();
	plot = new PlotItem(layoutData, viewWindowType);
	addItem(plot);

	connect(plot, SIGNAL(plotSizeChanged()), this, SLOT(plotSizeChanged()));

	if(viewWindowType == ViewWindowType_FullScreen || viewWindowType == ViewWindowType_MainWindow)
	{
		//addWidget(&(plot->compass))->setZValue(90);
		//addItem(&(plot->compass));
		//plot->compass->setZValue(101);
// 		plot->compass->setParentItem(plot);
// 		plot->compass->setZValue(101);

		plot->compass->setDiameter(250);


		if(appData->options().displayOptions.showDirectionIndicator == false)
			plot->compass->hide();

        if(appData->options().displayOptions.showZones == ShowZones_Never)
            plot->hideZones();
    }
	else if(viewWindowType == ViewWindowType_Preview)
	{
		plot->compass->hide();
        plot->hideZones();
	}

	entityModeEntity = NULL;
	plotModeEntity = NULL;
	entityModeScale = 100;

	mode = MoveItem;
	//myItemType = DiagramItem::Step;
	//line = 0;
//	textItem = 0;
	myFont = QFont("Arial", 8);
	myItemColor = Qt::white;
	myTextColor = Qt::black;
	myLineColor = Qt::black;

    connect(plot, SIGNAL(plotPositionChanged(QPointF,QPolygonF)), this, SIGNAL(plotPositionChanged(QPointF,QPolygonF)));
	connect(this, SIGNAL(selectionChanged()), this, SLOT(itemsSelectionChanged()));
    connect(this, SIGNAL(sceneRectChanged(QRectF)), plot, SLOT(resize()));

	//showFloorLayout(0);//Show first floor layout
}

WorksheetScene::~WorksheetScene()
{
	clear();	//This will delete all QGraphicsItem and its subclass objects
	if(contextMenu != NULL)
	{
		delete contextMenu;
		delete moveAction;
		delete rotateAction;
		delete sendToBackAction;
		delete bringToFrontAction;
		delete resizeAction;
		delete optionsAction;
		delete removeAction;

		contextMenu = NULL;
		moveAction = NULL;
		rotateAction = NULL;
		sendToBackAction = NULL;
		bringToFrontAction = NULL;
		resizeAction = NULL;
		optionsAction = NULL;
		removeAction = NULL;
	}

	if(undoStack != NULL)
		delete undoStack;

// 	if(entityModeUndoStack != NULL)
// 		delete entityModeUndoStack;
}

UndoStack * WorksheetScene::getUndoStack()
{
// 	if(currentViewMode == ViewMode_Entity)
// 		return entityModeUndoStack;

	return undoStack;
}

void WorksheetScene::mergeUndoStacks()
{
	undoStack->unlock();
	/*
	int commandsCount = entityModeUndoStack->count();
	int undoStackIndex = undoStack->getIndex();
	int entityModeUndoStackIndex = entityModeUndoStack->getIndex();
	for(int i=0; i<commandsCount; i++)
	{
		const QUndoCommand *command = entityModeUndoStack->command(i);
		
		if(command->id() == -1)	//Group of commands
		{
			int childCommandsCount = command->childCount();
			if(childCommandsCount > 0)
			{
				QUndoCommand *groupCommand = new QUndoCommand;
				for(int j=0; j < childCommandsCount;  j++)
				{
					const QUndoCommand *childCommand = command->child(j);
					cloneAndAppendCommand(childCommand, groupCommand);
				}
				undoStack->push(groupCommand);
			}
		}
		else
			cloneAndAppendCommand(command, NULL);
	}
	entityModeUndoStack->clear();
	undoStack->setIndex(undoStackIndex + entityModeUndoStackIndex);
	*/
}

/*
void WorksheetScene::cloneAndAppendCommand(const QUndoCommand *command, QUndoCommand *parent)
{
	if(command->id() == Command_AddObject)
	{
		ObjectAddCommand *objCommand = new ObjectAddCommand((const ObjectAddCommand &)(*command), parent);
		objCommand->setMerging();
		if(parent == NULL)
			undoStack->push(objCommand);
	}
	else if(command->id() == Command_DeleteObject)
	{
		ObjectDeleteCommand *objCommand = new ObjectDeleteCommand((const ObjectDeleteCommand &)(*command), parent);
		objCommand->setMerging();
		if(parent == NULL)
			undoStack->push(objCommand);
	}
	else if(command->id() == Command_EditObject)	
		//|| command->id() == Command_ResizeObject || command->id() == Command_RotateObject)
	{
		ObjectEditCommand *objCommand = new ObjectEditCommand((const ObjectEditCommand &)(*command), parent);
		objCommand->setMerging();
		if(parent == NULL)
			undoStack->push(objCommand);
	}
	else if(command->id() == Command_PasteObject)
	{
		ObjectPasteCommand *objCommand = new ObjectPasteCommand((const ObjectPasteCommand &)(*command), parent);
		objCommand->setMerging();
		if(parent == NULL)
			undoStack->push(objCommand);
	}
	else if(command->id() == Command_AddLine)
	{
		LineAddCommand *lineCommand = new LineAddCommand((const LineAddCommand &)(*command), parent);
		lineCommand->setMerging();
		if(parent == NULL)
			undoStack->push(lineCommand);
	}
	else if(command->id() == Command_DeleteLine)
	{
		LineDeleteCommand *lineCommand = new LineDeleteCommand((const LineDeleteCommand &)(*command), parent);
		lineCommand->setMerging();
		if(parent == NULL)
			undoStack->push(lineCommand);
	}
	else if(command->id() == Command_MoveLine || command->id() == Command_ResizeLine)
	{
		LineEditCommand *lineCommand = new LineEditCommand((const LineEditCommand &)(*command), parent);
		lineCommand->setMerging();
		if(parent == NULL)
			undoStack->push(lineCommand);
	}
	else if(command->id() == Command_PasteLine)
	{
		LinePasteCommand *lineCommand = new LinePasteCommand((const LinePasteCommand &)(*command), parent);
		lineCommand->setMerging();
		if(parent == NULL)
			undoStack->push(lineCommand);
	}
	else if(command->id() == Command_AddText)
	{
		TextAddCommand *textCommand = new TextAddCommand((const TextAddCommand &)(*command), parent);
		textCommand->setMerging();
		if(parent == NULL)
			undoStack->push(textCommand);
	}
	else if(command->id() == Command_DeleteText)
	{
		TextDeleteCommand *textCommand = new TextDeleteCommand((const TextDeleteCommand &)(*command), parent);
		textCommand->setMerging();
		if(parent == NULL)
			undoStack->push(textCommand);
	}
	else if(command->id() == Command_EditText)	// || command->id() == Command_ChangeText)
	{
		TextEditCommand *textCommand = new TextEditCommand((const TextEditCommand &)(*command), parent);
		textCommand->setMerging();
		if(parent == NULL)
			undoStack->push(textCommand);
	}
	else if(command->id() == Command_PasteText)
	{
		TextPasteCommand *textCommand = new TextPasteCommand((const TextPasteCommand &)(*command), parent);
		textCommand->setMerging();
		if(parent == NULL)
			undoStack->push(textCommand);
	}

}
*/

void WorksheetScene::setIsPrinting(const bool &printing)
{
	isPrinting = printing;
	plot->setIsPrinting(isPrinting);
	if(printing == true)
	{
		if(appData->options().printOptions.showDirectionIndicator != ShowDI_Never)
		{
			plot->compass->updateCompass();
			plot->compass->show();
		}
		else
			plot->compass->hide();

        if(appData->options().printOptions.showZones != ShowZones_Never)
            plot->showZones();
        else
            plot->hideZones();
    }
}

bool WorksheetScene::getIsPrinting()
{
	return isPrinting;
}

void WorksheetScene::prepareMenuActions()
{
	cutAction = new QAction("Cut", this);
	connect(cutAction, SIGNAL(triggered()), appData->mainWindow, SLOT(onEditCut()));
	copyAction = new QAction("Copy", this);
	connect(copyAction, SIGNAL(triggered()), appData->mainWindow, SLOT(onEditCopy()));
	pasteAction = new QAction("Paste", this);
	connect(pasteAction, SIGNAL(triggered()), appData->mainWindow, SLOT(onEditPaste()));

	moveAction = new QAction("Move", this);
	connect(moveAction, SIGNAL(triggered()), this, SLOT(onMove()));
	resizeAction = new QAction("Resize", this);
	connect(resizeAction, SIGNAL(triggered()), this, SLOT(onResize()));
	rotateAction = new QAction("Rotate", this);
	connect(rotateAction, SIGNAL(triggered()), this, SLOT(onRotate()));
	sendToBackAction = new QAction("Send To Back", this);
	connect(sendToBackAction, SIGNAL(triggered()), (QObject *)appData->mainWindow, SLOT(sendToBack()));
	bringToFrontAction = new QAction("Bring To Front", this);
	connect(bringToFrontAction, SIGNAL(triggered()), (QObject *)appData->mainWindow, SLOT(bringToFront()));
	optionsAction = new QAction("Options", this);
	connect(optionsAction, SIGNAL(triggered()), this, SLOT(onOptions()));
	removeAction = new QAction("Remove", this);
	connect(removeAction, SIGNAL(triggered()), this, SLOT(deleteItems()));

	entityNamePosAction = new QAction("Change Entity Name Position", this);
	connect(entityNamePosAction, SIGNAL(triggered()), this, SLOT(onEntityNamePos()));

	flipHorizontalAction = new QAction("Flip Horizontal", this);
	connect(flipHorizontalAction, SIGNAL(triggered()), this, SLOT(onFlipHorizontal()));
	flipVerticalAction = new QAction("Flip Vertical", this);
	connect(flipVerticalAction, SIGNAL(triggered()), this, SLOT(onFlipVertical()));
}

void WorksheetScene::prepareObjectContextMenu()
{
	if(contextMenu == NULL)
	{
		contextMenu = new QMenu;
		prepareMenuActions();
	}
	contextMenu->clear();

	if(appData->mainWindow->canCopy())
	{
		cutAction->setEnabled(true);
		copyAction->setEnabled(true);
	}
	else
	{
		cutAction->setEnabled(false);
		copyAction->setEnabled(false);
	}

	if(appData->mainWindow->canPaste())
		pasteAction->setEnabled(true);
	else
		pasteAction->setEnabled(false);

	contextMenu->addAction(cutAction);
	contextMenu->addAction(copyAction);
	contextMenu->addAction(pasteAction);
	contextMenu->addSeparator();
	contextMenu->addAction(removeAction);
	contextMenu->addAction(moveAction);
	contextMenu->addAction(resizeAction);
	contextMenu->addAction(rotateAction);
	contextMenu->addSeparator();
	contextMenu->addAction(sendToBackAction);
	contextMenu->addAction(bringToFrontAction);
	contextMenu->addSeparator();
	contextMenu->addAction(flipHorizontalAction);
	contextMenu->addAction(flipVerticalAction);
	contextMenu->addSeparator();
	contextMenu->addAction(optionsAction);
}

void WorksheetScene::prepareEntityContextMenu(const bool &canFlip)
{
	if(contextMenu == NULL)
	{
		contextMenu = new QMenu;
		prepareMenuActions();
	}
	contextMenu->clear();

	if(appData->mainWindow->canCopy())
	{
		cutAction->setEnabled(true);
		copyAction->setEnabled(true);
	}
	else
	{
		cutAction->setEnabled(false);
		copyAction->setEnabled(false);
	}

	if(appData->mainWindow->canPaste())
		pasteAction->setEnabled(true);
	else
		pasteAction->setEnabled(false);

	contextMenu->addAction(cutAction);
	contextMenu->addAction(copyAction);
	contextMenu->addAction(pasteAction);
	contextMenu->addSeparator();
	contextMenu->addAction(removeAction);
	contextMenu->addAction(moveAction);
	contextMenu->addAction(resizeAction);
	contextMenu->addAction(rotateAction);

	contextMenu->addSeparator();
	contextMenu->addAction(sendToBackAction);
	contextMenu->addAction(bringToFrontAction);
	contextMenu->addSeparator();
	contextMenu->addAction(entityNamePosAction);
	contextMenu->addSeparator();
	if(canFlip)
	{
		contextMenu->addAction(flipHorizontalAction);
		contextMenu->addAction(flipVerticalAction);
		contextMenu->addSeparator();
	}
	contextMenu->addAction(optionsAction);
}

void WorksheetScene::prepareTextContextMenu()
{
	if(contextMenu == NULL)
	{
		contextMenu = new QMenu;
		prepareMenuActions();
	}
	contextMenu->clear();
	if(appData->mainWindow->canCopy())
	{
		cutAction->setEnabled(true);
		copyAction->setEnabled(true);
	}
	else
	{
		cutAction->setEnabled(false);
		copyAction->setEnabled(false);
	}

	if(appData->mainWindow->canPaste())
		pasteAction->setEnabled(true);
	else
		pasteAction->setEnabled(false);

	contextMenu->addAction(cutAction);
	contextMenu->addAction(copyAction);
	contextMenu->addAction(pasteAction);
	contextMenu->addSeparator();
	contextMenu->addAction(removeAction);
	contextMenu->addAction(moveAction);
	contextMenu->addAction(rotateAction);
}

void WorksheetScene::prepareOtherContextMenu()
{
	if(contextMenu == NULL)
	{
		contextMenu = new QMenu;
		prepareMenuActions();
	}
	contextMenu->clear();
	if(appData->mainWindow->canCopy())
	{
		cutAction->setEnabled(true);
		copyAction->setEnabled(true);
	}
	else
	{
		cutAction->setEnabled(false);
		copyAction->setEnabled(false);
	}

	if(appData->mainWindow->canPaste())
		pasteAction->setEnabled(true);
	else
		pasteAction->setEnabled(false);

	contextMenu->addAction(cutAction);
	contextMenu->addAction(copyAction);
	contextMenu->addAction(pasteAction);
}

void WorksheetScene::onEntityNamePos()
{
	QList<QGraphicsItem *> itemsList = selectedItems();
	if(itemsList.size() == 1)
	{
		QGraphicsItem *item = itemsList.at(0);
		if(item->type() == WorksheetItem_Entity)
		{
			EntityItem *entItem = (qgraphicsitem_cast<EntityItem *>(item));
			entItem->onEntityNamePos();
		}
	}
}

void WorksheetScene::onOptions()
{
	FormOptionsDialog optionsDialog(appData->mainWindow);
	optionsDialog.setCurrentOptionsTab(optionsDialog.Tab_DisplayOptions);
	optionsDialog.exec();
}

void WorksheetScene::onResize()
{
	QList<QGraphicsItem *> itemsList = selectedItems();
	if(itemsList.size() == 1)
	{
		QRectF currentRect;
		QSizeF newSize;
		QGraphicsItem *item = itemsList.at(0);
		if(item->type() == WorksheetItem_Object)
		{
			ObjectItem *objItem = (qgraphicsitem_cast<ObjectItem *>(item));
			newSize = objectManager->resizeObject(objItem);
		//	resizeObject(objItem);
			currentRect.setSize(newSize);

			objItem->recordAttributes();
			objItem->setRect(currentRect);
			//resizeObject(objItem, newSize, NULL);
			editObject(objItem, NULL);
		}
		else if(item->type() == WorksheetItem_Entity)
		{
			EntityItem *entItem = (qgraphicsitem_cast<EntityItem *>(item));
			newSize = entityManager->resizeEntity(entItem);
			//entItem->setRect(newRect);

			currentRect = entItem->rect();
			currentRect.setSize(newSize);

			entItem->recordAttributes();
			entItem->setRect(currentRect);
			//resizeEntity(entItem, newSize, NULL);
			editEntity(entItem, NULL);
		}
		update();
	}
}

void WorksheetScene::onMove()
{
	QList<QGraphicsItem *> itemsList = selectedItems();
	if(itemsList.size() == 1)
	{
		QGraphicsItem *item = itemsList.at(0);
		QPointF currentPos;
		if(item->type() == WorksheetItem_Object)
		{
			ObjectItem *objItem = (qgraphicsitem_cast<ObjectItem *>(item));
			//currentPos = moveObject(objItem);
			//objItem->setPos(currentPos);
			currentPos = objectManager->moveObject(objItem);

			objItem->recordAttributes();
			objItem->setPos(currentPos);
			//moveObject(objItem, currentPos, NULL);
			editObject(objItem, NULL);
		}
		else if(item->type() == WorksheetItem_Entity)
		{
			EntityItem *entItem = (qgraphicsitem_cast<EntityItem *>(item));
			currentPos = entityManager->moveEntity(entItem);
// 			currentPos = moveEntity(entItem);
// 			entItem->setPos(currentPos);

			entItem->recordAttributes();
			entItem->setPos(currentPos);
			//moveEntity(entItem, currentPos, NULL);
			editEntity(entItem, NULL);
		}
		else if(item->type() == WorksheetItem_Text)
		{
			TextItem *txtItem = (qgraphicsitem_cast<TextItem *>(item));
			//currentPos = moveText(txtItem);
			//txtItem->setPos(currentPos);
			currentPos = textManager->moveText(txtItem);
			txtItem->recordAttributes();
			txtItem->setPos(currentPos);
			moveText(txtItem, NULL);
		}
	}
}


void WorksheetScene::onRotate()
{
	QList<QGraphicsItem *> itemsList = selectedItems();
	if(itemsList.size() == 1)
	{
		QGraphicsItem *item = itemsList.at(0);
		double newAngle = 0;
		bool isOk = false;
		QWidget *viewWidget = NULL;
		if(item->type() == WorksheetItem_Object)
		{
			ObjectItem *objItem = (qgraphicsitem_cast<ObjectItem *>(item));
			if(views().count() > 0)
                viewWidget = reinterpret_cast<QWidget*>(views()[0]);

			//newAngle = FormInput::getDouble(viewWidget, "Rotate Object", appData->spelling.getColonText(Spl_Angle), objItem->getRotationAngle(), -359, 359, 1, &isOk);
			newAngle = objectManager->rotateObject(objItem);
			if(newAngle != 0)
			{
				newAngle += objItem->getRotationAngle();
				newAngle = fmod(newAngle, 360.0);

				objItem->recordAttributes();
				objItem->setRotationAngle(newAngle, false);
				//rotateObject(objItem, newAngle, NULL);
				editObject(objItem, NULL);
			}
		}
		else if(item->type() == WorksheetItem_Entity)
		{
			EntityItem *entItem = (qgraphicsitem_cast<EntityItem *>(item));
			if(views().count() > 0)
                viewWidget = reinterpret_cast<QWidget*>(views()[0]);

			//newAngle = FormInput::getDouble(viewWidget, "Rotate Entity", appData->spelling.getColonText(Spl_Angle), entItem->getRotationAngle(), -359, 359, 1, &isOk);
			newAngle = entityManager->rotateEntity(entItem);
			if(newAngle != 0)
			{
				newAngle += entItem->getRotationAngle();
				newAngle = fmod(newAngle, 360.0);

				entItem->recordAttributes();
				entItem->setRotationAngle(newAngle, false);
				if(viewWindowType == ViewWindowType_MainWindow)
				{
					entityManager->setEntityAuspiciousness(entItem);
				}

				//rotateEntity(entItem, newAngle, NULL);
				editEntity(entItem, NULL);
			}
		}
		else if(item->type() == WorksheetItem_Text)
		{
			TextItem *txtItem = (qgraphicsitem_cast<TextItem *>(item));

			if(views().count() > 0)
                viewWidget = reinterpret_cast<QWidget*>(views()[0]);

			newAngle = FormInput::getDouble(viewWidget, "Rotate Text", appData->spelling.getColonText(Spl_Angle), txtItem->getRotationAngle(), -359, 359, 1, &isOk);
			if(isOk)
				newAngle += txtItem->getRotationAngle();
			else
				newAngle = txtItem->getRotationAngle();

			newAngle = fmod(newAngle, 360.0);

			txtItem->recordAttributes();
			txtItem->setRotationAngle(newAngle, false);
			rotateText(txtItem, NULL);
		}
	}
}

void WorksheetScene::onFlipHorizontal()
{
	QList<QGraphicsItem *> itemsList = selectedItems();
	int itemsCount = itemsList.size();
	for(int i=0; i< itemsCount; i++)
	{
		QGraphicsItem *item = itemsList.at(i);
		if(item->type() == WorksheetItem_Object)
		{
			ObjectItem *objItem = (qgraphicsitem_cast<ObjectItem *>(item));
			objItem->recordAttributes();
			objItem->flipHorizontal();
			editObject(objItem, NULL);
		}
		else if(item->type() == WorksheetItem_Entity)
		{
			EntityItem *entItem = (qgraphicsitem_cast<EntityItem *>(item));
			entItem->recordAttributes();
			entItem->flipHorizontal();
			editEntity(entItem, NULL);
		}
	}
}

void WorksheetScene::onFlipVertical()
{
	QList<QGraphicsItem *> itemsList = selectedItems();
	int itemsCount = itemsList.size();
	for(int i=0; i< itemsCount; i++)
	{
		QGraphicsItem *item = itemsList.at(i);
		if(item->type() == WorksheetItem_Object)
		{
			ObjectItem *objItem = (qgraphicsitem_cast<ObjectItem *>(item));
			objItem->recordAttributes();
			objItem->flipVertical();
			editObject(objItem, NULL);
		}
		else if(item->type() == WorksheetItem_Entity)
		{
			EntityItem *entItem = (qgraphicsitem_cast<EntityItem *>(item));
			entItem->recordAttributes();
			entItem->flipVertical();
			editEntity(entItem, NULL);
		}
	}
}



/*
void WorksheetScene::setLineColor(const QColor &color)
{
	myLineColor = color;
	if (isItemChange(Arrow::Type)) {
	Arrow *item =
	qgraphicsitem_cast<Arrow *>(selectedItems().first());
	item->setColor(myLineColor);
	update();
	}
}

*/

void WorksheetScene::setTextColor(const QColor &color)
{
	myTextColor = color;
	foreach (QGraphicsItem *item, selectedItems()) 
	{
		if (item->type() == TextItem::Type)
		{
			//	TextItem *item =
			//		qgraphicsitem_cast<TextItem *>(selectedItems().first());
			((TextItem*)item)->setDefaultTextColor(myTextColor);
		}
	}
}

/*
void WorksheetScene::setItemColor(const QColor &color)
{
	//myItemColor = color;
	//if (isItemChange(DiagramItem::Type)) {
	//    DiagramItem *item =
	//        qgraphicsitem_cast<DiagramItem *>(selectedItems().first());
	//    item->setBrush(myItemColor);
	//}
}
*/

void WorksheetScene::setFont(const QFont &font)
{
	myFont = font;
	QUndoCommand *multipleDeleteCommand = new QUndoCommand;

	foreach (QGraphicsItem *item, selectedItems()) 
	{
		//if (item->type() == TextItem::Type)
		if (item->type() == WorksheetItem_Text)
		{
			//	TextItem *item =
			//	qgraphicsitem_cast<TextItem *>(selectedItems().first());

			//QString oldStr = (qgraphicsitem_cast<TextItem *>(item))->toHtml();

			QString textData = (qgraphicsitem_cast<TextItem *>(item))->toPlainText();
			(qgraphicsitem_cast<TextItem *>(item))->recordAttributes();

			(qgraphicsitem_cast<TextItem *>(item))->document()->clear();
			(qgraphicsitem_cast<TextItem *>(item))->setFont(myFont);
			(qgraphicsitem_cast<TextItem *>(item))->setFontPointSize(myFont.pointSizeF());
			(qgraphicsitem_cast<TextItem *>(item))->setPlainText(textData);

			textManager->setTextItemFont((qgraphicsitem_cast<TextItem *>(item)), layoutData->getActiveFloorNumber(), myFont);
			TextEditCommand *textEditCommand = new TextEditCommand (textManager, layoutData->getActiveFloorNumber(), (qgraphicsitem_cast<TextItem *>(item)), Command_ChangeText, multipleDeleteCommand);
			//QString newStr = (qgraphicsitem_cast<TextItem *>(item))->toHtml();
		}
	}
	if(multipleDeleteCommand->childCount() > 0)
		getUndoStack()->push(multipleDeleteCommand);
}


void WorksheetScene::setMode(const Mode &_mode)
{
	mode = _mode;
	itemType = 0;
}

void WorksheetScene::setMode(const Mode &_mode, const int &_itemType)
{
	mode = _mode;
	itemType = _itemType;
}


void WorksheetScene::editorLostFocus(TextItem *item)
{
	QTextCursor cursor = item->textCursor();
	cursor.clearSelection();
	item->setTextCursor(cursor);

	if (item->toPlainText().isEmpty()) 
	{
		//removeItem(item);
		QList<QGraphicsItem *> seletectedItemsList = selectedItems();
		clearSelection();
		item->setSelected(true);
		deleteSelectedItems();

		int previouslySelectedItemsCount = seletectedItemsList.size();
		for(int i=0; i<previouslySelectedItemsCount; i++)
		{
			if(seletectedItemsList.at(i) != item)
				seletectedItemsList[i]->setSelected(true);
		}
		//item->deleteLater();
	}
	else
	{
		int entitySeqNo = -1;
		if(item->parentItem()->type() == WorksheetItem_Entity)
			entitySeqNo = (qgraphicsitem_cast<EntityItem *>(item->parentItem()))->getItemSeqNo();

		QFont textItemFont = item->font();
		setTextItemText(entitySeqNo, item->getItemSeqNo(), item->toPlainText(), textItemFont.family(), /*textItemFont.pointSizeF()*/ item->getFontPointSize(), textItemFont.bold(), textItemFont.italic(), textItemFont.underline());
	}
}

void WorksheetScene::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
	if(viewWindowType == ViewWindowType_FullScreen)	//Don't do anything in full screen view
		return;

	if(objectName() == "PreviewWorksheetScene")
	{
		mouseEvent->accept();
		return;
	}

	if (mouseEvent->button() == Qt::LeftButton)
	{
		//QPointF cursorPos = mouseEvent->pos();	//Do not delete this
		QPointF scenePos = mouseEvent->scenePos();

		switch (mode) 
		{
		case InsertText:
			{
				clearSelection();
				//insertText(scenePos);
				TextAddCommand *textAddCommand = NULL;
				if(currentViewMode == ViewMode_Entity)
				{
					textAddCommand = new TextAddCommand(textManager, layoutData->getActiveFloorNumber(), entityModeEntity->getItemSeqNo(), mapToEntityModeEntity(scenePos));
					undoStack->push(textAddCommand);
				}
				else
				{
					textAddCommand = new TextAddCommand(textManager, layoutData->getActiveFloorNumber(), -1, mapToPlot(scenePos));
					undoStack->push(textAddCommand);
				}
				(qgraphicsitem_cast<TextItem *>(currentItem))->recordAttributes();
				emit textInserted(qgraphicsitem_cast<TextItem *>(currentItem));
			}
			break;

		case InsertLine:
			{
				clearSelection();
				//insertLine(scenePos);
				LineAddCommand *lineAddCommand = NULL;
				if(currentViewMode == ViewMode_Entity)
				{
					lineAddCommand = new LineAddCommand(lineManager, layoutData->getActiveFloorNumber(), entityModeEntity->getItemSeqNo(), mapToEntityModeEntity(scenePos));
					undoStack->push(lineAddCommand);
				}
				else
				{
					lineAddCommand = new LineAddCommand(lineManager, layoutData->getActiveFloorNumber(), -1, mapToPlot(scenePos));
					undoStack->push(lineAddCommand);
				}

				(qgraphicsitem_cast<LineItem *>(currentItem))->recordAttributes();
				emit lineInserted(qgraphicsitem_cast<LineItem *>(currentItem));
			}
			break;

		case InsertEntity:
			{
				clearSelection();
				//insertEntity(scenePos);
				EntityAddCommand *entityAddCommand = new EntityAddCommand(entityManager, layoutData->getActiveFloorNumber(), itemType, scenePos, viewWindowType);
				undoStack->push(entityAddCommand);
				(qgraphicsitem_cast<EntityItem *>(currentItem))->recordAttributes();
				emit entityInserted(qgraphicsitem_cast<EntityItem *>(currentItem));
				appData->mainWindow->layoutDataHasBeenModified();
			}
			break;

		case InsertObject:
			{
				clearSelection();
				//insertObject(scenePos);
				ObjectAddCommand *objectAddCommand = new ObjectAddCommand(objectManager, layoutData->getActiveFloorNumber(), entityModeEntity->getItemSeqNo(), itemType, mapToEntityModeEntity(scenePos), viewWindowType);
				undoStack->push(objectAddCommand);

				(qgraphicsitem_cast<ObjectItem *>(currentItem))->recordAttributes();
				appData->mainWindow->layoutDataHasBeenModified();
/*
									QSizeF objDefaultSize ;
									int itemType = -1;
									if(currentItem->type() == WorksheetItem_Line)
										itemType = MiscItem_Line;
									else
										itemType = qgraphicsitem_cast<ObjectItem *>(currentItem)->getItemType();
									if(itemType > MiscItem_None)	//If item is Line / Circle / Rectangle
									{
										if(itemType == MiscItem_Circle || itemType == MiscItem_Rectangle)
										{
											objDefaultSize = QSizeF(10,10);
										}
										else if(itemType == MiscItem_Line)
											objDefaultSize = QSizeF(10,1);
									}
									else
										objDefaultSize = appData->vaastuRules().objects.getData(qgraphicsitem_cast<ObjectItem *>(currentItem)->getItemType()).getDefaultSize();
					
									QRectF objRect(0, 0, objDefaultSize.width(), objDefaultSize.height());
									if(currentItem->type() == WorksheetItem_Object)
										objRect = appData->mapRectFromInch(objRect,plot->getPixelPerInch());
					
									bool isObjectOutOfEntity = false;
									QPointF newPosIfObjIsOutOfEntity = currentItem->pos();
									if(currentItem->parentItem()->boundingRect().size().width() < objRect.width())
									{
										objRect.setWidth(currentItem->parentItem()->boundingRect().size().width());
										isObjectOutOfEntity = true;
										newPosIfObjIsOutOfEntity.setX(0);
									}
									if(currentItem->parentItem()->boundingRect().size().height() < objRect.height())
									{
										objRect.setHeight(currentItem->parentItem()->boundingRect().size().height());
										isObjectOutOfEntity = true;
										newPosIfObjIsOutOfEntity.setY(0);
									}
									if(currentItem->type() == WorksheetItem_Line)
									{
										if(isObjectOutOfEntity == true)
											qgraphicsitem_cast<LineItem *>(currentItem)->setLine(newPosIfObjIsOutOfEntity.x(), newPosIfObjIsOutOfEntity.y(), newPosIfObjIsOutOfEntity.x() + objRect.width(), newPosIfObjIsOutOfEntity.y() + objRect.height());
										else
											qgraphicsitem_cast<LineItem *>(currentItem)->setLine(currentItem->pos().x(), currentItem->pos().y(), currentItem->pos().x() + objRect.width(), currentItem->pos().y() + objRect.height());
									}
									else
										qgraphicsitem_cast<ObjectItem *>(currentItem)->setRect(objRect);
					
									if(isObjectOutOfEntity == true && currentItem->type() == WorksheetItem_Object)
										qgraphicsitem_cast<ObjectItem *>(currentItem)->setPos(newPosIfObjIsOutOfEntity);*/
					

				/*
				ObjectData objData;
				objData.setSequenceNo(layoutData->getNextItemSequenceNo());
				if(currentItem->type() == WorksheetItem_Line)
				{
					qgraphicsitem_cast<LineItem *>(currentItem)->setItemSeqNo(objData.getSequenceNo());
					objData.setObjectType(qgraphicsitem_cast<LineItem *>(currentItem)->getItemType());
				}
				else
				{
					qgraphicsitem_cast<ObjectItem *>(currentItem)->setItemSeqNo(objData.getSequenceNo());
					objData.setObjectType(qgraphicsitem_cast<ObjectItem *>(currentItem)->getItemType());
				}
				objData.setSize(currentItem->boundingRect().size());
				objData.setPos(currentItem->pos());

// 				QSizeF objRotatedSize = qgraphicsitem_cast<ObjectItem *>(currentItem)->mapRectToParent(qgraphicsitem_cast<ObjectItem *>(currentItem)->rect()).size();
// 				QPointF objRotatedPos = currentItem->mapToParent(currentItem->pos()); 
// 				objData.setRotatedSize(objRotatedSize);
// 				objData.setRotatedPos(objRotatedPos);

				objData.setZValue(currentItem->zValue());
				if(currentItem->type() == WorksheetItem_Line)
					objData.setAngle(qgraphicsitem_cast<LineItem *>(currentItem)->getRotationAngle());
				else
					objData.setAngle(qgraphicsitem_cast<ObjectItem *>(currentItem)->getRotationAngle());
				int parentEntitySeqNo = entityModeEntity->getItemSeqNo();
				EntityData &entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities[layoutData->floors[layoutData->getActiveFloorIndex()].entities.getIndexFromSeqNo(parentEntitySeqNo)];
				entData.objects.appendData(objData);
				*/
				if(currentItem->type() == WorksheetItem_Line)
 					emit objectInserted(NULL);
 				else
					emit objectInserted(qgraphicsitem_cast<ObjectItem *>(currentItem));

			}
			break;

		case MoveItem:
			{
				QList<QGraphicsItem *> allSelectedItems = selectedItems();
			//	QUndoCommand *multipleCommands = new QUndoCommand;
#ifdef QT4
                QGraphicsItem *itemAtMousePos = itemAt(mouseEvent->scenePos());
#else
                QGraphicsView *view = views()[0];
                QGraphicsItem *itemAtMousePos = itemAt(mouseEvent->scenePos(), view->transform());
#endif
				if(itemAtMousePos != NULL && currentViewMode == ViewMode_Plot && itemAtMousePos->parentItem() != plot)
					itemAtMousePos = itemAtMousePos->parentItem();

				if(allSelectedItems.count() == 0 && itemAtMousePos != NULL)
				{
					allSelectedItems.append(itemAtMousePos);
				}
				else
				{
					//if(event->modifiers() == (Qt::ControlModifier | Qt::ShiftModifier))
					Qt::KeyboardModifiers kbModifiers = mouseEvent->modifiers();
					if(kbModifiers == Qt::ControlModifier || kbModifiers == Qt::ShiftModifier || kbModifiers == (Qt::ControlModifier | Qt::ShiftModifier))
					{
						if(itemAtMousePos != NULL)
						{
							if(allSelectedItems.contains(itemAtMousePos) == false)
								allSelectedItems.append(itemAtMousePos);
						}
					}
					else
					{
						if(itemAtMousePos != NULL)
						{
							if(allSelectedItems.contains(itemAtMousePos) == false)
							{
								allSelectedItems.clear();
								allSelectedItems.append(itemAtMousePos);
							}
						}
						else
							allSelectedItems.clear();
					}
				}
				foreach (QGraphicsItem *item, allSelectedItems)
				{
					if(item->type() == WorksheetItem_Entity)
					{
						EntityItem *entItem = qgraphicsitem_cast<EntityItem *>(item);
						entItem->recordAttributes();
						entItem->setState(State_Moving);
					}
					else if(item->type() == WorksheetItem_Object)
					{
						ObjectItem *objItem = qgraphicsitem_cast<ObjectItem *>(item);
						objItem->recordAttributes();
						if(objItem->flags() & QGraphicsItem::ItemIsMovable)
							objItem->setState(State_Moving);
					}
					else if(item->type() == WorksheetItem_Text)
					{
						TextItem *txtItem = qgraphicsitem_cast<TextItem *>(item);
						txtItem->recordAttributes();
						if(txtItem->flags() & QGraphicsItem::ItemIsMovable)
							txtItem->setState(State_Moving);
					}
					else if(item->type() == WorksheetItem_Line)
					{
						LineItem *lineItem = qgraphicsitem_cast<LineItem *>(item);
						lineItem->recordAttributes();
						if(lineItem->flags() & QGraphicsItem::ItemIsMovable)
							lineItem->setState(State_Moving);
					}
				}
			}
			break;

		default:
			;
		}
	}
	QGraphicsScene::mousePressEvent(mouseEvent);
}

void WorksheetScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
	if(mode == MoveItem)
	{
		QList<QGraphicsItem *> allSelectedItems = selectedItems();
		QUndoCommand *multipleCommands = new QUndoCommand;
		foreach (QGraphicsItem *item, allSelectedItems)
		{
			if(item->type() == WorksheetItem_Entity)
			{
				EntityItem *entItem = qgraphicsitem_cast<EntityItem *>(item);
				ItemState itemCurrentState = entItem->getCurrentState();
				if(itemCurrentState == State_Moving)
				{
					//moveEntity(entItem, entItem->pos(), multipleCommands);
					editEntity(entItem, multipleCommands);
				}
				else if(itemCurrentState == State_Resizing)
				{
					//resizeEntity(entItem, entItem->rect().size(), multipleCommands);
					editEntity(entItem, multipleCommands);
				}
				else if(itemCurrentState == State_Rotating)
				{
					//rotateEntity(entItem, entItem->getRotationAngle(), multipleCommands);
					editEntity(entItem, multipleCommands);
				}
				entItem->resetStateToIdle();
			}
			else if(item->type() == WorksheetItem_Object)
			{
				ObjectItem *objItem = qgraphicsitem_cast<ObjectItem *>(item);
				ItemState itemCurrentState = objItem->getCurrentState();
				if(itemCurrentState == State_Moving)
				{
					//moveObject(objItem, objItem->pos(), multipleCommands);
					editObject(objItem, multipleCommands);
				}
				else if(itemCurrentState == State_Resizing)
				{
					//resizeObject(objItem, objItem->rect().size(), multipleCommands);
					editObject(objItem, multipleCommands);
				}
				else if(itemCurrentState == State_Rotating)
				{
					//rotateObject(objItem, objItem->getRotationAngle(), multipleCommands);
					editObject(objItem, multipleCommands);
				}
				objItem->resetStateToIdle();
			}
			else if(item->type() == WorksheetItem_Text)
			{
				TextItem *txtItem = qgraphicsitem_cast<TextItem *>(item);
				ItemState itemCurrentState = txtItem->getCurrentState();
				if(itemCurrentState == State_Moving)
				{
					moveText(txtItem, multipleCommands);
				}
				txtItem->resetStateToIdle();
			}
			else if(item->type() == WorksheetItem_Line)
			{
				LineItem *lineItem = qgraphicsitem_cast<LineItem *>(item);
				ItemState itemCurrentState = lineItem->getCurrentState();
				if(itemCurrentState == State_Moving)
				{
					moveLine(lineItem, lineItem->pos(), multipleCommands);
				}
				else if(itemCurrentState == State_Resizing)
				{
					resizeLine(lineItem, lineItem->line(), multipleCommands);
				}
				lineItem->resetStateToIdle();
			}
		}

		if(multipleCommands->childCount() > 0)
			getUndoStack()->push(multipleCommands);
	}
	QGraphicsScene::mouseReleaseEvent(mouseEvent);
}

/* //Moved to Entity Manager

void WorksheetScene::setEntityItemGeometry(const int &seqNo, const QPointF &entPos, const QSizeF &entSize, const double &entZValue, const double &entRotationAngle, const QPointF &entNamePos)
{
	int secSuccess;	//For successful calculation it must be zero.

#ifdef Feature_SW_SECURITY
	secSuccess = appData->dayOfYearForSha1 - appData->currentDayOfYear;	//If security check is pass, then this should be zero.
	secSuccess += appData->sumOfChksum2 - appData->sumOfChksum1;	//If security check is pass, then this should be zero.
#else
	secSuccess = 0;
#endif

	VV_ASSERT(secSuccess == 0);

	EntityData entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(seqNo);

	int multiplyer = QTime::currentTime().msec() % 10 + 1;
	QPointF newSecurePos = QPointF((multiplyer * secSuccess ) + entPos.x() + secSuccess, (multiplyer * secSuccess ) + entPos.y() - secSuccess);
	QSizeF newSecureSize = QSizeF(secSuccess + entSize.width() + (secSuccess * multiplyer), secSuccess + entSize.height() + (secSuccess * multiplyer));

	int entId = entData.getEntityType();
	entId -= (int)(secSuccess * 7.937);

	if(entId <= 0 && secSuccess)
		entId = 67 - (multiplyer * 2);

	entData.setEntityType(entId);

	entData.setPos(newSecurePos);
	entData.setSize(newSecureSize);
	entData.setZValue((secSuccess * multiplyer) + entZValue - (secSuccess * 1000));
	entData.setAngle(entRotationAngle);
	entData.setEntityNamePos(entNamePos);
	layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);
}
*/

/* Moved to ObjectManager

void WorksheetScene::setObjectItemGeometry(const int &entSeqNo, const int &objSeqNo, const QPointF &objPos, const QSizeF &objSize, const double &objZValue, const double &objRotationAngle)
{
	LogDebug("Setting Object item Geometry, Obj pos= " + posStr(objPos) + " , Obj size= " + sizeStr(objSize) + " Angle= " + QString::number(objRotationAngle));

	EntityData entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(entSeqNo);
	ObjectData objData = entData.objects.getData(objSeqNo);
	
	int secSuccess;	//For successful calculation it must be zero.

#ifdef Feature_SW_SECURITY
	secSuccess = KEYVALUE_A_11+KEYVALUE_B_7+KEYVALUE_C_12+
		KEYVALUE_D_1+KEYVALUE_E_0+KEYVALUE_F_14+
		KEYVALUE_G_min3+KEYVALUE_H_4-11-7-12-1-0-14-(-3)-4;	//If security check is pass, then this should be zero.

	secSuccess += appData->sec_sysID - appData->gaaf_sysID;	//If security check is pass, then this should be zero.

#else
	secSuccess = 0;
#endif

	VV_ASSERT(secSuccess == 0);

	int multiplyer = QTime::currentTime().msec() % 10 + 1;
	QPointF newSecurePos = QPointF((multiplyer * secSuccess ) + objPos.x() + secSuccess, (multiplyer * secSuccess ) + objPos.y() - secSuccess);
	QSizeF newSecureSize = QSizeF(secSuccess + objSize.width() + (secSuccess * multiplyer), secSuccess + objSize.height() + (secSuccess * multiplyer));

	int objId = objData.getObjectType();
	objId -= (int)(secSuccess * 13.15);

	if(objId <= 0 && secSuccess)
		objId = 147 - (multiplyer * 2);

	objData.setObjectType((unsigned int)objId);


	objData.setPos(newSecurePos);
	objData.setSize(newSecureSize);

	qsrand(multiplyer);
	multiplyer *= qrand();

	objData.setZValue((secSuccess * multiplyer) + objZValue - (secSuccess * 10000));
	objData.setAngle(objRotationAngle + (secSuccess * multiplyer));
	entData.objects.updateData(objData);
	layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);
}
*/


/* Moved to Entity Manager
void WorksheetScene::setEntityItemFlips(const int &entSeqNo, const bool &horFlip, const bool &verFlip)
{
	EntityData entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(entSeqNo);
	entData.setHorizontalFlip(horFlip);
	entData.setVerticalFlip(verFlip);
	layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);
}
*/

/* Moved to Object Manager
void WorksheetScene::setObjectItemFlips(const int &entSeqNo, const int &objSeqNo, const bool &horFlip, const bool &verFlip)
{
	EntityData entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(entSeqNo);
	ObjectData objData = entData.objects.getData(objSeqNo);
	objData.setHorizontalFlip(horFlip);
	objData.setVerticalFlip(verFlip);
	entData.objects.updateData(objData);
	layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);
}
*/

void WorksheetScene::setTextItemText( const int &entSeqNo, const int &txtSeqNo, const QString &txtString, const QString &fontName, const double &fontSize, const bool &bold, const bool &italic, const bool &underline )
{
	/*
	EntityData entData;
		TextData textData;
		if(entSeqNo >= 0)
		{
			entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(entSeqNo);
			textData = entData.texts.getData(txtSeqNo);
		}
		else
		{
			textData = layoutData->floors[layoutData->getActiveFloorIndex()].texts.getData(txtSeqNo);
		}
		textData.setText(txtString);
		textData.setFontName(fontName);
		textData.setFontSize(fontSize);
		textData.setBold(bold);
		textData.setItalic(italic);
		textData.setUnderline(underline);
		if(entSeqNo >= 0)
		{
			entData.texts.updateData(textData);
			layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);	
		}
		else
		{
			layoutData->floors[layoutData->getActiveFloorIndex()].texts.updateData(textData);	
		}*/
	
	textManager->setTextItemText(layoutData->getActiveFloorNumber(), entSeqNo, txtSeqNo, txtString, fontName, fontSize, bold, italic, underline);
	TextItem *txtItem = getTextItem(entSeqNo, txtSeqNo);
	if(txtItem != NULL)
	{
		if(txtItem->getPrevText() != txtString)
		{
			TextEditCommand *textEditCommand = new TextEditCommand (textManager, layoutData->getActiveFloorNumber(), txtItem, Command_ChangeText, NULL);
			getUndoStack()->push(textEditCommand);
		}
	}
}

void WorksheetScene::setTextItemGeometry(const int &entSeqNo, const int &txtSeqNo, const QPointF &txtPos, const QSizeF &txtSize, const double &txtZValue, const double &txtRotationAngle)
{
	EntityData entData;
	TextData textData;
	if(entSeqNo >= 0)
	{
		entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(entSeqNo);
		textData = entData.texts.getData(txtSeqNo);
	}
	else
	{
		textData = layoutData->floors[layoutData->getActiveFloorIndex()].texts.getData(txtSeqNo);
	}
	textData.setPos(txtPos);
	textData.setSize(txtSize);
	
	textData.setZValue(txtZValue);
	textData.setAngle(txtRotationAngle);

	if(entSeqNo >= 0)
	{
		entData.texts.updateData(textData);
		layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);	
	}
	else
	{
		layoutData->floors[layoutData->getActiveFloorIndex()].texts.updateData(textData);	
	}
	//appData->mainWindow->layoutDataHasBeenModified();
}

void WorksheetScene::setLineItemGeometry(const int &entSeqNo, const int &lineSeqNo, const QPointF &linePos, const QLineF &line, const double &lineZValue, const double &lineRotationAngle)
{
	EntityData entData;
	LineData lineData;
	if(entSeqNo >= 0)
	{
		entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(entSeqNo);
		lineData = entData.lines.getData(lineSeqNo);
	}
	else
	{	
		lineData = layoutData->floors[layoutData->getActiveFloorIndex()].lines.getData(lineSeqNo);
	}
	
	lineData.setPos(linePos);
	lineData.setLine(line);

	lineData.setZValue(lineZValue);
	lineData.setAngle(lineRotationAngle);
	if(entSeqNo >= 0)
	{
		entData.lines.updateData(lineData);
		layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);	
	}
	else
	{
		FloorLayout &floorLayout = layoutData->floors[layoutData->getActiveFloorIndex()];
		floorLayout.lines.updateData(lineData);
	}
	//appData->mainWindow->layoutDataHasBeenModified();
}


void WorksheetScene::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
	QPointF curPos = mouseEvent->scenePos();
	bool isOutOfBoundry = false;
	if(currentViewMode == ViewMode_Plot)
	{
		QRectF plotBoundingRect = plot->boundingRect();
		curPos = mapToPlot(curPos);
		if(curPos.x() < 0 || curPos.y() < 0 || curPos.x() > plotBoundingRect.width() || curPos.y() > plotBoundingRect.height())
            isOutOfBoundry = true;
	}
 	else
	{
		QRectF entityBoundingRect = entityModeEntity->boundingRect();
		curPos = mapToEntityModeEntity(curPos);
		if(curPos.x() < 0 || curPos.y() < 0 || curPos.x() > entityBoundingRect.width() || curPos.y() > entityBoundingRect.height())
			isOutOfBoundry = true;
	}

        if(viewWindowType != ViewWindowType_Preview)
        {
            curPos = appData->mapPosToInch(curPos, plot->getPixelPerInch());
            appData->mainWindow->currentPositionChanged(curPos, isOutOfBoundry);
        }
        QGraphicsScene::mouseMoveEvent(mouseEvent);
}


void WorksheetScene::contextMenuEvent(QGraphicsSceneContextMenuEvent * contextEvent)
{
	if(viewWindowType == ViewWindowType_FullScreen || viewWindowType == ViewWindowType_Preview)
	{
		contextEvent->accept();
		//QObject *senderObject = sender();

		return;
	}

	QPoint pos = QCursor::pos();

	QList<QGraphicsItem *> itemsList = items(contextEvent->scenePos());
//	if(itemsList.count() == 1)
	QGraphicsItem *item = NULL;
	int itemsCount = itemsList.count();
	for(int i=0; i<itemsCount; i++)
	{
		if(itemsList.at(i)->flags() & QGraphicsItem::ItemIsSelectable)
		{
			item = itemsList.at(i);
			break;
		}
	}
	
	
//	QGraphicsItem *item = itemAt(contextEvent->scenePos());
	if(item != NULL)
	{
		clearSelection();
		//itemsList.at(0)->setSelected(true);
		item->setSelected(true);
		//switch(itemsList.at(0)->type())
		switch(item->type())
		{
		case WorksheetItem_Entity:
			{
				bool canFlip = !appData->vaastuRules().entities.getData(((EntityItem*)item)->getItemType()).getAllowEntityMode();
				prepareEntityContextMenu(canFlip);
				contextMenu->popup(pos);
			}
			break;
		case WorksheetItem_Object:
			prepareObjectContextMenu();
			contextMenu->popup(pos);
			break;
		case WorksheetItem_Text:
			prepareTextContextMenu();
			contextMenu->popup(pos);
			break;
		}
	}
 	else
	{
		prepareOtherContextMenu();
		contextMenu->popup(pos);
	}
}

void WorksheetScene::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * mouseEvent)
{
	if(viewWindowType == ViewWindowType_FullScreen || objectName() == "PreviewWorksheetScene")
	{
		mouseEvent->accept();
		return;
	}

	QGraphicsScene::mouseDoubleClickEvent(mouseEvent);
}


void WorksheetScene::helpEvent(QGraphicsSceneHelpEvent * helpEvent)
{
#ifdef QT4
    QGraphicsItem *item = itemAt(helpEvent->scenePos());
#else
    QGraphicsItem *item = itemAt(helpEvent->scenePos(), views().at(0)->transform());
#endif

	if(item != NULL)
	{
		if(item->type() == WorksheetItem_Entity)
		{
			EntityItem *entItem = ((EntityItem*)item);
			if(entItem->getItemType() < MiscItem_None)
				item->setToolTip(appData->getSystemTipText(appData->vaastuRules().entities.getData(entItem->getItemType()).getToolTip()));
			else
			{
				if(entItem->getItemType() == MiscItem_Line)
					item->setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Line)));
				else if(entItem->getItemType() == MiscItem_Rectangle)
					item->setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Rectangle)));
				else if(entItem->getItemType() == MiscItem_Circle)
					item->setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Ellipse)));
				else if(entItem->getItemType() == MiscItem_Text)
					item->setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Text)));
			}
		}
		else if(item->type() == WorksheetItem_Object)
		{
			ObjectItem *objItem = (ObjectItem*)item;
			if(objItem->getItemType() < MiscItem_None)
				item->setToolTip(appData->getSystemTipText(appData->vaastuRules().objects.getData(objItem->getItemType()).getToolTip()));
			else
			{
				if(objItem->getItemType() == MiscItem_Line)
					item->setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Line)));
				else if(objItem->getItemType() == MiscItem_Rectangle)
					item->setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Rectangle)));
				else if(objItem->getItemType() == MiscItem_Circle)
					item->setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Ellipse)));
				else if(objItem->getItemType() == MiscItem_Text)
					item->setToolTip(appData->getSystemTipText(appData->spelling.getText(Spl_Text)));
			}
		}
	}

	QGraphicsScene::helpEvent(helpEvent);
}



bool WorksheetScene::isItemChange(int type)
{
	foreach (QGraphicsItem *item, selectedItems()) 
	{
		if (item->type() == type)
			return true;
	}
	return false;
}
//! [14]

PlotItem * WorksheetScene::getPlot() const
{
	return plot;
}

/*
//itemPos is item's position in scene
void WorksheetScene::insertText(const QPointF &itemPos)
{
	TextItem *textItem;
	if(currentViewMode == ViewMode_Entity && entityModeEntity != NULL)
		textItem = new TextItem(entityModeEntity, currentViewMode);
	else
		textItem = new TextItem(plot, currentViewMode);

	textItem->setPlainText("Text");
	textItem->setFont(myFont);
	textItem->setFontPointSize(textItem->font().pointSizeF());
	textItem->setDefaultTextColor(myTextColor);
	
	
	//textItem->setPos(mapToPlot(itemPos));
	if(currentViewMode == ViewMode_Plot)
		textItem->setPos(mapToPlot(itemPos));
	else
		textItem->setPos(mapToEntityModeEntity(itemPos));



	connect(textItem, SIGNAL(lostFocus(TextItem *)), this, SLOT(editorLostFocus(TextItem *)));
	connect(textItem, SIGNAL(selectedChange(QGraphicsItem *)),this, SIGNAL(textSelected(QGraphicsItem *)));
	addItem(textItem);
	currentItem = textItem;

	TextData txtData;
	txtData.setText(textItem->toPlainText());
	txtData.setFontName(textItem->font().family());
	//txtData.setFontSize(textItem->font().pointSizeF());
	txtData.setFontSize(textItem->getFontPointSize());
	txtData.setBold(textItem->font().bold());
	txtData.setItalic(textItem->font().italic());
	txtData.setUnderline(textItem->font().underline());
	txtData.setPos(textItem->pos());
	txtData.setAngle(textItem->getRotationAngle());
	txtData.setSize(QSizeF(textItem->textWidth(),-1));
	//txtData.setSize(textItem->boundingRect().size());
	txtData.setSequenceNo(layoutData->getNextItemSequenceNo());
	textItem->setItemSeqNo(txtData.getSequenceNo());
	txtData.setZValue(textItem->zValue());

	if(currentViewMode == ViewMode_Entity && entityModeEntity != NULL)
	{
		int parentEntitySeqNo = entityModeEntity->getItemSeqNo();
		EntityData &entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities[layoutData->floors[layoutData->getActiveFloorIndex()].entities.getIndexFromSeqNo(parentEntitySeqNo)];
		entData.texts.appendData(txtData);
	}
	else
	{
		layoutData->floors[layoutData->getActiveFloorIndex()].texts.appendData(txtData);
	}
}
*/

/* Moved to EntityManager
//itemPos is item's position in scene
void WorksheetScene::insertEntity(const QPointF &itemPos)
{
	if(currentViewMode == ViewMode_Plot)
	{
		EntityItem *entityItem = new EntityItem(viewWindowType, plot);
		entityItem->setItemType(itemType);
		//addItem(entityItem);	//Nitin 29 Apr 2010
		currentItem = entityItem;
		connect(entityItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
		connect(entityItem, SIGNAL(viewModeChanged(int)), this, SLOT(viewModeChanged(int)));
		connect(entityItem, SIGNAL(itemRotated(const double &)), this, SIGNAL(entityRotated(const double &)));
		connect(entityItem, SIGNAL(itemFlipped(const bool &, const bool &)), this, SIGNAL(entityFlipped(const bool &, const bool &)));

		EntityData entData;
		entData.setSequenceNo(layoutData->getNextItemSequenceNo());
		qgraphicsitem_cast<EntityItem *>(currentItem)->setItemSeqNo(entData.getSequenceNo());
		entData.setEntityType(qgraphicsitem_cast<EntityItem *>(currentItem)->getItemType());
		entData.setSize(currentItem->boundingRect().size());
		//entData.setPos(currentItem->pos());
		entData.setPos(mapToPlot(itemPos));
		entData.setZValue(currentItem->zValue());
		layoutData->floors[layoutData->getActiveFloorIndex()].entities.appendData(entData);
		entityItem->setPos(mapToPlot(itemPos));

		emit entityInserted(qgraphicsitem_cast<EntityItem *>(currentItem));
	}
}
*/

void WorksheetScene::insertEntity(const QRectF& itemRect, const int &itemType, const double &angle, const bool &horFlip, const bool &verFlip)
{
	EntityItem *entityItem = new EntityItem(viewWindowType, plot);
	entityItem->setItemType(itemType);
	//addItem(entityItem);	//Nitin 29 Apr 2010
	currentItem = entityItem;
	connect(entityItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
	connect(entityItem, SIGNAL(itemRotated(const double &)), this, SIGNAL(entityRotated(const double &)));
	connect(entityItem, SIGNAL(itemFlipped(const bool &, const bool &)), this, SIGNAL(entityFlipped(const bool &, const bool &)));


	if(viewWindowType != ViewWindowType_Preview)
		connect(entityItem, SIGNAL(viewModeChanged(int)), this, SLOT(viewModeChanged(int)));
	entityItem->setPos(itemRect.topLeft());

	LogDebug("Inserting enitity for Entity mode with rect: " + rectStr(itemRect) + "  Entity type: " + QString::number(itemType) + VIEWWINSTR);
	//Prashant
	//entityItem->setItemType(itemType);

	QRectF newRect = itemRect;
	newRect.moveTopLeft(QPointF(0,0));
	entityItem->setRect(newRect);
	QPointF centerPoint(newRect.width()/2, newRect.height()/2);
	//objectItem->setTransform(QTransform().translate(centerPoint.x(), centerPoint.y()).rotate(angle).translate(-centerPoint.x(), -centerPoint.y()));
	entityItem->setRotationAngle(angle, true);
	entityItem->flipItem(horFlip, verFlip);

	setCurrentItemGeometry(itemRect);
	//
//	entityItem->
}

/*	//Moved to ObjectManager
//itemPos is item's position in scene
void WorksheetScene::insertObject(const QPointF &itemPos)
{
	if(itemType == MiscItem_Line)
		insertLine(itemPos);
	else
	{
		ObjectItem *objectItem = NULL;
		if(currentViewMode == ViewMode_Plot)
		{
			//		ASSERT(currentItem == NULL);
			if(currentItem != NULL && currentItem->type() == WorksheetItem_Entity )
				objectItem = new ObjectItem(currentItem, currentViewMode, viewWindowType);
		}
		else
		{
			//ASSERT(entityModeEntity == NULL);
			objectItem = new ObjectItem(entityModeEntity, currentViewMode, viewWindowType);
		}

		if(objectItem)
		{
			objectItem->setItemType(itemType);
		
			//addItem(objectItem);	//Nitin 29 Apr 2010
			currentItem = objectItem;
			connect(objectItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
			connect(objectItem, SIGNAL(itemRotated(const double &)), this, SIGNAL(objectRotated(const double &)));
			connect(objectItem, SIGNAL(itemFlipped(const bool &, const bool &)), this, SIGNAL(objectFlipped(const bool &, const bool &)));

			//connect(objectItem, SIGNAL(viewModeChanged(int)), this, SLOT(viewModeChanged(int)));

			if(currentViewMode == ViewMode_Plot)
				objectItem->setPos(mapToPlot(itemPos));
			else
				objectItem->setPos(mapToEntityModeEntity(itemPos));

			//		objectItem->setSize(50,50);

			//update();
			//updateItem()
			//		invalidate(sceneRect());
			//	objectItem->update();
		}

	}
}
*/

//Prashant
void WorksheetScene::insertObject(const QRectF& itemRect, const double &angle, const bool &horFlip, const bool &verFlip)
{
	//Prashant
	QString objName = this->objectName();
	ObjectItem *objectItem = NULL;
	if(currentViewMode == ViewMode_Plot)
	{
		if(currentItem != NULL && currentItem->type() == WorksheetItem_Entity )
			objectItem = new ObjectItem(currentItem, currentViewMode, viewWindowType);
	}
	else
	{
		if(entityModeEntity != NULL && entityModeEntity->type() == WorksheetItem_Entity )
			objectItem = new ObjectItem(entityModeEntity, currentViewMode, viewWindowType);
	}

	if(objectItem)
	{
		objectItem->setItemType(itemType);
		//addItem(objectItem);	//Nitin 29 Apr 2010
		currentItem = objectItem;
		connect(objectItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
		connect(objectItem, SIGNAL(itemRotated(const double &)), this, SIGNAL(objectRotated(const double &)));
		connect(objectItem, SIGNAL(itemFlipped(const bool &, const bool &)), this, SIGNAL(objectFlipped(const bool &, const bool &)));

		//connect(objectItem, SIGNAL(viewModeChanged(int)), this, SLOT(viewModeChanged(int)));

/*
		if(currentViewMode == ViewMode_Plot)
			objectItem->setPos(mapToPlot(itemRect.topLeft()));
		else
			objectItem->setPos(mapToEntityModeEntity(itemRect.topLeft()));
*/
		QRectF newRect = itemRect;
		newRect.moveTopLeft(QPointF(0,0));

		objectItem->setRect(newRect);
		//setCurrentObjectAngle(angle);
		QPointF centerPoint(newRect.width()/2, newRect.height()/2);
		//objectItem->setTransform(QTransform().translate(centerPoint.x(), centerPoint.y()).rotate(angle).translate(-centerPoint.x(), -centerPoint.y()));
		objectItem->setRotationAngle(angle, true);
		objectItem->flipItem(horFlip, verFlip);

		LogDebug("Inserting Object with rect: " + rectStr(itemRect) + " Object type: " + QString::number(itemType) + VIEWWINSTR);
		setCurrentItemGeometry(itemRect);

	}
}


/* //Moved To LineManager
//itemPos is item's position in scene
void WorksheetScene::insertLine(const QPointF &itemPos)
{
	LineItem *lineItem = NULL;
	
	if(currentViewMode == ViewMode_Entity && entityModeEntity != NULL)
	{
		lineItem = new LineItem(entityModeEntity, currentViewMode);
	}
	else
	{
		lineItem = new LineItem(plot, currentViewMode);
	}


	if(lineItem)
	{
		connect(lineItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));

		if(currentViewMode == ViewMode_Plot)
			lineItem->setPos(mapToPlot(itemPos));
		else
			lineItem->setPos(mapToEntityModeEntity(itemPos));

		addItem(lineItem);
		currentItem = lineItem;

		LineData lineData;
		lineData.setPos(lineItem->pos());
		lineData.setLine(lineItem->line());
		lineData.setSequenceNo(layoutData->getNextItemSequenceNo());
		lineItem->setItemSeqNo(lineData.getSequenceNo());
		lineData.setZValue(currentItem->zValue());

		if(currentViewMode == ViewMode_Entity && entityModeEntity != NULL)
		{
			int parentEntitySeqNo = entityModeEntity->getItemSeqNo();
			EntityData &entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities[layoutData->floors[layoutData->getActiveFloorIndex()].entities.getIndexFromSeqNo(parentEntitySeqNo)];
			entData.lines.appendData(lineData);
		}
		else
		{
			FloorLayout &floorLayout = layoutData->floors[layoutData->getActiveFloorIndex()];
			floorLayout.lines.appendData(lineData);
		}
		appData->mainWindow->layoutDataHasBeenModified();
	}
}
*/


//itemPos is item's position in scene
void WorksheetScene::cloneObjectInEntityMode(const ObjectItem &objectItem)
{
	if(currentViewMode == ViewMode_Entity)
	{
		ObjectItem *objItem = new ObjectItem(entityModeEntity, ViewMode_Entity, objectItem);
		//addItem(objItem);	//Nitin 29 Apr 2010
		//currentItem = objItem;
		connect(objItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
		connect(objItem, SIGNAL(itemRotated(const double &)), this, SIGNAL(objectRotated(const double &)));
		connect(objItem, SIGNAL(itemFlipped(const bool &, const bool &)), this, SIGNAL(objectFlipped(const bool &, const bool &)));


		//connect(objItem, SIGNAL(viewModeChanged(int)), this, SLOT(viewModeChanged(int)));	//Nitin 29 Apr 2010

//		objItem->setPos(mapToEntityModeEntity(itemPos));
	}
}


void WorksheetScene::cloneTextInEntityMode(const TextItem &textItem)
{
	if(currentViewMode == ViewMode_Entity)
	{
		TextItem *txtItem = new TextItem(entityModeEntity, ViewMode_Entity, textItem);
		currentItem = txtItem;
		//currentItem = textItem;
	}
}

void WorksheetScene::cloneLineInEntityMode(const LineItem &lineItem)
{
	if(currentViewMode == ViewMode_Entity)
	{
		LineItem *lnItem = new LineItem(entityModeEntity, ViewMode_Entity, lineItem);
		connect(lnItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));

		currentItem = lnItem;
		//connect(lnItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
		//connect(lnItem, SIGNAL(itemRotated(const double &)), this, SIGNAL(objectRotated(const double &)));
	}
}

QPointF WorksheetScene::mapToPlot(const QPointF &scenePos)
{
	QPointF newPos;
	newPos.setX(scenePos.x() - plot->scenePos().x());
	newPos.setY(scenePos.y() - plot->scenePos().y());
	return newPos;
}

QPointF WorksheetScene::mapToEntityModeEntity(const QPointF &scenePos)
{
	QPointF newPos;
	newPos.setX(scenePos.x() - entityModeEntity->scenePos().x());
	newPos.setY(scenePos.y() - entityModeEntity->scenePos().y());
	return newPos;
}

QPointF WorksheetScene::mapPosToEntity(const EntityItem *entityItem, const QPointF &scenePos)
{
	QPointF newPos;
	newPos.setX(scenePos.x() - entityItem->scenePos().x());
	newPos.setY(scenePos.y() - entityItem->scenePos().y());
	return newPos;
}

void WorksheetScene::itemsSelectionChanged()
{
	LogDebug("Item selection has been changed" + VIEWWINSTR);
	QList<QGraphicsItem *> selectedItemsList = selectedItems();
	if(selectedItemsList.size() == 0)
		currentItem = NULL;

	if(selectedItemsList.size() == 1)
	{
		currentItem = selectedItemsList.at(0);
		//itemChanged();
		if((currentItem->type() == WorksheetItem_Entity /*&& ((EntityItem*)currentItem)->getItemType() != MiscItem_Rectangle &&  ((EntityItem*)currentItem)->getItemType() != MiscItem_Circle*/) || (currentItem->type() == WorksheetItem_Object /*&& ((ObjectItem*)currentItem)->getItemType() != MiscItem_Rectangle &&  ((ObjectItem*)currentItem)->getItemType() != MiscItem_Circle*/))
			emit singleItemSelected(true);
		else
			emit singleItemSelected(false);
	}
	else
	{
		currentItem = NULL;
		emit singleItemSelected(false);
	}

	if(currentItem == NULL)
	{
		LogDebug("Current item is null" + VIEWWINSTR);
	}
	else
	{
		LogDebug("Current item type is: " + QString::number(currentItem->type()) + VIEWWINSTR);
	}
}

/* //Moved to ObjectManager
QSizeF WorksheetScene::resizeObject(ObjectItem* objItem)
{
	QRectF itemGeometry = objItem->rect();
 	QSizeF objSize = itemGeometry.size();
// 	itemGeometry.setTopLeft(objItem->mapToParent(itemGeometry.topLeft()));
// 	itemGeometry.setBottomRight(objItem->mapToParent(itemGeometry.bottomRight()));

	QRectF rectInInches = appData->mapRectToInch(itemGeometry, plot->getPixelPerInch());
	QRectF rectInSelectedUnit = appData->mapRectFromInchToUnit(rectInInches, layoutData->getMeasurementUnit());

	FormSize formSize(appData->mainWindow);
	formSize.setSize(rectInSelectedUnit.width(), rectInSelectedUnit.height(), layoutData->getMeasurementUnit());
	if (formSize.exec() == QDialog::Accepted)
	{
		QRectF newRect(QPointF(0,0), formSize.getSize());
		newRect = appData->mapRectFromUnitToInch(newRect, layoutData->getMeasurementUnit());
		newRect = appData->mapRectFromInch(newRect, plot->getPixelPerInch());
		objSize  = newRect.size();
	}

	objItem->resize(objSize);

// 	setObjectItemGeometry(((EntityItem*)objItem->parentItem())->getItemSeqNo(), objItem->getItemSeqNo(), objItem->pos(), objSize, objItem->zValue(), objItem->getRotationAngle());
	return objSize;
}
*/

/* Moved to EntityManager
QSizeF WorksheetScene::resizeEntity(EntityItem* entItem)
{
	QRectF itemGeometry = entItem->rect();
	QSizeF entSize = itemGeometry.size();
// 	itemGeometry.setTopLeft(entItem->mapToParent(itemGeometry.topLeft()));
// 	itemGeometry.setBottomRight(entItem->mapToParent(itemGeometry.bottomRight()));

	QRectF rectInInches = appData->mapRectToInch(itemGeometry, plot->getPixelPerInch());
	QRectF rectInSelectedUnit = appData->mapRectFromInchToUnit(rectInInches, layoutData->getMeasurementUnit());

	FormSize formSize(appData->mainWindow);
	formSize.setSize(rectInSelectedUnit.width(), rectInSelectedUnit.height(), layoutData->getMeasurementUnit());
	if (formSize.exec() == QDialog::Accepted)
	{
		QRectF newRect(QPointF(0,0), formSize.getSize());
		newRect = appData->mapRectFromUnitToInch(newRect, layoutData->getMeasurementUnit());
		newRect = appData->mapRectFromInch(newRect, plot->getPixelPerInch());
		entSize  = newRect.size();
	}

	entItem->resize(entSize);

//	if(viewMode == ViewMode_Plot && (viewWindowType == ViewWindowType_MainWindow  || viewWindowType == ViewWindowType_FullScreen))
//	setEntityItemGeometry(entItem->getItemSeqNo(), entItem->pos(), entSize, entItem->zValue(), entItem->getRotationAngle(), entItem->getEntityNamePos());

	return entSize;
}
*/

/* Moved to ObjectManager
QPointF WorksheetScene::moveObject(const ObjectItem* objItem)
{
	QRectF itemGeometry = objItem->rect();
	itemGeometry = objItem->mapRectToParent(itemGeometry);
	QPointF objPos = objItem->pos();
	QPointF posDiff = itemGeometry.topLeft() - objPos;

	QPointF posInInches = appData->mapPosToInch(itemGeometry.topLeft(), plot->getPixelPerInch());
	QPointF posInSelectedUnit = appData->mapPosFromInchToUnit(posInInches, layoutData->getMeasurementUnit());


////////////////////////////////////////////////////////////////////////// TESTING CODE

// 	QSizeF rotatedSize;
// 	QTransform rectTransform;
// 	QRectF currentRect(objItem->rect());
// 	QPointF centerPoint(currentRect.size().width()/2, currentRect.size().height()/2);
// 
// 	rectTransform.translate(centerPoint.x(),centerPoint.y()).rotate(objItem->getRotationAngle()).translate(-centerPoint.x(), -centerPoint.y());
// 	QRectF rotatedRect = rectTransform.mapRect(currentRect);
// 	rotatedRect.moveTopLeft(QPointF(rotatedRect.topLeft().x() + objPos.x(), rotatedRect.topLeft().y() + objPos.y()));
// 	QPolygonF rectPoly(rotatedRect);
// 	QRectF newBoundedRect = rectPoly.boundingRect();
//////////////////////////////////////////////////////////////////////////



	FormPosition formPos((QWidget*)appData->mainWindow);
	formPos.setPos(posInSelectedUnit, layoutData->getMeasurementUnit());
	if (formPos.exec() == QDialog::Accepted)
	{
		QPointF newPos = formPos.getPos();
		newPos = appData->mapPosFromUnitToInch(newPos, layoutData->getMeasurementUnit());
		newPos = appData->mapPosFromInch(newPos, plot->getPixelPerInch());
		objPos  = newPos - posDiff;
	}	

	setObjectItemGeometry(((EntityItem*)objItem->parentItem())->getItemSeqNo(), objItem->getItemSeqNo(), objPos, objItem->rect().size(), objItem->zValue(), objItem->getRotationAngle());

	return objPos;
}
*/

/* Moved to ObjectManager
QPointF WorksheetScene::moveObject(ObjectItem* objItem, const double &dx, const double &dy)
{
	QPointF objPos = objItem->pos();
	objPos.setX(objPos.x() + dx);
	objPos.setY(objPos.y() + dy);

	setObjectItemGeometry(((EntityItem*)objItem->parentItem())->getItemSeqNo(), objItem->getItemSeqNo(), objPos, objItem->rect().size(), objItem->zValue(), objItem->getRotationAngle());

	objItem->setPos(objPos);
	return objPos;
}
*/

/* Moved to TextManager
QPointF WorksheetScene::moveText(const TextItem* textItem)
{
	QRectF itemGeometry = textItem->boundingRect();
	itemGeometry = textItem->mapRectToParent(itemGeometry);
	QPointF objPos = textItem->pos();
	QPointF posDiff = itemGeometry.topLeft() - objPos;

	QPointF posInInches = appData->mapPosToInch(itemGeometry.topLeft(), plot->getPixelPerInch());
	QPointF posInSelectedUnit = appData->mapPosFromInchToUnit(posInInches, layoutData->getMeasurementUnit());
	FormPosition formPos((QWidget*)appData->mainWindow);
	formPos.setPos(posInSelectedUnit, layoutData->getMeasurementUnit());
	if (formPos.exec() == QDialog::Accepted)
	{
		QPointF newPos = formPos.getPos();
		newPos = appData->mapPosFromUnitToInch(newPos, layoutData->getMeasurementUnit());
		newPos = appData->mapPosFromInch(newPos, plot->getPixelPerInch());
		objPos  = newPos - posDiff;
	}	

	setTextItemGeometry(((EntityItem*)textItem->parentItem())->getItemSeqNo(), textItem->getItemSeqNo(), objPos, QSizeF(textItem->textWidth(), -1), textItem->zValue(), textItem->getRotationAngle());

	return objPos;
}
*/

/* Moved to TextManager


QPointF WorksheetScene::moveText(TextItem* textItem, const double &dx, const double &dy)
{
	QPointF objPos = textItem->pos();
	objPos.setX(objPos.x() + dx);
	objPos.setY(objPos.y() + dy);

	if(((EntityItem*)textItem->parentItem())->type() == WorksheetItem_Entity)
		setTextItemGeometry(((EntityItem*)textItem->parentItem())->getItemSeqNo(), textItem->getItemSeqNo(), objPos, QSizeF(textItem->textWidth(), -1), textItem->zValue(), textItem->getRotationAngle());
	else
		setTextItemGeometry(-1, textItem->getItemSeqNo(), objPos, QSizeF(textItem->textWidth(), -1), textItem->zValue(), textItem->getRotationAngle());
	
	textItem->setPos(objPos);
	return objPos;
}
*/

/* Moved to LineManager

QPointF WorksheetScene::moveLine(LineItem* lineItem, const double &dx, const double &dy)
{
	QPointF objPos = lineItem->pos();
	objPos.setX(objPos.x() + dx);
	objPos.setY(objPos.y() + dy);

	if(((EntityItem*)lineItem->parentItem())->type() == WorksheetItem_Entity)
		setLineItemGeometry(((EntityItem*)lineItem->parentItem())->getItemSeqNo(), lineItem->getItemSeqNo(), objPos, lineItem->line(), lineItem->zValue(), lineItem->getRotationAngle());
	else
		setLineItemGeometry(-1, lineItem->getItemSeqNo(), objPos, lineItem->line(), lineItem->zValue(), lineItem->getRotationAngle());

	lineItem->setPos(objPos);
	return objPos;
}
*/

void WorksheetScene::editEntity(EntityItem* entItem, QUndoCommand *parent)
{
	EntityEditCommand *entityEditCommand = new EntityEditCommand(entityManager, layoutData->getActiveFloorNumber(), entItem, Command_EditEntity, parent);
	if(parent == NULL)
		undoStack->push(entityEditCommand);
}

/*
void WorksheetScene::moveEntity(EntityItem* entItem, const QPointF &newPos, QUndoCommand *parent)
{
// 	entItem->recordAttributes();
 	EntityEditCommand *entityEditCommand = new EntityEditCommand(entityManager, layoutData->getActiveFloorNumber(), entItem, Command_EditEntity, parent);
 	if(parent == NULL)
 		undoStack->push(entityEditCommand);
}

void WorksheetScene::resizeEntity(EntityItem* entItem, const QSizeF &newSize, QUndoCommand *parent)
{
// 	entItem->recordAttributes();
	EntityEditCommand *entityEditCommand = new EntityEditCommand(entityManager, layoutData->getActiveFloorNumber(), entItem, Command_EditEntity, parent);
	if(parent == NULL)
		undoStack->push(entityEditCommand);
}

void WorksheetScene::rotateEntity(EntityItem* entItem, const double &newAngle, QUndoCommand *parent)
{
// 	entItem->recordAttributes();
	EntityEditCommand *entityEditCommand = new EntityEditCommand(entityManager, layoutData->getActiveFloorNumber(), entItem, Command_EditEntity, parent);
	if(parent == NULL)
		undoStack->push(entityEditCommand);
}
*/

void WorksheetScene::moveEntityNamePos(EntityItem* entItem, QUndoCommand *parent)
{
// 	entItem->recordAttributes();
	EntityEditCommand *entityEditCommand = new EntityEditCommand(entityManager, layoutData->getActiveFloorNumber(), entItem, Command_MoveEntityNamePos, parent);
	if(parent == NULL)
		undoStack->push(entityEditCommand);
}

void WorksheetScene::editObject(ObjectItem* objItem, QUndoCommand *parent)
{
	ObjectEditCommand *objectEditCommand = new ObjectEditCommand(objectManager, layoutData->getActiveFloorNumber(), objItem, parent);
	if(parent == NULL)
		undoStack->push(objectEditCommand);
}

/*
void WorksheetScene::moveObject(ObjectItem* objItem, const QPointF &newPos, QUndoCommand *parent)
{
// 	objItem->recordAttributes();
 	ObjectEditCommand *objectEditCommand = new ObjectEditCommand(objectManager, layoutData->getActiveFloorNumber(), objItem, parent);
	if(parent == NULL)
		entityModeUndoStack->push(objectEditCommand);
}

void WorksheetScene::resizeObject(ObjectItem* objItem, const QSizeF &newSize, QUndoCommand *parent)
{
// 	objItem->recordAttributes();
 	ObjectEditCommand *objectEditCommand = new ObjectEditCommand(objectManager, layoutData->getActiveFloorNumber(), objItem, parent);
	if(parent == NULL)
		entityModeUndoStack->push(objectEditCommand);
}

void WorksheetScene::rotateObject(ObjectItem* objItem, const double &newAngle, QUndoCommand *parent)
{
// 	objItem->recordAttributes();
 	ObjectEditCommand *objectEditCommand = new ObjectEditCommand(objectManager, layoutData->getActiveFloorNumber(), objItem, parent);
	if(parent == NULL)
		entityModeUndoStack->push(objectEditCommand);
}
*/

void WorksheetScene::moveLine(LineItem* lineItem, const QPointF &newPos, QUndoCommand *parent)
{
// 	lineItem->recordAttributes();	
	LineEditCommand *lineEditCommand = new LineEditCommand(lineManager, layoutData->getActiveFloorNumber(), lineItem, Command_MoveLine, newPos, parent);
	if(parent == NULL)
		undoStack->push(lineEditCommand);
}

void WorksheetScene::resizeLine(LineItem* lineItem, const QLineF &newLine, QUndoCommand *parent)
{
// 	lineItem->recordAttributes();	
	LineEditCommand *lineEditCommand = new LineEditCommand(lineManager, layoutData->getActiveFloorNumber(), lineItem, Command_ResizeLine, newLine, parent);
	if(parent == NULL)
		undoStack->push(lineEditCommand);
}

void WorksheetScene::moveText(TextItem* textItem, QUndoCommand *parent)
{
// 	textItem->recordAttributes();
	TextEditCommand *textEditCommand = new TextEditCommand(textManager, layoutData->getActiveFloorNumber(), textItem, Command_EditText, parent);
	if(parent == NULL)
		undoStack->push(textEditCommand);
}

void WorksheetScene::rotateText(TextItem* textItem, QUndoCommand *parent)
{
// 	textItem->recordAttributes();
	TextEditCommand *textEditCommand = new TextEditCommand(textManager, layoutData->getActiveFloorNumber(), textItem, Command_EditText, parent);
	if(parent == NULL)
		undoStack->push(textEditCommand);
}

/* //Moved to Entity Manager
QPointF WorksheetScene::moveEntity(const EntityItem* entItem)
{
	QRectF itemGeometry = entItem->rect();
	itemGeometry = entItem->mapRectToParent(itemGeometry);
	QPointF entPos = entItem->pos();
	QPointF posDiff = itemGeometry.topLeft() - entPos;

	QPointF posInInches = appData->mapPosToInch(itemGeometry.topLeft(), plot->getPixelPerInch());
	QPointF posInSelectedUnit = appData->mapPosFromInchToUnit(posInInches, layoutData->getMeasurementUnit());

	FormPosition formPos((QWidget*)appData->mainWindow);
	formPos.setPos(posInSelectedUnit, layoutData->getMeasurementUnit());
	if (formPos.exec() == QDialog::Accepted)
	{
		QPointF newPos = formPos.getPos();
		newPos = appData->mapPosFromUnitToInch(newPos, layoutData->getMeasurementUnit());
		newPos = appData->mapPosFromInch(newPos, plot->getPixelPerInch());
		entPos  = newPos - posDiff;
	}	

	setEntityItemGeometry(entItem->getItemSeqNo(), entPos, entItem->rect().size() , entItem->zValue(), entItem->getRotationAngle(), entItem->getEntityNamePos());

	return entPos;
}
*/

/* //Moved to Entity Manager
QPointF WorksheetScene::moveEntity(EntityItem* entItem, const double &dx, const double &dy)
{
	QPointF entPos = entItem->pos();
	entPos.setX(entPos.x() + dx);
	entPos.setY(entPos.y() + dy);

	setEntityItemGeometry(entItem->getItemSeqNo(), entPos, entItem->rect().size() , entItem->zValue(), entItem->getRotationAngle(), entItem->getEntityNamePos());
	
	entItem->setPos(entPos);
	return entPos;
}
*/


QGraphicsItem* WorksheetScene::getCurrentItem()
{
	return currentItem;
}

void WorksheetScene::setCurrentItem(QGraphicsItem *item)
{
	currentItem = item;
}

void WorksheetScene::resetCurrentItem()
{
	currentItem = NULL;
}

void WorksheetScene::setCurrentItemGeometry(const QRectF &newGeometry)
{
	//if(currentItem->data(0).toInt() == WorksheetItem_Entity )//||	currentItem->data(0).toInt() == WorksheetItem_Object)
	if(currentItem)
	{
		if(currentItem->type() == WorksheetItem_Entity )//||	currentItem->data(0).toInt() == WorksheetItem_Object)
		{
			EntityItem* entityItem = qgraphicsitem_cast<EntityItem *>(currentItem);
	
			if(viewWindowType == ViewWindowType_Preview)
			{
				LogDebug("Setting current entity geometry: " + rectStr(newGeometry) + " Entity type: " + QString::number(entityItem->getItemType()) + VIEWWINSTR);
			}

			QRectF newRect = newGeometry;
			newRect.moveTopLeft(QPointF(0,0));

			entityItem->setRect(newRect);
			entityItem->setPos(newGeometry.topLeft());
			//entityItem->setPos(mapToPlot(newGeometry.topLeft()));
			//QPointF newPos = entityItem->mapToParent(newGeometry.topLeft());
			//entityItem->setPos(entityItem->mapToParent(newGeometry.topLeft()));
			//currentItem->setRect(newGeometry);

			QPointF centerPoint(newRect.width()/2, newRect.height()/2);
			entityItem->setRotationAngle(entityItem->getRotationAngle(),true);

			currentItem->update();
			update();

//			itemChanged();
		}
		else if(currentItem->type() == WorksheetItem_Object )//||	currentItem->data(0).toInt() == WorksheetItem_Object)
		{
			ObjectItem* objectItem = qgraphicsitem_cast<ObjectItem *>(currentItem);
			QRectF newRect = newGeometry;
			newRect.moveTopLeft(QPointF(0,0));

			objectItem->setRect(newRect);
			objectItem->setPos(newGeometry.topLeft());


			QPointF centerPoint(newRect.width()/2, newRect.height()/2);
			//objectItem->setTransform(QTransform().translate(centerPoint.x(), centerPoint.y()).rotate(objectItem->getRotationAngle()).translate(-centerPoint.x(), -centerPoint.y()));
			objectItem->setRotationAngle(objectItem->getRotationAngle(),true);


			//entityItem->setPos(mapToPlot(newGeometry.topLeft()));
			//QPointF newPos = entityItem->mapToParent(newGeometry.topLeft());
			//entityItem->setPos(entityItem->mapToParent(newGeometry.topLeft()));
			//currentItem->setRect(newGeometry);
			currentItem->update();
			update();
			//			itemChanged();
		}
	}
}

void WorksheetScene::setCurrentObjectAngle(const double &degreeAngle)
{
	if(currentItem)
	{
		if(currentItem->type() == WorksheetItem_Object)
		{
			ObjectItem* objectItem = qgraphicsitem_cast<ObjectItem *>(currentItem);
			objectItem->setRotationAngle(degreeAngle);
			currentItem->update();
		}

	}
}


void WorksheetScene::setCurrentEntityAngle(const double &degreeAngle)
{
	if(currentItem)
	{
		if(currentItem->type() == WorksheetItem_Entity)
		{
			EntityItem* entityItem = qgraphicsitem_cast<EntityItem *>(currentItem);
			entityItem->setRotationAngle(degreeAngle);
			currentItem->update();
		}
	}
}

void WorksheetScene::setCurrentEntityFlip(const bool &horFlipped, const bool &verFlipped)
{
	if(currentItem)
	{
		if(currentItem->type() == WorksheetItem_Entity)
		{
			EntityItem* entityItem = qgraphicsitem_cast<EntityItem *>(currentItem);
			entityItem->flipItem(horFlipped, verFlipped);
		}
	}
}

void WorksheetScene::setCurrentObjectFlip(const bool &horFlipped, const bool &verFlipped)
{
	if(currentItem)
	{
		if(currentItem->type() == WorksheetItem_Object)
		{
			ObjectItem* objectItem = qgraphicsitem_cast<ObjectItem *>(currentItem);
			objectItem->flipItem(horFlipped, verFlipped);
		}
	}
}

void WorksheetScene::removeAllItems()
{
	QList<QGraphicsItem *> itemsList = items();
	int i=0;
	int itemsToLeftOnScene = 1;
	if(currentViewMode == ViewMode_Entity)
		itemsToLeftOnScene = 3;

	while(/*items().size()>itemsToLeftOnScene && */i < itemsList.size()) //Item is checked with minimum value of 1, as we will always leave PlotItem on scene.
	{
		QGraphicsItem* item = itemsList.at(i);
		//int listSize = items().size();

		if(item != NULL)
		{
			if(currentViewMode == ViewMode_Plot)
			{
				if(item->type() == WorksheetItem_Object)
				{
					i++;
					continue;
				}
				if(item->type() == WorksheetItem_Entity)
				{
					QList<QGraphicsItem *> childList = item->childItems();
					QGraphicsItem *childItem;
					for(int j = 0 ; j<childList.count() ; j++)
					{
						childItem = childList.at(j);
						if(childItem != NULL)
						{
							removeItem(childItem);
							itemsList.removeAll(childItem);
							delete childItem;
							childItem = NULL;
							i++;
						}
					}
					removeItem(item);
					delete item;
					item = NULL;
					i++;
				}
				else if(item->type() == WorksheetItem_Plot /*|| item->type() == WorksheetItem_Object*/ || item->type() == WorksheetItem_Compass
                                    || item->type() == WorksheetItem_VaastuPurush || item->type() == WorksheetItem_Road
                                    || item->type() == WorksheetItem_ZonesItem)
				{
					i++;
					continue;
				}
			}
			else if(currentViewMode == ViewMode_Entity)
			{
                if(item->type() == WorksheetItem_Plot || item->type() == WorksheetItem_Compass || item->type() == WorksheetItem_VaastuPurush || item->type() == WorksheetItem_Road || item->type() == WorksheetItem_ZonesItem || item == entityModeEntity || item == plotModeEntity)
				{
					i++;
					continue;
				}
				else
				{
/*
					if(item->type() != WorksheetItem_Object)
					{
						QList<QGraphicsItem *> childList = item->childItems();
						QGraphicsItem *childItem;
						for(int j = 0 ; j<childList.count() ; j++)
						{
							childItem = childList.at(j);
							if(childItem != NULL && childItem->isWidget() == false)
							{
								removeItem(childItem);
								delete childItem;
								childItem = NULL;
								i++;
							}
						}
					}
*/
					removeItem(item);
					delete item;
					item = NULL;
					i++;
				}
			}
		}
	}
	currentItem = NULL;
}

void WorksheetScene::hideAllItems()
{
	QList<QGraphicsItem *> itemsList = items();
	int i=0;
	int itemsToLeftOnScene = 1;
	if(currentViewMode == ViewMode_Entity)
		itemsToLeftOnScene = 3;

	while(/*items().size()>itemsToLeftOnScene && */i < itemsList.size()) //Item is checked with minimum value of 1, as we will always leave PlotItem on scene.
	{
		QGraphicsItem* item = itemsList.at(i);

		if(item != NULL)
		{
			if(currentViewMode == ViewMode_Plot)
			{
				if(item->type() == WorksheetItem_Plot /*|| item->type() == WorksheetItem_Object*/ || item->type() == WorksheetItem_Compass
                                || item->type() == WorksheetItem_VaastuPurush || item->type() == WorksheetItem_Road
                                || item->type() == WorksheetItem_ZonesItem)
				{
					i++;
					continue;
				}
				else //if(item->type() == WorksheetItem_Entity)
				{
					item->hide();
					item = NULL;
					i++;
				}
				 
			}
			else if(currentViewMode == ViewMode_Entity)
			{
                if(item->type() == WorksheetItem_Plot || item->type() == WorksheetItem_VaastuPurush || item->type() == WorksheetItem_Compass || item->type() == WorksheetItem_Road || item->type() == WorksheetItem_ZonesItem|| item == entityModeEntity || item == plotModeEntity)
				{
					i++;
					continue;
				}
				else
				{
					item->hide();
					item = NULL;
					i++;
				}
			}
		}
	}
}

void WorksheetScene::setEntityAuspiciousness(EntityItem *eItem)
{
	if(eItem != NULL && viewWindowType == ViewWindowType_MainWindow && currentViewMode == ViewMode_Plot)
	{
		entityManager->setEntityAuspiciousness(eItem);
	}
}

void WorksheetScene::itemChanged()
{
	if(currentItem)
	{
		if(currentItem->type() == WorksheetItem_Entity)
		{
/*
			EntityItem* entityItem = qgraphicsitem_cast<EntityItem *>(currentItem);
			if(viewWindowType == ViewWindowType_MainWindow)
			{
				entityManager->setEntityAuspiciousness(entityItem);
			}
*/
            // Update multi-corner entity polygon into LayoutData (pixels runtime).
            {
                EntityItem *entityItemValue = qgraphicsitem_cast<EntityItem *>(currentItem);
                if (entityItemValue)
                {
                    const int activeFloorNoValue = layoutData->getActiveFloorNumber();
                    const int entitySequenceNoValue = entityItemValue->getItemSeqNo();

                    if (entityItemValue->hasEntityPolygonPointsLocal())
                    {
                        entityManager->setEntityPolygonPointsLocal(activeFloorNoValue,
                                                                   entitySequenceNoValue,
                                                                   entityItemValue->getEntityPolygonPointsLocal());
                    }
                    else
                    {
                        entityManager->setEntityPolygonPointsLocal(activeFloorNoValue,
                                                                   entitySequenceNoValue,
                                                                   QVector<QPointF>());
                    }
                }
            }

			emit itemGeometryChanged();
		}
		else if(currentItem->type() == WorksheetItem_Object)
		{
			/*
			ObjectItem* objectItem = qgraphicsitem_cast<ObjectItem *>(currentItem);
						QRectF itemRect = objectItem->boundingRect();
						QRectF itemRectInParent = objectItem->mapRectToParent(itemRect);
						itemRectInParent.setSize(itemRect.size());
						itemRect.moveTopLeft(objectItem->pos());
			
						LogDebug("Object pos + size =" + rectStr(itemRect) + " viewWindowType=" + QString::number(viewWindowType));
			
						if(viewWindowType == ViewWindowType_MainWindow && entityModeEntity != NULL)
						{
							QPolygonF objPolygon(itemRect);
			
						}
			*/
			
			//emit itemGeometryChanged(itemRect);
			emit itemGeometryChanged();
		}
		if(currentItem->type() == WorksheetItem_Line)
		{
			appData->mainWindow->layoutDataHasBeenModified();
		}
	}
}

void WorksheetScene::viewModeChanged(const int &newMode)
{
	qApp->setOverrideCursor(Qt::WaitCursor);
	currentViewMode = newMode;

	LogDebug("WorksheetScene ViewWindowType is: " + QString::number(viewWindowType));

	if(newMode == ViewMode_Entity)
	{
		LogDebug("Switching to Entity mode" + VIEWWINSTR);
		undoStack->lock();
		plot->compass->hide();
        plot->hideZones();

		if(entityModeEntity != NULL)
		{
			removeItem(entityModeEntity);
			delete entityModeEntity;
			entityModeEntity = NULL;
		}

		if(currentItem == NULL)
		{
			LogDebug("Current Item is null" + VIEWWINSTR);
		}

		if(currentItem != NULL && currentItem->type() == WorksheetItem_Entity)
		{
			LogDebug("If current item is Entity then start switching to entity mode" + VIEWWINSTR);
			plotModeEntity = qgraphicsitem_cast<EntityItem *>(currentItem);
			entityModeEntity = new EntityItem(*plotModeEntity,0/*Second parameter is fake parameter*/);
			plot->hide();
			addItem(entityModeEntity);
			LogDebug("Entity mode Entity Item added to Scene and hide the plot. Entity type= " + QString::number(plotModeEntity->getItemType()) + VIEWWINSTR);
			
// 			////////Find out the scaling factor of entity in entity mode
// 			QRectF availableRect = sceneRect();
// 			QRectF entityRect = entityModeEntity->rect();
// 			entityModeScale = (int)(qMin(availableRect.width()/entityRect.width(), availableRect.height()/entityRect.height()) * 100);
// 			if(entityModeScale > 400)
// 				entityModeScale = 400;
// 			else
// 				entityModeScale = ((int)(entityModeScale/25))*25;
// 
// 			///////////////// scaling done //////////////////

			QList<QGraphicsItem *> objectsList = plotModeEntity->childItems();

			LogDebug("start Adding" + QString::number(objectsList.size()) + " objects to entity mode entity" + VIEWWINSTR);
			for(int i=0; i<objectsList.size(); i++)
			{
				LogDebug("Adding item no. " + QString::number(i) + VIEWWINSTR);
				QPointF objPos = objectsList.at(i)->pos();
				currentItem = plotModeEntity;
				if(objectsList.at(i)->type() == WorksheetItem_Text)
				{
					itemType = (qgraphicsitem_cast<TextItem *>(objectsList.at(i)))->getItemType();
					cloneTextInEntityMode(*(qgraphicsitem_cast<TextItem *>(objectsList.at(i))));
				}
				else if(objectsList.at(i)->type() == WorksheetItem_Line)
				{
					itemType = (qgraphicsitem_cast<LineItem *>(objectsList.at(i)))->getItemType();
					cloneLineInEntityMode(*(qgraphicsitem_cast<LineItem *>(objectsList.at(i))));
				}
				else
				{
					itemType = (qgraphicsitem_cast<ObjectItem *>(objectsList.at(i)))->getItemType();
					cloneObjectInEntityMode(*(qgraphicsitem_cast<ObjectItem *>(objectsList.at(i))));
				}
				//insertObject(objPos, (qgraphicsitem_cast<ObjectItem *>(objectsList.at(i)))->rect());

	//			ObjectItem *objItem = new ObjectItem(entityModeEntity, ViewMode_Entity, *(qgraphicsitem_cast<ObjectItem *>(objectsList.at(i))));
		//		addItem(objItem);
				//objItem->setParentItem(entityModeEntity);

/*
				if(currentItem != NULL && currentItem->type() == WorksheetItem_Object)
					(qgraphicsitem_cast<ObjectItem *>(currentItem))->setRect((qgraphicsitem_cast<ObjectItem *>(objectsList.at(i)))->rect());
*/
				LogDebug("Item no. " + QString::number(i) + " has been added" + VIEWWINSTR);
			}

			LogDebug("Adding objects finished " + VIEWWINSTR);
			currentItem = plotModeEntity;
            connect(entityModeEntity, SIGNAL(entityModeEntityPositionChanged(QPointF,QRectF)), this , SIGNAL(entityModeEntityPositionChanged(QPointF,QRectF)));
		
			if(viewWindowType != ViewWindowType_Preview)
				connect(entityModeEntity, SIGNAL(viewModeChanged(int)), this, SLOT(viewModeChanged(int)));

// 			currentViewMode = newMode;
		//	scaleView(200);

			if(viewWindowType != ViewWindowType_Preview)
			{
				LogDebug("Emiting signal viewModeHasChanged" + VIEWWINSTR);
				emit viewModeHasChanged(currentViewMode);
			}

			
			//entityItem->setPos(mapToPlot(itemPos));
		}
		else 
		{
			if(currentItem!=NULL)
			{
				LogDebug("Current Item type is: " + QString::number(currentItem->type()) + VIEWWINSTR);
			}
			else
			{
				LogDebug("Current item is null" + VIEWWINSTR);
			}
		}
	}
	else if(newMode == ViewMode_Plot)
	{
		LogDebug("Switching to Plot mode" + VIEWWINSTR);	
		if(appData->options().displayOptions.showDirectionIndicator == false)
			plot->compass->hide();
		else if(viewWindowType != ViewWindowType_Preview)
			plot->compass->show();
		else
			plot->compass->hide();


        if(appData->options().displayOptions.showZones == ShowZones_Never)
            plot->hideZones();
        else if(viewWindowType != ViewWindowType_Preview)
            plot->showZones();
        else
            plot->hideZones();


		if(entityModeEntity != NULL)
		{
			LogDebug("Entity mode entity is not null" + VIEWWINSTR);
// 			EntityData entityData;
// 			entityData.setEntityType(entityModeEntity->getItemType());
// 			entityData.setPos(entityModeEntity->pos());
// 			entityData.setSize(entityModeEntity->rect().size());
			//entityData.setSequenceNo(layoutData->getNextItemSequenceNo());

			if(plotModeEntity != NULL)
			{
				LogDebug("Plot mode entity is not null" + VIEWWINSTR);
				//currentItem = plotModeEntity;
				
				//Note: Remove all existing objects before adding the objects from Entity view mode
				QList<QGraphicsItem*> objectsList;
				objectsList = plotModeEntity->childItems();
			
				LogDebug("Removing " + QString::number(objectsList.size()) + " objects from plot mode entity" + VIEWWINSTR);

				for(int i=0; i< objectsList.size(); i++)
					removeItem(objectsList.at(i));

			//Note: Now add items from entity mode
				objectsList = entityModeEntity->childItems();

				LogDebug("Now adding " + QString::number(objectsList.size()) + " objects in plot mode entity" + VIEWWINSTR);

				for(int i=0; i< objectsList.size(); i++)
				{
					LogDebug("Adding item no. " + QString::number(i) + VIEWWINSTR);
					//QPointF objPos;
					//insertObject(objPos);

					//ObjectItem *objItem = new ObjectItem(*(qgraphicsitem_cast<ObjectItem *>(objectsList.at(i))));
					//objItem->setParentItem(plotModeEntity);
					if(objectsList.at(i)->type() == WorksheetItem_Line)
					{
						LogDebug("Adding line item" + VIEWWINSTR);
						LineItem *lineItem = NULL;
						lineItem = new LineItem(plotModeEntity, ViewMode_Plot, *(qgraphicsitem_cast<LineItem *>(objectsList.at(i))));
					}
					else if(objectsList.at(i)->type() == WorksheetItem_Text)
					{
						LogDebug("Adding Text item" + VIEWWINSTR);
						TextItem *textItem = NULL;
						textItem = new TextItem(plotModeEntity, ViewMode_Plot, *(qgraphicsitem_cast<TextItem *>(objectsList.at(i))));
					}
					else
					{
						LogDebug("Adding Object item" + VIEWWINSTR);

						ObjectItem *objItem = NULL;
						objItem = new ObjectItem(plotModeEntity, ViewMode_Plot, *(qgraphicsitem_cast<ObjectItem *>(objectsList.at(i))));
					}

					LogDebug("Removing item no. " + QString::number(i) + " from the objectsList" + VIEWWINSTR);

					removeItem(objectsList.at(i));
// 					objItem->update();
// 					update();
					LogDebug("Adding item no. " + QString::number(i) + VIEWWINSTR);
				}
			}

			LogDebug("Hide entity mode entity" + VIEWWINSTR);

			entityModeEntity->hide();
			removeItem(entityModeEntity);
			delete entityModeEntity;
			entityModeEntity = NULL;
			
			LogDebug("Entity mode entity deleted" + VIEWWINSTR);

			plot->show();
			//currentItem = plotModeEntity;
			currentItem = NULL;
			//if(viewWindowType != ViewWindowType_Preview)
			{
				LogDebug("Selecting plot mode entity" + VIEWWINSTR);
				plotModeEntity->setSelected(false);
				//plotModeEntity->setSelected(true);
			}

			LogDebug("Show plot and set the plot mode entity as current item" + VIEWWINSTR);
		}
// 		currentViewMode = newMode;
		//scaleView(100);
		mergeUndoStacks();
		emit viewModeHasChanged(currentViewMode);
	}

	LogDebug("View mode switching Done" + VIEWWINSTR);
	qApp->restoreOverrideCursor();
}

void WorksheetScene::keyPressEvent(QKeyEvent *event)
{
	int keyPressed = event->key();
	if(keyPressed == Qt::Key_Delete)
	{
		bool itemDeleted = deleteSelectedItems();
		if(itemDeleted)
			event->accept();
		else
		{
			event->ignore();
			QGraphicsScene::keyPressEvent(event);
		}
		return;
	}

	double dx = 0;
	double dy = 0;

	double multiplier = 3.0;

	if(event->modifiers() == Qt::ControlModifier)
		multiplier = 1.0;

	if(keyPressed == Qt::Key_Left)
		dx = -1.0 * multiplier;
	else if(keyPressed == Qt::Key_Up)
		dy = -1.0 * multiplier;
	else if(keyPressed == Qt::Key_Right)
		dx = 1.0 * multiplier;
	else if(keyPressed == Qt::Key_Down)
		dy = 1.0 * multiplier;


//// For testing only
	/*
	if(multiplier == 1.0 && keyPressed == Qt::Key_Equal)
	{
		double tmpAngle = layoutData->getNorthAngle() + 1;
		if(tmpAngle > 360)
			tmpAngle -= 360;
		layoutData->setNorthAngle(tmpAngle);
		update();
	}
	else if(multiplier == 1.0 && keyPressed == Qt::Key_Minus)
	{
		double tmpAngle = layoutData->getNorthAngle() - 1;
		if(tmpAngle < 0)
			tmpAngle += 360;
		layoutData->setNorthAngle(tmpAngle);
		update();
	}
*/
//// Testing code ends here

	if(dx != 0 || dy != 0)
	{
		QUndoCommand *multipleMoveCommand = new QUndoCommand;
		foreach (QGraphicsItem *item, selectedItems()) 
		{
			if(item->type() == WorksheetItem_Entity)
			{
				EntityItem *entItem = qgraphicsitem_cast<EntityItem *>(item);
				entItem->recordAttributes();
				QPointF entPos = entItem->pos();
				entPos.setX(entPos.x() + dx);
				entPos.setY(entPos.y() + dy);

				//moveEntity(entItem, entPos);
				entItem->setPos(entPos);
				EntityEditCommand *entityEditCommand = NULL;
				entityEditCommand = new EntityEditCommand(entityManager, layoutData->getActiveFloorNumber(), entItem, Command_EditEntity, multipleMoveCommand);

				event->accept();
			}
			else if(item->type() == WorksheetItem_Object)
			{
				ObjectItem *objItem = qgraphicsitem_cast<ObjectItem *>(item);
				objItem->recordAttributes();
				QPointF objPos = objItem->pos();
				objPos.setX(objPos.x() + dx);
				objPos.setY(objPos.y() + dy);

				//moveObject(objItem, objPos);
				objItem->setPos(objPos);
				ObjectEditCommand *objectEditCommand = NULL;
				objectEditCommand = new ObjectEditCommand(objectManager, layoutData->getActiveFloorNumber(), objItem, multipleMoveCommand);

				event->accept();
			}
			else if(item->type() == WorksheetItem_Text)
			{
				TextItem *textItem = qgraphicsitem_cast<TextItem *>(item);
				if(textItem->textInteractionFlags() == Qt::NoTextInteraction)
				{
					//moveText(txtItem, dx, dy);
					textItem->recordAttributes();
					QPointF textPos = textItem->pos();
					textPos.setX(textPos.x() + dx);
					textPos.setY(textPos.y() + dy);

					textItem->setPos(textPos);
					TextEditCommand *textEditCommand = NULL;
					textEditCommand = new TextEditCommand(textManager, layoutData->getActiveFloorNumber(), textItem, Command_EditText, multipleMoveCommand);
					event->accept();
				}
				else
				{
					event->ignore();
					QGraphicsScene::keyPressEvent(event);
				}
			}
			else if(item->type() == WorksheetItem_Line)
			{
				LineItem *lineItem = qgraphicsitem_cast<LineItem *>(item);
				lineItem->recordAttributes();
				QPointF linePos = lineItem->pos();
				linePos.setX(linePos.x() + dx);
				linePos.setY(linePos.y() + dy);

				//moveLine(lineItem, dx, dy);
				lineItem->setPos(linePos);
				LineEditCommand *lineEditCommand = NULL;
				lineEditCommand = new LineEditCommand(lineManager, layoutData->getActiveFloorNumber(), lineItem, Command_MoveLine, linePos, multipleMoveCommand);

				event->accept();
			}
		}
		if(multipleMoveCommand->childCount() > 0)
			getUndoStack()->push(multipleMoveCommand);
	}
	else
		QGraphicsScene::keyPressEvent(event);
}

void WorksheetScene::setViewMode(const int &viewMode)
{
	LogDebug("Setting view mode to " + QString::number(viewMode) + " in worksheet scene view window type: " + QString::number(viewWindowType) + VIEWWINSTR);
	currentViewMode = viewMode;
	viewModeChanged(currentViewMode);
}

int WorksheetScene::getViewMode() const
{
	return currentViewMode;
}

int WorksheetScene::getViewWindowType() const
{
	return viewWindowType;
}

void WorksheetScene::scaleView(const double &scale)
{
    QGraphicsView *view = views()[0];
    QTransform oldTransform = view->transform();

    view->setTransform(QTransform());
    view->translate(oldTransform.m31(), oldTransform.m32());  // translation
    view->scale(scale, scale);                                // apply new scale

	QList<QGraphicsItem *> selItems = selectedItems();
	if(selItems.count() > 0)
	{
		view->ensureVisible(selItems.at(0),10,10);
	}
	else if(currentViewMode == ViewMode_Entity)
		view->ensureVisible(entityModeEntity);

	view->update();
	//update();
}


int WorksheetScene::getEntityModeEntityId() const
{
	int id=0;
	if(currentViewMode == ViewMode_Entity)
		id = entityModeEntity->getItemType();

	return id;
}

int WorksheetScene::getEntityModeScale()
{
	////////Find out the scaling factor of entity in entity mode
	QRectF availableRect = sceneRect();
	//Deducting 10 Px so that the item is not sticking to the border. There should be at least 5 px margin on all four sides. so deducting 5 * 2 (2 opposite sides) = 10 px.
	availableRect.setWidth(availableRect.width() - 10);
	availableRect.setHeight(availableRect.height() - 10);

	if(entityModeEntity != NULL)
	{
		QRectF entityRect = entityModeEntity->rect();
		entityModeScale = (int)(qMin(availableRect.width()/entityRect.width(), availableRect.height()/entityRect.height()) * 100);
		if(entityModeScale > 800)
			entityModeScale = 800;
		else
			entityModeScale = ((int)(entityModeScale/25))*25;

		if(entityModeScale < 100)
			entityModeScale = 100;
	}
	else
		entityModeScale = 1;

	///////////////// scaling done //////////////////
	return entityModeScale;
}

EntityItem* WorksheetScene::getEntityModeEntity() const
{
	return entityModeEntity;
}

EntityItem* WorksheetScene::getPlotModeEntity() const
{
	return plotModeEntity;
}

void WorksheetScene::clearPlot()
{
	QList<QGraphicsItem *> entityItemsList = plot->childItems();
	for(int i=0; i<entityItemsList.count(); i++) 
	{
		QGraphicsItem *item = entityItemsList.at(i);
        if(item->type() == WorksheetItem_Compass || item->type() == WorksheetItem_VaastuPurush
                || item->type() == WorksheetItem_Road || item->type() == WorksheetItem_ZonesItem)
			continue;
		removeItem(item);
		delete item;
	}

	QList<QGraphicsItem *> itemsList = items();
	for(int i=0; i<itemsList.count(); i++) 
	{
		QGraphicsItem *item = itemsList.at(i);
        if(item->type() != WorksheetItem_Plot && item->type() != WorksheetItem_Compass && item->type() != WorksheetItem_VaastuPurush
                && item->type() != WorksheetItem_Road && item->type() != WorksheetItem_ZonesItem)
		{
			removeItem(item);
			delete item;
		}
	}
}

void WorksheetScene::plotSizeChanged()
{
	QList<QGraphicsItem *> plotChildren = plot->childItems();
	if(plotChildren.count() > 1 && plot->getPixelPerInch() > 0 && plot->getOldPixelPerInch() > 0)
	{
		layoutData->convertPixelDataToInch(plot->getOldPixelPerInch());
		layoutData->convertInchDataToPixel(plot->getPixelPerInch());

		if(currentViewMode == ViewMode_Plot)
		{
			if(viewWindowType == ViewWindowType_MainWindow || viewWindowType == ViewWindowType_FullScreen)
				showFloorLayout(layoutData->getActiveFloorNumber());
			else if(viewWindowType == ViewWindowType_Preview)
			{
				QList<QGraphicsItem *>entitiesList = plot->childItems();
				for(int e=0; e<entitiesList.count(); e++)
				{
					if(entitiesList.at(e)->type() != WorksheetItem_Entity)
						continue;

					EntityItem *entItem = (EntityItem *)entitiesList.at(e);
					QRectF rectInInch = appData->mapRectToInch(entItem->rect(), plot->getOldPixelPerInch());
					QRectF rectInPix = appData->mapRectFromInch(rectInInch, plot->getPixelPerInch());

					QPointF pointInInch = appData->mapPosToInch(entItem->pos(), plot->getOldPixelPerInch());
					QPointF pointInPix = appData->mapPosFromInch(pointInInch, plot->getPixelPerInch());

					entItem->setRect(rectInPix);
					entItem->setPos(pointInPix);

				}
			}
		}
		else if (currentViewMode == ViewMode_Entity)
		{
			if(entityModeEntity != NULL)
			{
				QRectF rectInInch = appData->mapRectToInch(entityModeEntity->rect(), plot->getOldPixelPerInch());
				QRectF rectInPix = appData->mapRectFromInch(rectInInch, plot->getPixelPerInch());
				entityModeEntity->setRect(rectInPix);
				QList<QGraphicsItem *>objectsList = entityModeEntity->childItems();
				for (int i=0; i<objectsList.size(); i++)
				{
					QGraphicsItem *item = objectsList.at(i);
					if(item->type() == WorksheetItem_Object)
					{
						rectInInch = appData->mapRectToInch(((QGraphicsRectItem *)item)->rect(), plot->getOldPixelPerInch());
						rectInPix = appData->mapRectFromInch(rectInInch, plot->getPixelPerInch());

						QPointF pointInInch = appData->mapPosToInch(item->pos(), plot->getOldPixelPerInch());
						QPointF pointInPix = appData->mapPosFromInch(pointInInch, plot->getPixelPerInch());

						((QGraphicsRectItem *)item)->setRect(rectInPix);
						item->setPos(pointInPix);
					}
					else if(item->type() == WorksheetItem_Line)
					{
						QLineF lineInPix = ((QGraphicsLineItem *)item)->line();
						QPointF p1InInch = appData->mapPosToInch(lineInPix.p1(), plot->getOldPixelPerInch());
						QPointF p2InInch = appData->mapPosToInch(lineInPix.p2(), plot->getOldPixelPerInch());

						QPointF p1InPix = appData->mapPosFromInch(p1InInch, plot->getPixelPerInch());
						QPointF p2InPix = appData->mapPosFromInch(p2InInch, plot->getPixelPerInch());

						((QGraphicsLineItem *)item)->setLine(QLineF(p1InPix, p2InPix));
					}
					else if(item->type() == WorksheetItem_Text)
					{
						QPointF posInInch = appData->mapPosToInch(item->pos(), plot->getOldPixelPerInch());
						QPointF posInPix = appData->mapPosFromInch(posInInch, plot->getPixelPerInch());

						item->setPos(posInPix);
					}
				}
			
				if(views().count() > 0)
				{
                    int curScale = views().at(0)->transform().m11() * 100;
					//appData->mainWindow->scaleChanged(QString::number(curScale) + "%");
					emit plotResizeScaleChanged(QString::number(curScale) + "%");
				}
			}
		}	
	}
}

bool WorksheetScene::showFloorLayout(const int &floorNo, const bool &showObjects)
{
	bool returnValue = false;
	int floorIndex = layoutData->getFloorIndex(floorNo);
	if(floorIndex >= 0)
	{
		clearPlot();
		setAllItemsAuspeciousness(floorNo);
		FloorLayout floorLayout = layoutData->floors[floorIndex];
		int entitiesCount = floorLayout.entities.count();
		for(int i=0; i<entitiesCount; i++)
		{
			EntityData entData = floorLayout.entities[i];
			addEntityInPlotMode(entData, showObjects, false);
		}

		int j=0;
		int textsCount = floorLayout.texts.count();
		for(j=0; j<textsCount; j++)
		{
			TextData textData = floorLayout.texts[j];
			TextItem *textItem = new TextItem(plot, ViewMode_Plot);
			textItem->setPlainText(textData.getText());

			QFont textFont(textData.getFontName(), textData.getFontSize());
			textFont.setBold(textData.getBold());
			textFont.setItalic(textData.getItalic());
			textFont.setUnderline(textData.getUnderline());

			textItem->setFont(textFont);
			textItem->setFontPointSize(textData.getFontSize());
			textItem->setItemSeqNo(textData.getSequenceNo());
			textItem->setZValue(textData.getZValue());
			textItem->setRotationAngle(textData.getAngle(), true);
			textItem->setPos(textData.getPos());

            connect(textItem, SIGNAL(lostFocus(TextItem*)), this, SLOT(editorLostFocus(TextItem*)));
		}


		int linesCount = floorLayout.lines.count();
		for(j=0; j<linesCount; j++)
		{
			LineData lineData = floorLayout.lines[j];
			LineItem *lineItem = new LineItem(plot, ViewMode_Plot);
			lineItem->setItemSeqNo(lineData.getSequenceNo());
			lineItem->setLine(lineData.getLine());
			lineItem->setZValue(lineData.getZValue());
			lineItem->setPos(lineData.getPos());
			lineItem->setPos(lineData.getPos());
			connect(lineItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
		}

		returnValue = true;
	}

	return returnValue;
}

bool WorksheetScene::addEntityInPlotMode(const EntityData &entData, const bool &showObjects, const bool &selectIt)
{
	bool returnValue = false;
	EntityItem *entityItem = new EntityItem(ViewWindowType_MainWindow, plot);
	entityItem->setItemType(entData.getEntityType());
	entityItem->setItemSeqNo(entData.getSequenceNo());
	entityItem->setIsPrinting(isPrinting);

	entityItem->setRect(0,0, entData.getSize().width(), entData.getSize().height());
	entityItem->setRotationAngle(entData.getAngle(), true);
	entityItem->setEntityNamePos(entData.getEntityNamePos());
	entityItem->setZValue(entData.getZValue());
	entityItem->setPos(entData.getPos());
	entityItem->flipItem(entData.isHorizontalFlipped(), entData.isVerticalFlipped());
	entityItem->setEntityAuspiciousness(entData.getEntityAuspeciousness());

	bool showObjectsInEntityMode = showObjects;
#ifdef Feature_AllowOnlyDoorsAndWindows
	showObjectsInEntityMode = false;
#endif

	//if(showObjectsInEntityMode == true)
	{
		int j=0;
		int objectsCount = entData.objects.count();
		for(j=0; j<objectsCount; j++)
		{
			ObjectData objData = entData.objects.at(j);
			if(showObjectsInEntityMode == false)
			{
				if(isDoorOrWindow(objData.getObjectType()) == false)
					continue;
			}

			ObjectItem *objectItem = new ObjectItem(entityItem, ViewMode_Plot, ViewWindowType_MainWindow);
			objectItem->setItemType(objData.getObjectType());
			objectItem->setItemSeqNo(objData.getSequenceNo());
			//addItem(objectItem);	//Nitin 29 Apr 2010
			objectItem->setRect(QRectF(0,0,objData.getSize().width(), objData.getSize().height()));
			objectItem->setRotationAngle(objData.getAngle(), true);
			objectItem->setZValue(objData.getZValue());
			objectItem->setPos(objData.getPos());
			objectItem->flipItem(objData.isHorizontalFlipped(), objData.isVerticalFlipped());

			connect(objectItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
            connect(objectItem, SIGNAL(itemRotated(double)), this, SIGNAL(objectRotated(double)));
            connect(objectItem, SIGNAL(itemFlipped(bool,bool)), this, SIGNAL(objectFlipped(bool,bool)));
		}

		int textsCount = entData.texts.count();
		for(j=0; j<textsCount; j++)
		{
			TextData textData = entData.texts.at(j);
			TextItem *textItem = new TextItem(entityItem, ViewMode_Plot);
			textItem->setPlainText(textData.getText());
			QFont textFont(textData.getFontName(), textData.getFontSize());
			textFont.setBold(textData.getBold());
			textFont.setItalic(textData.getItalic());
			textFont.setUnderline(textData.getUnderline());
			textItem->setFont(textFont);
			textItem->setFontPointSize(textData.getFontSize());
			textItem->setItemSeqNo(textData.getSequenceNo());
			textItem->setZValue(textData.getZValue());
			textItem->setRotationAngle(textData.getAngle(), true);
			textItem->setPos(textData.getPos());

            connect(textItem, SIGNAL(lostFocus(TextItem*)), this, SLOT(editorLostFocus(TextItem*)));
		}


		int linesCount = entData.lines.count();
		for(j=0; j<linesCount; j++)
		{
			LineData lineData = entData.lines.at(j);
			LineItem *lineItem = new LineItem(entityItem, ViewMode_Plot);
			lineItem->setItemSeqNo(lineData.getSequenceNo());
			lineItem->setLine(lineData.getLine());
			lineItem->setZValue(lineData.getZValue());
			lineItem->setPos(lineData.getPos());
			lineItem->setPos(lineData.getPos());
			connect(lineItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
		}
	}

	connect(entityItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
	connect(entityItem, SIGNAL(viewModeChanged(int)), this, SLOT(viewModeChanged(int)));
    connect(entityItem, SIGNAL(itemRotated(double)), this, SIGNAL(entityRotated(double)));
    connect(entityItem, SIGNAL(itemFlipped(bool,bool)), this, SIGNAL(entityFlipped(bool,bool)));

	if(selectIt)
		entityItem->setSelected(true);

	returnValue = true;
	return returnValue;
}

bool WorksheetScene::addObjectInEntityMode(const ObjectData &objData, const bool &showObjects, const bool &selectIt)
{
	bool showObjectsInEntityMode = showObjects;
#ifdef Feature_AllowOnlyDoorsAndWindows
	showObjectsInEntityMode = false;
#endif
	if(showObjectsInEntityMode == false)
	{
		if(isDoorOrWindow(objData.getObjectType()) == false)
			return false;
	}

	ObjectItem *objectItem = new ObjectItem(entityModeEntity, ViewMode_Entity, ViewWindowType_MainWindow);
	objectItem->setItemType(objData.getObjectType());
	objectItem->setItemSeqNo(objData.getSequenceNo());
	objectItem->setRect(QRectF(0,0,objData.getSize().width(), objData.getSize().height()));
	objectItem->setRotationAngle(objData.getAngle(), true);
	objectItem->setZValue(objData.getZValue());
	objectItem->setPos(objData.getPos());
	objectItem->flipItem(objData.isHorizontalFlipped(), objData.isVerticalFlipped());

	connect(objectItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));
    connect(objectItem, SIGNAL(itemRotated(double)), this, SIGNAL(objectRotated(double)));
    connect(objectItem, SIGNAL(itemFlipped(bool,bool)), this, SIGNAL(objectFlipped(bool,bool)));

	if(selectIt)
		objectItem->setSelected(true);

	return true;
}

bool WorksheetScene::addLine(const LineData &lineData, const int &mode, const bool &selectIt)
{
	LineItem *lineItem;
	if(mode == ViewMode_Plot)
		lineItem = new LineItem(plot, ViewMode_Plot);
	else
		lineItem = new LineItem(entityModeEntity, ViewMode_Plot);

	lineItem->setItemSeqNo(lineData.getSequenceNo());
	lineItem->setLine(lineData.getLine());
	lineItem->setZValue(lineData.getZValue());
	lineItem->setPos(lineData.getPos());
	lineItem->setPos(lineData.getPos());
	connect(lineItem, SIGNAL(itemGeometryChanged()), this, SLOT(itemChanged()));

	if(selectIt)
		lineItem->setSelected(true);

	return true;
}

bool WorksheetScene::addText(const TextData &textData, const int &mode, const bool &selectIt)
{
	TextItem *textItem;
	if(mode == ViewMode_Plot)
		textItem = new TextItem(plot, ViewMode_Plot);
	else
		textItem = new TextItem(entityModeEntity, ViewMode_Entity);

	textItem->setPlainText(textData.getText());

	QFont textFont(textData.getFontName(), textData.getFontSize());
	textFont.setBold(textData.getBold());
	textFont.setItalic(textData.getItalic());
	textFont.setUnderline(textData.getUnderline());

	textItem->setFont(textFont);
	textItem->setFontPointSize(textData.getFontSize());
	textItem->setItemSeqNo(textData.getSequenceNo());
	textItem->setZValue(textData.getZValue());
	textItem->setRotationAngle(textData.getAngle(), true);
	textItem->setPos(textData.getPos());

	connect(textItem, SIGNAL(lostFocus(TextItem*)), this, SLOT(editorLostFocus(TextItem*)));

	if(selectIt)
		textItem->setSelected(true);

	return true;
}

// void WorksheetScene::setAllItemsAuspeciousness(const int &floorNo)
// {
// 	byte entityAuspiciousness;
// 	LayoutData tmpLayoutData = *layoutData;
// 	Graphics g;
// 	QVector<QPolygonF> gridCells(81);
// 	QRectF rect(0,0,910,910);
// 	int floorIndex = layoutData->getFloorIndex(floorNo);

// 	double pixelPerInch = Graphics::getPixelPerInch(layoutData->getShape(), layoutData->getSubShape(),
// 		rect, layoutData->getSidesLength(), layoutData->getDiagonalsLength());

// 	tmpLayoutData.convertInchDataToPixel(pixelPerInch);


// 	QPolygonF shapePolygon;
// 	Graphics::getPolygon(tmpLayoutData.getShape(), tmpLayoutData.getSubShape(), pixelPerInch,
// 		tmpLayoutData.getSidesLength(), tmpLayoutData.getDiagonalsLength(),&shapePolygon);

//     g.calculateEkashitiGrid(tmpLayoutData.getNorthAngle(), tmpLayoutData.getShape(), tmpLayoutData.getSubShape(), shapePolygon, 1, tmpLayoutData.getVaastuGridAreaConsideration(), tmpLayoutData.getDirectionTiltConsideration(), layoutData->getExtendOutPadas(), tmpLayoutData.getCalculationOptions().ignoreTiltUpto, &gridCells);

// 	/*
// 	DirectionTiltConsideration tiltConsideration = g.getDirectionTiltConsideration(tmpLayoutData.getNorthAngle(), tmpLayoutData.getDirectionTiltConsideration());
// 	switch(tiltConsideration)
// 	{
// 	case DirectionTilt_ZeroTilt:
// 		{
// 			EkashitiGridZeroTilt grid;
// 			grid.calculateGrid(tmpLayoutData.getNorthAngle(), tmpLayoutData.getShape(), tmpLayoutData.getSubShape(), shapePolygon, tmpLayoutData.getVaastuGridAreaConsideration(), &gridCells, appData->mainWindow->topLayout()->getExtendOutPadas());
// 		}
// 		break;
// 	case DirectionTilt_BestFit:
// 		{
// 			EkashitiGridBestFit grid;
// 			grid.calculateGrid(tmpLayoutData.getNorthAngle(), tmpLayoutData.getShape(), tmpLayoutData.getSubShape(), shapePolygon, tmpLayoutData.getVaastuGridAreaConsideration(), &gridCells, appData->mainWindow->topLayout()->getExtendOutPadas());
// 		}
// 		break;
// 	case DirectionTilt_CompressFit:
// 		{
// 			EkashitiGridCompressFit grid;
// 			grid.calculateGrid(tmpLayoutData.getNorthAngle(), tmpLayoutData.getShape(), tmpLayoutData.getSubShape(), shapePolygon, tmpLayoutData.getVaastuGridAreaConsideration(), &gridCells, appData->mainWindow->topLayout()->getExtendOutPadas());
// 		}
// 		break;
// 	}
// 	*/
// 	int entitiesCount = tmpLayoutData.floors[floorIndex].entities.count();
// //	if(tiltConsideration != DirectionTilt_Undefined)	//Entity Auspeciousness
// 	{
// 		for(int entityIndex=0; entityIndex < entitiesCount; entityIndex++)
// 		{
//             EntityData tmpEntityData = tmpLayoutData.floors[floorIndex].entities[entityIndex];////ToDo : issue
// 			//QPolygonF entityPolygon(tmpEntityData.getGeometryAfterRotation());
// 			QPolygonF entityPolygon = appData->getRotatedRect(QRectF(tmpEntityData.getPos(), tmpEntityData.getSize()), tmpEntityData.getAngle());
// 			entityAuspiciousness = appData->getEntityAuspiciousness(tmpEntityData.getEntityType(), entityPolygon , &gridCells, shapePolygon);
			
// 			EntityData &entData = layoutData->floors[floorIndex].entities[entityIndex];
// 			entData.setEntityAuspeciousness(entityAuspiciousness);
// 			layoutData->floors[floorIndex].entities.updateData(entData);
// 			//resultStr += appData->spelling.getAuspeciousnessStr(entityAuspiciousness, tagParams.X);
// 		}
// 	}
// }

// Strengthen guards in setAllItemsAuspeciousness to avoid NaN PPI or invalid polygons

void WorksheetScene::setAllItemsAuspeciousness(const int &floorNo)
{
    byte entityAuspiciousness;
    LayoutData tmpLayoutData = *layoutData;   // calculations only
    Graphics g;
    QVector<QPolygonF> gridCells(81);
    QRectF rect(0,0,910,910);
    const int floorIndex = layoutData->getFloorIndex(floorNo);

    // 1) PPI with fallbacks
    double pixelPerInch = 0.0;
    if (layoutData->getShape() == Shape_Custom) {
        pixelPerInch = plot->getPixelPerInch();
        if (!(std::isfinite(pixelPerInch)) || pixelPerInch <= 0.0)
            pixelPerInch = Graphics::getPixelPerInchCustom(layoutData, rect, 15.0, 15.0);
        if (!(std::isfinite(pixelPerInch)) || pixelPerInch <= 0.0)
            pixelPerInch = 96.0;
    } else {
        pixelPerInch = Graphics::getPixelPerInch(layoutData->getShape(), layoutData->getSubShape(), rect, layoutData->getSidesLength(), layoutData->getDiagonalsLength());
        if (!(std::isfinite(pixelPerInch)) || pixelPerInch <= 0.0)
            pixelPerInch = 96.0;
    }

    // 2) Convert to pixels for temporary copy
    tmpLayoutData.convertInchDataToPixel(pixelPerInch);

    // 3) (Removed placeholder seeding for custom shape: do not inject fake polygon here)

    // 4) Build plot polygon
    QPolygonF shapePolygon;
    if (layoutData->getShape() == Shape_Custom) {
        // IMPORTANT: use the ORIGINAL layoutData (not tmpLayoutData) for custom shapes
        Graphics::getCustomPolygon(layoutData, pixelPerInch, &shapePolygon);

        /*qDebug() << "[WS] custom poly size:" << shapePolygon.size()
                 << "bbox:" << shapePolygon.boundingRect()
                 << "ppi:" << pixelPerInch;*/

        if (!shapePolygon.isEmpty())
            plot->setCustomBoundaryPolygon(shapePolygon);
        else {
            // Optional fallback using tmpLayoutData
            QPolygonF altPoly;
            Graphics::getCustomPolygon(&tmpLayoutData, pixelPerInch, &altPoly);
            if (!altPoly.isEmpty()) {
                plot->setCustomBoundaryPolygon(altPoly);
                shapePolygon = altPoly;
            }
        }
    } else {
        Graphics::getPolygon(tmpLayoutData.getShape(), tmpLayoutData.getSubShape(), pixelPerInch, tmpLayoutData.getSidesLength(), tmpLayoutData.getDiagonalsLength(), &shapePolygon);
    }

    // // If still no polygon, bail out safely
    // if (shapePolygon.isEmpty()) {
    //     qWarning() << "[WS] Plot polygon is empty; skipping auspiciousness calculation";
    //     return;
    // }

    // 5) Compute grid and auspiciousness using the polygon we just built
    g.calculateEkashitiGrid(tmpLayoutData.getNorthAngle(), tmpLayoutData.getShape(), tmpLayoutData.getSubShape(), shapePolygon, 1, tmpLayoutData.getVaastuGridAreaConsideration(),
                            tmpLayoutData.getDirectionTiltConsideration(), layoutData->getExtendOutPadas(), tmpLayoutData.getCalculationOptions().ignoreTiltUpto, &gridCells);

    const int entitiesCount = tmpLayoutData.floors[floorIndex].entities.count();
    for (int entityIndex = 0; entityIndex < entitiesCount; ++entityIndex)
    {
        const EntityData tmpEntityData = tmpLayoutData.floors[floorIndex].entities[entityIndex];

        // Guard invalid rects BEFORE rotation to avoid NaN transforms
        const QRectF er(QPointF(tmpEntityData.getPos()), QSizeF(tmpEntityData.getSize()));
        const bool rectFinite =
            std::isfinite(er.x()) && std::isfinite(er.y()) &&
            std::isfinite(er.width()) && std::isfinite(er.height()) &&
            er.width() > 0.0 && er.height() > 0.0;
        double angle = tmpEntityData.getAngle();
        if (!std::isfinite(angle)) angle = 0.0;

        if (!rectFinite) {
            // Skip uninitialized/bad entity geometry
            continue;
        }

        const QPolygonF entityPolygon = appData->getRotatedRect(er, angle);
        if (entityPolygon.isEmpty()) continue;

        entityAuspiciousness = appData->getEntityAuspiciousness(tmpEntityData.getEntityType(), entityPolygon, &gridCells, shapePolygon);

        EntityData &entData = layoutData->floors[floorIndex].entities[entityIndex];
        entData.setEntityAuspeciousness(entityAuspiciousness);
        layoutData->floors[floorIndex].entities.updateData(entData);
    }
}

bool WorksheetScene::setCurrentEntity(const int &entSeqNo)
{
	bool returnValue = false;
	EntityItem *tmpEntItem = getEntityItem(entSeqNo);
	if(tmpEntItem != NULL)
	{
		currentItem = tmpEntItem;
		returnValue = true;
	}

	return returnValue;
}

bool WorksheetScene::scaleEntity(const double &newScale)
{
	bool returnValue = false;
	if(entityModeEntity != NULL)
	{
        QTransform viewTransform = entityModeEntity->transform();  // Use transform() instead of matrix()
        entityModeEntity->setTransform(QTransform());              // Replaces resetMatrix()
#ifdef QT4
        entityModeEntity->translate(viewMatrix.dx(), viewMatrix.dy());
		entityModeEntity->scale(newScale, newScale);
#else
        entityModeEntity->setTransformOriginPoint(viewTransform.m31(), viewTransform.m32());
        entityModeEntity->setScale(newScale);
#endif

		returnValue = true;
	}
	return returnValue;
}

void WorksheetScene::deleteItems()
{
	deleteSelectedItems();
}

bool WorksheetScene::deleteSelectedItems()
{
	bool isItemDeleted = false;
	QUndoCommand *multipleDeleteCommand = new QUndoCommand;
	foreach (QGraphicsItem *item, selectedItems()) 
	{
		if(item->type() == WorksheetItem_Entity)
		{
 			EntityItem *itemToDelete = qgraphicsitem_cast<EntityItem *>(item);
// 			layoutData->floors[layoutData->getActiveFloorIndex()].entities.deleteData(itemToDelete->getItemSeqNo());
			EntityDeleteCommand *entityDeleteCommand = NULL;
			entityDeleteCommand = new EntityDeleteCommand(entityManager, layoutData->getActiveFloorNumber(), itemToDelete, multipleDeleteCommand);
			isItemDeleted = true;
		}
		else if(item->type() == WorksheetItem_Object)
		{
 		//	EntityItem *parentEntityItem = qgraphicsitem_cast<EntityItem *>(item->parentItem());
 			ObjectItem *itemToDelete = qgraphicsitem_cast<ObjectItem *>(item);
// 			EntityData entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(parentEntityItem->getItemSeqNo());
// 			entData.objects.deleteData(itemToDelete->getItemSeqNo());
// 			layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);
			ObjectDeleteCommand *objectDeleteCommand = NULL;
			objectDeleteCommand = new ObjectDeleteCommand(objectManager, layoutData->getActiveFloorNumber(), itemToDelete, multipleDeleteCommand);
			isItemDeleted = true;
		}
		else if(item->type() == WorksheetItem_Text)
		{
			TextItem *itemToDelete = qgraphicsitem_cast<TextItem *>(item);
	/*
		EntityItem *parentEntityItem = qgraphicsitem_cast<EntityItem *>(item->parentItem());
	
				if(itemToDelete->textInteractionFlags() == Qt::NoTextInteraction)
				{
					if(itemToDelete->parentItem()->type() == WorksheetItem_Entity)
					{
						EntityData entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(parentEntityItem->getItemSeqNo());
						entData.texts.deleteData(itemToDelete->getItemSeqNo());
						layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);
						isItemDeleted = true;
					}
					else
					{
						FloorLayout floorLayout = layoutData->floors[layoutData->getActiveFloorIndex()];
						floorLayout.texts.deleteData(itemToDelete->getItemSeqNo());
						layoutData->floors.updateData(floorLayout);	
						isItemDeleted = true;
					}
				}
				else
				{
					continue;
				}*/

			if(itemToDelete->textInteractionFlags() == Qt::NoTextInteraction)
			{
				TextDeleteCommand *textDeleteCommand = NULL;
				textDeleteCommand = new TextDeleteCommand(textManager, layoutData->getActiveFloorNumber(), itemToDelete, multipleDeleteCommand);
				isItemDeleted = true;
			}
		}
		else if(item->type() == WorksheetItem_Line)
		{
		//	EntityItem *parentEntityItem = qgraphicsitem_cast<EntityItem *>(item->parentItem());
			LineItem *itemToDelete = qgraphicsitem_cast<LineItem *>(item);
// 			if(itemToDelete->parentItem()->type() == WorksheetItem_Entity)
// 			{
// 				EntityData entData = layoutData->floors[layoutData->getActiveFloorIndex()].entities.getData(parentEntityItem->getItemSeqNo());
// 				entData.lines.deleteData(itemToDelete->getItemSeqNo());
// 				layoutData->floors[layoutData->getActiveFloorIndex()].entities.updateData(entData);
// 				isItemDeleted = true;
// 			}
// 			else
// 			{
// 				FloorLayout floorLayout = layoutData->floors[layoutData->getActiveFloorIndex()];
// 				floorLayout.lines.deleteData(itemToDelete->getItemSeqNo());
// 				layoutData->floors.updateData(floorLayout);
// 				isItemDeleted = true;
// 			}

			LineDeleteCommand *lineDeleteCommand = NULL;
			lineDeleteCommand = new LineDeleteCommand(lineManager, layoutData->getActiveFloorNumber(), itemToDelete, multipleDeleteCommand);
			isItemDeleted = true;

		}
// 		if(isItemDeleted)
// 		{
// 			removeItem(item);
// 			delete item;
// 		}
	}

	if(multipleDeleteCommand->childCount() > 0)
		getUndoStack()->push(multipleDeleteCommand);

	if(isItemDeleted)
	{
		appData->mainWindow->layoutDataHasBeenModified();
		appData->mainWindow->itemsDeleted();
		//layoutData->convertPixelDataToInch(plot->getPixelPerInch());
	}

	update();
	return isItemDeleted;
}

EntityItem* WorksheetScene::getEntityItem(const int &entityItemSeqNo)
{
	EntityItem *entityItem = NULL;

	if(entityModeEntity != NULL && entityModeEntity->getItemSeqNo() == entityItemSeqNo)
		entityItem = entityModeEntity;

	if(entityItem == NULL)
	{
		QList<QGraphicsItem *> allItems = plot->childItems();
		int itemsCount = allItems.size();
		for(int i=0; i<itemsCount; i++)
		{
			if(allItems.at(i)->type() == WorksheetItem_Entity)
			{
				entityItem = (EntityItem *)allItems.at(i);
				if(entityItem->getItemSeqNo() == entityItemSeqNo)
					break;
				else
					entityItem = NULL;
			}
		}
	}
	return entityItem;
}

ObjectItem* WorksheetScene::getObjectItem(const int &parentEntitySeqNo, const int &objectItemSeqNo)
{
	ObjectItem *objectItem = NULL;
	EntityItem *parentEntityItem = NULL;
	if(entityModeEntity != NULL && entityModeEntity->getItemSeqNo() == parentEntitySeqNo)
		parentEntityItem = entityModeEntity;
	else
		parentEntityItem = getEntityItem(parentEntitySeqNo);

	if(parentEntityItem != NULL)
	{
		QList<QGraphicsItem *> allObjectItems = parentEntityItem->childItems();
		int itemsCount = allObjectItems.size();
		for(int i=0; i<itemsCount; i++)
		{
			if(allObjectItems.at(i)->type() == WorksheetItem_Object)
			{
				objectItem = (ObjectItem *)allObjectItems.at(i);
				if(objectItem->getItemSeqNo() == objectItemSeqNo)
					break;
				else
					objectItem = NULL;
			}
		}
	}
	return objectItem;
}

LineItem* WorksheetScene::getLineItem(const int &parentEntitySeqNo, const int &lineItemSeqNo)
{
	LineItem *lineItem = NULL;
	EntityItem *parentEntityItem = NULL;
	QList<QGraphicsItem *> allItems;
	if(parentEntitySeqNo > 0)
	{
		if(entityModeEntity != NULL && entityModeEntity->getItemSeqNo() == parentEntitySeqNo)
			parentEntityItem = entityModeEntity;
		else
			parentEntityItem = getEntityItem(parentEntitySeqNo);

		if(parentEntityItem != NULL)
		{
			allItems = parentEntityItem->childItems();
		}
	}
	else
	{
		allItems = plot->childItems();
	}

	int itemsCount = allItems.size();
	for(int i=0; i<itemsCount; i++)
	{
		if(allItems.at(i)->type() == WorksheetItem_Line)
		{
			lineItem = (LineItem *)allItems.at(i);
			if(lineItem->getItemSeqNo() == lineItemSeqNo)
				break;
			else
				lineItem = NULL;
		}
	}
	return lineItem;
}

TextItem* WorksheetScene::getTextItem(const int &parentEntitySeqNo, const int &textItemSeqNo)
{
	TextItem *textItem = NULL;
	EntityItem *parentEntityItem = NULL;
	QList<QGraphicsItem *> allItems;
	if(parentEntitySeqNo > 0)
	{
		if(entityModeEntity != NULL && entityModeEntity->getItemSeqNo() == parentEntitySeqNo)
			parentEntityItem = entityModeEntity;
		else
			parentEntityItem = getEntityItem(parentEntitySeqNo);

		if(parentEntityItem != NULL)
		{
			allItems = parentEntityItem->childItems();
		}
	}
	else
	{
		allItems = plot->childItems();
	}

	int itemsCount = allItems.size();
	for(int i=0; i<itemsCount; i++)
	{
		if(allItems.at(i)->type() == WorksheetItem_Text)
		{
			textItem = (TextItem *)allItems.at(i);
			if(textItem->getItemSeqNo() == textItemSeqNo)
				break;
			else
				textItem = NULL;
		}
	}
	return textItem;
}


void WorksheetScene::pasteEntity(const EntityData &entityData, QUndoCommand *parent)
{
	EntityPasteCommand *entityPasteCommand = NULL;
	entityPasteCommand = new EntityPasteCommand(entityManager, layoutData->getActiveFloorNumber(), entityData, parent);
}

void WorksheetScene::pasteObject(const ObjectData &objectData, QUndoCommand *parent)
{
	ObjectPasteCommand *entityPasteCommand = NULL;
	entityPasteCommand = new ObjectPasteCommand(objectManager, layoutData->getActiveFloorNumber(), entityModeEntity->getItemSeqNo(), objectData, parent);
}

void WorksheetScene::pasteLine(const LineData &lineData, QUndoCommand *parent)
{
	LinePasteCommand *linePasteCommand = NULL;
	if(currentViewMode == ViewMode_Plot)
		linePasteCommand = new LinePasteCommand(lineManager, layoutData->getActiveFloorNumber(), -1, lineData, parent);
	else
		linePasteCommand = new LinePasteCommand(lineManager, layoutData->getActiveFloorNumber(), entityModeEntity->getItemSeqNo(), lineData, parent);
}

void WorksheetScene::pasteText(const TextData &textData, QUndoCommand *parent)
{
	TextPasteCommand *textPasteCommand = NULL;
	if(currentViewMode == ViewMode_Plot)
		textPasteCommand = new TextPasteCommand(textManager, layoutData->getActiveFloorNumber(), -1, textData, parent);
	else
		textPasteCommand = new TextPasteCommand(textManager, layoutData->getActiveFloorNumber(), entityModeEntity->getItemSeqNo(), textData, parent);
}

