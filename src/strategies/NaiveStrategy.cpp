#include "NaiveStrategy.h"

#include "Board.h"
#include "GameController.h"
#include "IView.h"
#include "Utils.h"

void
NaiveStrategy::requestNextBestMoveOn(Board * board)
{
  Cell * bestMove = board->nextBlankCell();
  if ( bestMove == nullptr )
  {
    if ( DEBUG )
      std::cerr << "error! requested next move when no blank cell left on board." << std::endl;

    return;
  }

  const int row = bestMove->x() + 1;
  const int col = bestMove->y() + 1;

  GameController::instance()->view()->scheduleDelayedAction(
      1000, [row, col]() {
        std::string msg = "AI's move is: ";
        msg += static_cast<char>('0' + row);
        msg += " ";
        msg += static_cast<char>('0' + col);
        IView * view = GameController::instance()->view();
        view->setStatusMessage( msg );
        view->notify( row, col );
      });
}

std::string
NaiveStrategy::toString()
{
  std::stringstream ss;
  ss << "[" << this << "] NaiveStrategy";
  return ss.str();
}
