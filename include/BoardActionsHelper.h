#ifndef __BOARD_ACTIONS_HELPER_H__
#define __BOARD_ACTIONS_HELPER_H__

#include <QMap>
#include <QObject>
#include <QPair>
#include <QPixmap>
#include <QSize>

#include "Piece.h"

class QString;
class IView;

class BoardActionsHelper : public QObject
{
  Q_OBJECT
  public:
    BoardActionsHelper(QObject *parent = NULL);
    ~BoardActionsHelper();

    static BoardActionsHelper * instance();
    static void nullify();

    void initPixmaps(const QSize &targetSize);
    void markCell(int, int, Piece);
    void clearBoard();
    void init(IView *);

  private:
    const QPixmap & iconForPiece(Piece p);
    void markCell(int, int, const QPixmap &);

    QMap<QString, QPair<int, int> > cellMap;
    IView * _backingView;
    QPixmap _xPixmap;
    QPixmap _oPixmap;
    QPixmap _blankPixmap;
    QSize _pixmapSize;
    bool _pixmapsInitialized;

    static BoardActionsHelper * _instance;

  signals:
    void setContent11(QPixmap);
    void setContent12(QPixmap);
    void setContent13(QPixmap);
    void setContent21(QPixmap);
    void setContent22(QPixmap);
    void setContent23(QPixmap);
    void setContent31(QPixmap);
    void setContent32(QPixmap);
    void setContent33(QPixmap);

  public slots:
    void clear();
    void cellClicked();
};

#endif // __BOARD_ACTIONS_HELPER_H__
