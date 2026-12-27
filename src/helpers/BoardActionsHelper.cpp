#include "BoardActionsHelper.h"

#include "Board.h"
#include "Cell.h"
#include "CommonIncludes.h"
#include "GameController.h"
#include "IView.h"
#include "Player.h"
#include "QtBoardView.h"
#include "Utils.h"

BoardActionsHelper * BoardActionsHelper::_instance = NULL;

BoardActionsHelper *
BoardActionsHelper::instance()
{
  if ( NULL == _instance )
  {
    _instance = new BoardActionsHelper;
  }

  return _instance;
}

void
BoardActionsHelper::nullify()
{
  delete _instance;
  _instance = NULL;
}

void
BoardActionsHelper::init(IView * view)
{
  _backingView = view;
}

BoardActionsHelper::BoardActionsHelper(QObject * parent)
    : QObject(parent)
    , _backingView(NULL)
    , _pixmapSize(58, 58)
    , _pixmapsInitialized(false)
{
  cellMap.insert("cell_11", qMakePair(1, 1));
  cellMap.insert("cell_12", qMakePair(1, 2));
  cellMap.insert("cell_13", qMakePair(1, 3));
  cellMap.insert("cell_21", qMakePair(2, 1));
  cellMap.insert("cell_22", qMakePair(2, 2));
  cellMap.insert("cell_23", qMakePair(2, 3));
  cellMap.insert("cell_31", qMakePair(3, 1));
  cellMap.insert("cell_32", qMakePair(3, 2));
  cellMap.insert("cell_33", qMakePair(3, 3));
}

BoardActionsHelper::~BoardActionsHelper()
{
  cellMap.clear();
  _backingView = NULL;
}

void
BoardActionsHelper::initPixmaps(const QSize &targetSize)
{
  const QSize size = (targetSize.isValid() && !targetSize.isEmpty())
      ? targetSize
      : QSize(58, 58);

  if (_pixmapsInitialized && _pixmapSize == size)
  {
    return;
  }

  _xPixmap = QPixmap(":/images/x")
      .scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
  _oPixmap = QPixmap(":/images/o")
      .scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
  _blankPixmap = QPixmap(":/images/blank")
      .scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
  _pixmapSize = size;
  _pixmapsInitialized = true;
}

const QPixmap &
BoardActionsHelper::iconForPiece(Piece p)
{
  if (!_pixmapsInitialized)
  {
    initPixmaps(_pixmapSize);
  }

  if (p == Piece::CROSS)
    return _xPixmap;

  if (p == Piece::OH)
    return _oPixmap;

  return _blankPixmap;
}

/* slot */ void
BoardActionsHelper::clear()
{
  if ( DEBUG )
    std::cerr << "received signal to clear board" << std::endl;

  GameController::instance()->reset();
}

void
BoardActionsHelper::clearBoard()
{
  const QPixmap & blankImg = iconForPiece(Piece::BLANK);

  if ( DEBUG )
    std::cerr << "resetting ui" << std::endl;

  emit setContent11(blankImg);
  emit setContent12(blankImg);
  emit setContent13(blankImg);
  emit setContent21(blankImg);
  emit setContent22(blankImg);
  emit setContent23(blankImg);
  emit setContent31(blankImg);
  emit setContent32(blankImg);
  emit setContent33(blankImg);
}

/* slot */ void
BoardActionsHelper::cellClicked()
{
  if (sender() == nullptr || _backingView == nullptr)
  {
    return;
  }

  const QString senderName = sender()->objectName();
  const auto it = cellMap.constFind(senderName);
  if (it == cellMap.constEnd())
  {
    return;
  }

  const int r = it.value().first;
  const int c = it.value().second;

  if ( DEBUG )
    std::cerr << "GUI cell clicked at [" << r << "][" << c << "]" << std::endl;

  _backingView->notify(r, c);
}

void
BoardActionsHelper::markCell(int r, int c, Piece p)
{
  if ( DEBUG )
    std::cerr << "GUI cell marked at [" << r << "][" << c << "]" << std::endl;

  markCell(r, c, iconForPiece(p));
}

void
BoardActionsHelper::markCell(int r, int c, const QPixmap & img)
{
  switch(r)
  {
    case 1:
      switch(c)
      {
        case 1:
          emit setContent11(img);
          break;
        case 2:
          emit setContent12(img);
          break;
        case 3:
          emit setContent13(img);
          break;
      }
      break;

    case 2:
      switch(c)
      {
        case 1:
          emit setContent21(img);
          break;
        case 2:
          emit setContent22(img);
          break;
        case 3:
          emit setContent23(img);
          break;
      }
      break;

    case 3:
      switch(c)
      {
        case 1:
          emit setContent31(img);
          break;
        case 2:
          emit setContent32(img);
          break;
        case 3:
          emit setContent33(img);
          break;
      }
      break;
  }
}
