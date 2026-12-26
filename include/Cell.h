#ifndef __CELL_H__
#define __CELL_H__

#include "CommonIncludes.h"
#include "Piece.h"

class Cell
{
  public:
    Cell(int = 0, int = 0, Piece piece = Piece::BLANK);
    std::string toString();

    int x();
    int y();
    Piece piece();
    void setPiece(Piece);
    bool isBlank();

  private:
    int _x;
    int _y;
    Piece _piece;
};

#endif // __CELL_H__
