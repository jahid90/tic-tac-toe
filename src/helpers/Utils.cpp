#include "Utils.h"

#include "Piece.h"

const bool DEBUG = false;

std::string pieceToString(Piece p)
{
  return (Piece::CROSS == p)
      ? "X" 
      : (Piece::OH == p)
          ? "O"
          : "-";
}
