#ifndef __IVIEWS_H__
#define __IVIEWS_H__

#include <functional>

#include "CommonIncludes.h"

enum class Piece;

class IView
{
  public:
    IView();
    virtual ~IView();

    virtual void init() = 0;
    virtual void reset() = 0;
    virtual void markCell(int, int, Piece) = 0;
    virtual void clearCell(int, int) = 0;
    virtual void setStatusMessage(std::string) = 0;
    virtual void waitForMove() = 0;
    virtual void freezeView() = 0;
    virtual void scheduleDelayedAction(int delayMs, std::function<void()> action);

    class Listener
    {
      public:
        virtual ~Listener() = default;
        virtual void cellSelected(int, int) = 0;
    };

    void attachListener(Listener *);
    void detachlistener();
    void notify(int, int);

  private:
    Listener * _listener;
};

#endif // __IVIEWS_H__
