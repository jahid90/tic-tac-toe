#include <cassert>
#include <iostream>
#include <string>

#include "ArgumentsParser.h"
#include "Board.h"
#include "Cell.h"
#include "GameController.h"
#include "IBoardIterator.h"
#include "NaiveStrategy.h"
#include "Piece.h"
#include "Player.h"
#include "UnbeatableStrategy.h"
#include "Utils.h"

namespace {

class RecordingObserver : public Board::Observer {
 public:
  int calls = 0;
  Cell *lastCell = NULL;

  void cellStateChanged(Cell *cell) override {
    ++calls;
    lastCell = cell;
  }
};

void testCellAndUtils() {
  Cell cell(0, 2);
  assert(cell.x() == 0);
  assert(cell.y() == 2);
  assert(cell.piece() == Piece::BLANK);
  assert(cell.isBlank());

  cell.setPiece(Piece::CROSS);
  assert(cell.piece() == Piece::CROSS);
  assert(!cell.isBlank());
  assert(pieceToString(Piece::CROSS) == "X");
  assert(pieceToString(Piece::OH) == "O");
  assert(pieceToString(Piece::BLANK) == "-");
  assert(cell.toString().find("(0, 2) -> X") != std::string::npos);
}

void testBoardBasicsAndObserver() {
  Board board;
  assert(board.blankCellCount() == 9);
  assert(board.hasBlankCell());
  assert(!board.hasWinner());
  assert(board.winner() == NULL);

  RecordingObserver observer;
  board.registerStateObserver(&observer);

  Cell *first = board.nextBlankCell();
  assert(first != NULL);
  assert(first->x() == 0 && first->y() == 0);

  board.placePiece(board.cell(2, 2), Piece::CROSS);
  assert(observer.calls == 1);
  assert(observer.lastCell == board.cell(2, 2));
  assert(board.blankCellCount() == 8);
  assert(board.cell(2, 2)->piece() == Piece::CROSS);

  board.unregisterStateObserver(&observer);
  board.placePiece(board.cell(1, 1), Piece::OH);
  assert(observer.calls == 1);

  Board copy(&board);
  assert(copy.cell(2, 2)->piece() == Piece::CROSS);
  assert(copy.cell(1, 1)->piece() == Piece::OH);
  assert(copy.blankCellCount() == 7);

  board.reset();
  assert(board.blankCellCount() == 9);
  assert(!board.hasWinner());
}

void testBoardIterator() {
  Board board;
  board.cell(1, 3)->setPiece(Piece::CROSS);
  board.cell(3, 1)->setPiece(Piece::OH);

  int count = 0;
  int crossCount = 0;
  int ohCount = 0;
  for (IBoardIterator &itr = board.begin(); itr != board.end(); ++itr) {
    ++count;
    if ((*itr).piece() == Piece::CROSS) ++crossCount;
    if ((*itr).piece() == Piece::OH) ++ohCount;
  }
  assert(count == 9);
  assert(crossCount == 1);
  assert(ohCount == 1);
}

void testBoardWinningPatterns() {
  // Row win for firstPlayer (CROSS)
  Board rowBoard;
  rowBoard.cell(1, 1)->setPiece(Piece::CROSS);
  rowBoard.cell(1, 2)->setPiece(Piece::CROSS);
  rowBoard.cell(1, 3)->setPiece(Piece::CROSS);
  assert(rowBoard.hasWinner());
  assert(rowBoard.winner() == GameController::instance()->firstPlayer());

  // Column win for secondPlayer (OH)
  Board colBoard;
  colBoard.cell(1, 2)->setPiece(Piece::OH);
  colBoard.cell(2, 2)->setPiece(Piece::OH);
  colBoard.cell(3, 2)->setPiece(Piece::OH);
  assert(colBoard.hasWinner());
  assert(colBoard.winner() == GameController::instance()->secondPlayer());

  // Anti-diagonal win for firstPlayer (CROSS)
  Board diagBoard;
  diagBoard.cell(1, 3)->setPiece(Piece::CROSS);
  diagBoard.cell(2, 2)->setPiece(Piece::CROSS);
  diagBoard.cell(3, 1)->setPiece(Piece::CROSS);
  assert(diagBoard.hasWinner());
  assert(diagBoard.winner() == GameController::instance()->firstPlayer());
}

void testMinimaxTakesWinAndBlocks() {
  // Immediate win for firstPlayer (CROSS) at (1, 3)
  Board winBoard;
  winBoard.cell(1, 1)->setPiece(Piece::CROSS);
  winBoard.cell(1, 2)->setPiece(Piece::CROSS);
  winBoard.cell(2, 1)->setPiece(Piece::OH);
  winBoard.cell(2, 2)->setPiece(Piece::OH);
  Config winConfig(&winBoard, true);
  winConfig.buildTree();
  assert(winConfig.score() > 0);
  Cell *winMove = winConfig.bestCell();
  assert(winMove != NULL);
  assert(winMove->x() == 0 && winMove->y() == 2);

  // Must block secondPlayer (OH) from winning at (3, 3)
  Board blockBoard;
  blockBoard.cell(1, 1)->setPiece(Piece::CROSS);
  blockBoard.cell(1, 2)->setPiece(Piece::OH);
  blockBoard.cell(2, 2)->setPiece(Piece::CROSS);
  blockBoard.cell(3, 1)->setPiece(Piece::OH);
  blockBoard.cell(3, 2)->setPiece(Piece::OH);
  Config blockConfig(&blockBoard, true);
  blockConfig.buildTree();
  assert(blockConfig.score() > 0);
  Cell *blockMove = blockConfig.bestCell();
  assert(blockMove != NULL);
  assert(blockMove->x() == 2 && blockMove->y() == 2);
}

void testPlayerAndArguments() {
  NaiveStrategy naive;
  UnbeatableStrategy unbeatable;
  Player player("Tester", Piece::CROSS, &naive);
  assert(player.name() == "Tester");
  assert(player.piece() == Piece::CROSS);
  assert(naive.toString().find("NaiveStrategy") != std::string::npos);
  assert(unbeatable.toString().find("UnbeatableStrategy") != std::string::npos);
  player.setStrategy(&unbeatable);

  assert(ArgumentsParser::instance()->get("console"));
  assert(!ArgumentsParser::instance()->get("beginner"));
  assert(ArgumentsParser::instance()->getArgc() == 2);
}

}  // namespace

int main() {
  char arg0[] = "tictactoe_tests";
  char arg1[] = "--console";
  char *argv[] = {arg0, arg1};
  ArgumentsParser::instance()->init(2, argv);
  GameController::instance();

  testCellAndUtils();
  testBoardBasicsAndObserver();
  testBoardIterator();
  testBoardWinningPatterns();
  testMinimaxTakesWinAndBlocks();
  testPlayerAndArguments();

  GameController::nullify();
  ArgumentsParser::nullify();

  std::cout << "All tic-tac-toe tests passed!" << std::endl;
  return 0;
}
