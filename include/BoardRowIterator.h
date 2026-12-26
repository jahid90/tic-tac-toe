#ifndef __BOARD_ROW_ITERATOR_H__
#define __BOARD_ROW_ITERATOR_H__

#include "IBoardIterator.h"

class BoardRowIterator : public IBoardIterator
{
  public:
    BoardRowIterator(Board *, int, int);
    BoardRowIterator(const BoardRowIterator &) = default;
    BoardRowIterator & operator=(const BoardRowIterator &) = default;

    BoardRowIterator & operator++() override;
    BoardRowIterator operator++(int);
};

#endif // __BOARD_ROW_ITERATOR_H__
