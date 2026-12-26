#ifndef __BOARD_ITERATOR_H__
#define __BOARD_ITERATOR_H__

#include "CommonIncludes.h"

class Cell;
class Board;
class BoardRowIterator;

class IBoardIterator
{
  public:
    IBoardIterator(Board *, int, int);
    IBoardIterator(const IBoardIterator &) = default;
    IBoardIterator & operator=(const IBoardIterator &) = default;
    virtual ~IBoardIterator();
    std::string toString();

    bool operator==(const IBoardIterator &) const;
    bool operator!=(const IBoardIterator &) const;
    Cell & operator*();
    virtual IBoardIterator & operator++() = 0;

    void reset();

  protected:
    Board * _board;
    int _r;
    int _c;
};

#endif // __BOARD_ITERATOR_H__
