#include "Board.h"

#include "CommonIncludes.h"
#include "GameController.h"
#include "Piece.h"
#include "Player.h"
#include "Utils.h"

namespace {

constexpr int kWinLines[8][3] = {
    {0, 1, 2},
    {3, 4, 5},
    {6, 7, 8},
    {0, 3, 6},
    {1, 4, 7},
    {2, 5, 8},
    {0, 4, 8},
    {2, 4, 6},
};

}  // namespace

BoardRowIterator
Board::begin()
{
  return BoardRowIterator(this, 1, 1);
}

BoardRowIterator
Board::end()
{
  return BoardRowIterator(this, 4, 1);
}

/* Public Section */

Board::Board()
    : _cells{{Cell(0, 0), Cell(0, 1), Cell(0, 2),
              Cell(1, 0), Cell(1, 1), Cell(1, 2),
              Cell(2, 0), Cell(2, 1), Cell(2, 2)}}
    , _winner(nullptr)
{
  if ( DEBUG )
    std::cerr << "New Board created: " << toString() << std::endl;
}

Board::Board(Board * other)
    : _cells(other->_cells)
    , _winner(nullptr)
{
  if ( DEBUG )
    std::cerr << "Copy Board created: " << toString() << std::endl;
}

Board::~Board()
{
  _winner = nullptr;
  _observers.clear();
}

std::string
Board::toString()
{
  std::stringstream ss;
  ss << "[" << this << "]";
  return ss.str();
}

bool
Board::operator==(const Board & other)
{
  return this == &other;
}

Cell *
Board::cell(int r, int c)
{
  return &_cells[(r - 1) * 3 + (c - 1)];
}

void
Board::placePiece(Cell * cell, Piece piece)
{
  if ( !cell->isBlank() )
  {
    std::cout << "Can't place piece in an already occupied cell!" << std::endl;

    exit(1);
  }

  cell->setPiece( piece );

  notifyObservers(cell);
}

Player *
Board::winner()
{
  return _winner;
}

bool
Board::hasWinner()
{
  for (const auto & line : kWinLines)
  {
    const Piece p = _cells[line[0]].piece();
    if (p != Piece::BLANK
        && p == _cells[line[1]].piece()
        && p == _cells[line[2]].piece())
    {
      Player * first = GameController::instance()->firstPlayer();
      Player * second = GameController::instance()->secondPlayer();
      if (first->piece() == p)
      {
        _winner = first;
        return true;
      }
      if (second->piece() == p)
      {
        _winner = second;
        return true;
      }
    }
  }

  _winner = nullptr;
  return false;
}

bool
Board::hasBlankCell()
{
  for (Cell & cell : _cells)
  {
    if ( cell.isBlank() ) return true;
  }

  return false;
}

int
Board::blankCellCount()
{
  int ret = 0;

  for (Cell & cell : _cells)
  {
    if ( cell.isBlank() ) ++ret;
  }

  return ret;
}

/* call hasBlankCell() first */
Cell *
Board::nextBlankCell()
{
  for (Cell & cell : _cells)
  {
    if ( cell.isBlank() )
    {
      if ( DEBUG ) std::cerr << "found blank cell: " << cell.toString() << std::endl;
      return &cell;
    }
  }

  return nullptr; // todo throw exception
}

void
Board::reset()
{
  for (Cell & cell : _cells)
  {
    cell.setPiece(Piece::BLANK);
  }
  _winner = nullptr;
}

void
Board::registerStateObserver(Observer * observer)
{
  _observers.push_back( observer );
}

void
Board::unregisterStateObserver(Observer * observer)
{
  for (auto it = _observers.begin(); it != _observers.end(); ++it)
  {
    if ( *it == observer )
    {
      _observers.erase( it );
      break;
    }
  }
}

void
Board::notifyObservers(Cell * cell)
{
  for (auto it = _observers.begin(); it != _observers.end(); ++it)
  {
    (*it)->cellStateChanged(cell);
  }
}
