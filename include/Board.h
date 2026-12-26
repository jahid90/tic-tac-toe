#ifndef __BOARD_H__
#define __BOARD_H__

#include <array>

#include "BoardRowIterator.h"
#include "Cell.h"

enum class Piece;
class Player;

class Board
{
  public:
    Board();
    Board(Board *);
    ~Board();

    std::string toString();
    bool operator==(const Board &);

    Cell * cell(int, int);
    void placePiece(Cell *, Piece);
    bool hasWinner();
    Player * winner();
    void reset();
    bool hasBlankCell();
    Cell * nextBlankCell();
    int blankCellCount();

    class Observer
    {
      public:
        virtual ~Observer() = default;
        virtual void cellStateChanged(Cell *) = 0;
    };

    void registerStateObserver(Observer *);
    void unregisterStateObserver(Observer *);
    void notifyObservers(Cell *);

    BoardRowIterator begin();
    BoardRowIterator end();

  private:
    std::array<Cell, 9> _cells;
    Player * _winner;
    std::vector<Observer *> _observers;
};

#endif // __BOARD_H__
