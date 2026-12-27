#include "GuiView.h"

#include <QApplication>
#include <QIcon>
#include <QObject>
#include <QString>
#include <QTimer>

#include "ArgumentsParser.h"
#include "BoardActionsHelper.h"
#include "GameController.h"
#include "QtBoardView.h"
#include "Utils.h"
#include "ui_board.h"

void
GuiView::init()
{
  int argc = ArgumentsParser::instance()->getArgc();
  char ** argv = ArgumentsParser::instance()->getArgv();

  _helper = BoardActionsHelper::instance();
  _helper->init( this );

  if ( DEBUG )
    std::cerr << "received arguments" << std::endl;
  
  _app = new QApplication(argc, argv);

  if ( DEBUG )
    std::cerr << "setting app icon" << std::endl;

  QIcon appIcon(":/images/icon");
  _app->setWindowIcon(appIcon);

  _guiBoard = new QtBoardView(NULL);
  _guiBoard->show();

  _moveTimer = new QTimer();
  _moveTimer->setSingleShot(true);
  QObject::connect(_moveTimer, &QTimer::timeout, _moveTimer, [this]() {
    auto action = std::move(_pendingAction);
    _pendingAction = nullptr;
    if (_guiBoard != nullptr)
    {
      _guiBoard->setAllCellsEnabled(true);
    }
    if (action)
    {
      action();
    }
  });

  if ( DEBUG ) 
    std::cerr << "init done. launching gui..." << std::endl;

  _app->exec();
}

GuiView::GuiView()
{
  BoardActionsHelper::nullify();
  _helper = NULL;

  _app = NULL;
  
  _guiBoard = NULL;

  _moveTimer = nullptr;
}

GuiView::~GuiView()
{
  cancelPendingAction();
  delete _moveTimer;
  _moveTimer = nullptr;

  delete _guiBoard;
  _guiBoard = NULL;

  delete _app;
  _app = NULL;

  _helper = NULL;
}

void
GuiView::cancelPendingAction()
{
  if (_moveTimer != nullptr)
  {
    _moveTimer->stop();
  }
  _pendingAction = nullptr;
}

void
GuiView::scheduleDelayedAction(int delayMs, std::function<void()> action)
{
  cancelPendingAction();
  if (_moveTimer == nullptr || delayMs <= 0)
  {
    if (action)
    {
      action();
    }
    return;
  }

  if (_guiBoard != nullptr)
  {
    _guiBoard->setAllCellsEnabled(false);
  }
  _pendingAction = std::move(action);
  _moveTimer->start(delayMs);
}

void
GuiView::reset()
{
  cancelPendingAction();
  _helper->clearBoard();

  _guiBoard->uiboard()->statusbar->showMessage("");
  _guiBoard->setAllCellsEnabled( true );
}

void
GuiView::markCell(int r, int c, Piece p)
{
  _helper->markCell(1 + r, 1 + c, p);
}

void
GuiView::clearCell(int r, int c)
{
  _helper->markCell(1 + r, 1 + c, Piece::BLANK);
}

void
GuiView::setStatusMessage(std::string m)
{
  QString msg(m.c_str());
  _guiBoard->uiboard()->statusbar->showMessage( msg );
}

void
GuiView::waitForMove()
{
  // no-op
}

void
GuiView::freezeView()
{
  cancelPendingAction();
  _guiBoard->setAllCellsEnabled( false );
}
