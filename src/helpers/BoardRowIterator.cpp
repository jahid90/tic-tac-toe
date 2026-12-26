#include "BoardRowIterator.h"

BoardRowIterator::BoardRowIterator(Board * board, int r, int c)
    : IBoardIterator(board, r, c)
{
}

BoardRowIterator &
BoardRowIterator::operator++()
{
  _c = 1 + _c;

  if (_c > 3)
  {
    _c = 1;
    _r = 1 + _r;
  }

  return *this;
}

BoardRowIterator
BoardRowIterator::operator++(int)
{
  BoardRowIterator prev(*this);
  ++(*this);
  return prev;
}
