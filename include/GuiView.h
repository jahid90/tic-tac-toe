#ifndef __GUI_VIEW_H__
#define __GUI_VIEW_H__

#include "IView.h"

class QApplication;
class QTimer;
class QtBoardView;
class BoardActionsHelper;

class GuiView : public IView
{
  public:
    void init();
    void reset();
    void markCell(int, int, Piece);
    void clearCell(int, int);
    void setStatusMessage(std::string);
    void waitForMove();
    void freezeView();
    void scheduleDelayedAction(int delayMs, std::function<void()> action) override;

    ~GuiView();
    GuiView();

  private:
    void cancelPendingAction();

    QApplication * _app;
    QtBoardView * _guiBoard;
    BoardActionsHelper * _helper;
    QTimer * _moveTimer;
    std::function<void()> _pendingAction;
};

#endif // __GUI_VIEW_H__
