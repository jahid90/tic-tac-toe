#include <cassert>
#include <chrono>
#include <iostream>
#include <streambuf>
#include <string>

#include "ArgumentsParser.h"
#include "Board.h"
#include "Cell.h"
#include "BoardRowIterator.h"
#include "ConsoleView.h"
#include "GameController.h"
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
  assert(copy.winner() == NULL);

  board.cell(1, 2)->setPiece(Piece::CROSS);
  board.cell(3, 2)->setPiece(Piece::CROSS);
  assert(board.hasWinner());
  assert(board.winner() != NULL);

  board.reset();
  assert(board.blankCellCount() == 9);
  assert(board.winner() == NULL);
  assert(!board.hasWinner());
}

void testBoardIterator() {
  Board board;
  board.cell(1, 3)->setPiece(Piece::CROSS);
  board.cell(3, 1)->setPiece(Piece::OH);

  int count = 0;
  int crossCount = 0;
  int ohCount = 0;
  for (auto itr = board.begin(); itr != board.end(); ++itr) {
    ++count;
    if ((*itr).piece() == Piece::CROSS) ++crossCount;
    if ((*itr).piece() == Piece::OH) ++ohCount;
  }
  assert(count == 9);
  assert(crossCount == 1);
  assert(ohCount == 1);

  BoardRowIterator it = board.begin();
  BoardRowIterator copied(it);
  assert(copied == it);
  BoardRowIterator prev = it++;
  assert(prev == copied);
  assert(it != prev);
  assert(&(*prev) == board.cell(1, 1));
  assert(&(*it) == board.cell(1, 2));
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
  UnbeatableStrategy strategy;

  // Immediate win for firstPlayer (CROSS) at (1, 3)
  Board winBoard;
  winBoard.cell(1, 1)->setPiece(Piece::CROSS);
  winBoard.cell(1, 2)->setPiece(Piece::CROSS);
  winBoard.cell(2, 1)->setPiece(Piece::OH);
  winBoard.cell(2, 2)->setPiece(Piece::OH);
  const auto winRes = strategy.findBestMove(&winBoard, true);
  assert(winRes.score > 0);
  assert(winRes.cell != NULL);
  assert(winRes.cell->x() == 0 && winRes.cell->y() == 2);

  // Must block secondPlayer (OH) from winning at (3, 3)
  Board blockBoard;
  blockBoard.cell(1, 1)->setPiece(Piece::CROSS);
  blockBoard.cell(1, 2)->setPiece(Piece::OH);
  blockBoard.cell(2, 2)->setPiece(Piece::CROSS);
  blockBoard.cell(3, 1)->setPiece(Piece::OH);
  blockBoard.cell(3, 2)->setPiece(Piece::OH);
  const auto blockRes = strategy.findBestMove(&blockBoard, true);
  assert(blockRes.score > 0);
  assert(blockRes.cell != NULL);
  assert(blockRes.cell->x() == 2 && blockRes.cell->y() == 2);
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

void testBoardAllWinningPatternsAndDraw() {
  const int lines[8][3][2] = {
      {{1, 1}, {1, 2}, {1, 3}},  // row 1
      {{2, 1}, {2, 2}, {2, 3}},  // row 2
      {{3, 1}, {3, 2}, {3, 3}},  // row 3
      {{1, 1}, {2, 1}, {3, 1}},  // col 1
      {{1, 2}, {2, 2}, {3, 2}},  // col 2
      {{1, 3}, {2, 3}, {3, 3}},  // col 3
      {{1, 1}, {2, 2}, {3, 3}},  // main diagonal
      {{1, 3}, {2, 2}, {3, 1}},  // anti-diagonal
  };

  for (int p = 0; p < 2; ++p) {
    Piece piece = (p == 0) ? Piece::CROSS : Piece::OH;
    Player *expected = (p == 0) ? GameController::instance()->firstPlayer()
                                : GameController::instance()->secondPlayer();
    for (int i = 0; i < 8; ++i) {
      Board b;
      b.cell(lines[i][0][0], lines[i][0][1])->setPiece(piece);
      b.cell(lines[i][1][0], lines[i][1][1])->setPiece(piece);
      b.cell(lines[i][2][0], lines[i][2][1])->setPiece(piece);
      assert(b.hasWinner());
      assert(b.winner() == expected);
    }
  }

  // Full draw board: X O X / X O O / O X X
  Board drawBoard;
  drawBoard.cell(1, 1)->setPiece(Piece::CROSS);
  drawBoard.cell(1, 2)->setPiece(Piece::OH);
  drawBoard.cell(1, 3)->setPiece(Piece::CROSS);
  drawBoard.cell(2, 1)->setPiece(Piece::CROSS);
  drawBoard.cell(2, 2)->setPiece(Piece::OH);
  drawBoard.cell(2, 3)->setPiece(Piece::OH);
  drawBoard.cell(3, 1)->setPiece(Piece::OH);
  drawBoard.cell(3, 2)->setPiece(Piece::CROSS);
  drawBoard.cell(3, 3)->setPiece(Piece::CROSS);
  assert(!drawBoard.hasWinner());
  assert(!drawBoard.hasBlankCell());
  assert(drawBoard.blankCellCount() == 0);
}

void testMinimaxBoundedTactics() {
  UnbeatableStrategy strategy;

  // Faster-win preference (k=5, X to move): immediate win at (1, 3) scores 5 (1 + 4 blanks)
  Board fastWinBoard;
  fastWinBoard.cell(1, 1)->setPiece(Piece::CROSS);
  fastWinBoard.cell(1, 2)->setPiece(Piece::CROSS);
  fastWinBoard.cell(2, 1)->setPiece(Piece::OH);
  fastWinBoard.cell(3, 2)->setPiece(Piece::OH);
  const auto fastWinRes = strategy.findBestMove(&fastWinBoard, true);
  assert(fastWinRes.score == 5);
  assert(fastWinRes.cell != NULL && fastWinRes.cell->isBlank());
  assert(fastWinRes.cell->x() == 0 && fastWinRes.cell->y() == 2);

  // Forced draw (k=4, X to move): O at (1,1),(1,3),(3,2); X at (1,2),(2,2)
  Board drawBoard;
  drawBoard.cell(1, 1)->setPiece(Piece::OH);
  drawBoard.cell(1, 2)->setPiece(Piece::CROSS);
  drawBoard.cell(1, 3)->setPiece(Piece::OH);
  drawBoard.cell(2, 2)->setPiece(Piece::CROSS);
  drawBoard.cell(3, 2)->setPiece(Piece::OH);
  const auto drawRes = strategy.findBestMove(&drawBoard, true);
  assert(drawRes.score == 0);
  assert(drawRes.cell != NULL && drawRes.cell->isBlank());
}

void verifyNeverLoses(Board &board, UnbeatableStrategy &strategy, bool aiTurn,
                      bool clearEachMove, int &terminalGames) {
  if (board.hasWinner()) {
    assert(board.winner() != GameController::instance()->secondPlayer());
    ++terminalGames;
    return;
  }
  if (!board.hasBlankCell()) {
    ++terminalGames;
    return;
  }

  if (aiTurn) {
    if (clearEachMove) {
      strategy.clearCache();
    }
    const auto res = strategy.findBestMove(&board, true);
    assert(res.cell != NULL && res.cell->isBlank());
    res.cell->setPiece(Piece::CROSS);
    verifyNeverLoses(board, strategy, false, clearEachMove, terminalGames);
    res.cell->setPiece(Piece::BLANK);
  } else {
    for (int r = 1; r <= 3; ++r) {
      for (int c = 1; c <= 3; ++c) {
        Cell *cell = board.cell(r, c);
        if (cell->isBlank()) {
          cell->setPiece(Piece::OH);
          verifyNeverLoses(board, strategy, true, clearEachMove, terminalGames);
          cell->setPiece(Piece::BLANK);
        }
      }
    }
  }
}

void testMinimaxExhaustiveUnbeatable() {
  UnbeatableStrategy strategy;

  Board empty;
  const auto rootRes = strategy.findBestMove(&empty, true);
  assert(rootRes.score == 0);
  assert(rootRes.cell != NULL && rootRes.cell->isBlank());
  assert(rootRes.nodes == 2159);

  // Warm cache hits root EXACT entry immediately
  const auto warmRes = strategy.findBestMove(&empty, true);
  assert(warmRes.score == 0);
  assert(warmRes.cell == rootRes.cell);
  assert(warmRes.nodes == 1);

  // clearCache() restores cold search
  strategy.clearCache();
  const auto coldAgain = strategy.findBestMove(&empty, true);
  assert(coldAgain.score == 0);
  assert(coldAgain.cell == rootRes.cell);
  assert(coldAgain.nodes == 2159);

  for (int pass = 0; pass < 2; ++pass) {
    const bool clearEachMove = (pass == 1);

    // AI moves first
    int aiFirstGames = 0;
    verifyNeverLoses(empty, strategy, true, clearEachMove, aiFirstGames);
    assert(aiFirstGames > 0);

    // Human moves first from every possible opening cell
    for (int r = 1; r <= 3; ++r) {
      for (int c = 1; c <= 3; ++c) {
        Board b;
        b.cell(r, c)->setPiece(Piece::OH);
        int games = 0;
        verifyNeverLoses(b, strategy, true, clearEachMove, games);
        assert(games > 0);
      }
    }
  }
}

class NullStreambuf : public std::streambuf {
 protected:
  int_type overflow(int_type c) override { return c; }
  std::streamsize xsputn(const char *, std::streamsize n) override { return n; }
};

class RecordingListener : public IView::Listener {
 public:
  int calls = 0;
  int lastRow = 0;
  int lastCol = 0;

  void cellSelected(int r, int c) override {
    ++calls;
    lastRow = r;
    lastCol = c;
  }
};

class DeferredTestView : public IView {
 public:
  int lastDelayMs = -1;
  std::function<void()> pending;

  void init() override {}
  void reset() override { pending = nullptr; }
  void markCell(int, int, Piece) override {}
  void clearCell(int, int) override {}
  void setStatusMessage(std::string) override {}
  void waitForMove() override {}
  void freezeView() override { pending = nullptr; }
  void scheduleDelayedAction(int delayMs,
                             std::function<void()> action) override {
    lastDelayMs = delayMs;
    pending = std::move(action);
  }

  void firePending() {
    auto action = std::move(pending);
    pending = nullptr;
    if (action) action();
  }
};

void testNaiveStrategyAndDelayedScheduling() {
  // 1. NaiveStrategy executes immediately in console/headless mode and handles full board
  NaiveStrategy naive;
  Board board;
  NullStreambuf nullBuf;
  RecordingListener listener;
  IView *view = GameController::instance()->view();
  view->detachlistener();
  view->attachListener(&listener);
  std::streambuf *oldBuf = std::cout.rdbuf(&nullBuf);

  const auto t0 = std::chrono::steady_clock::now();
  naive.requestNextBestMoveOn(&board);
  const auto t1 = std::chrono::steady_clock::now();
  const double elapsedMs =
      std::chrono::duration<double, std::milli>(t1 - t0).count();
  assert(listener.calls == 1);
  assert(listener.lastRow == 1 && listener.lastCol == 1);
  assert(elapsedMs < 200.0);

  board.cell(1, 1)->setPiece(Piece::CROSS);
  naive.requestNextBestMoveOn(&board);
  assert(listener.calls == 2);
  assert(listener.lastRow == 1 && listener.lastCol == 2);

  for (int r = 1; r <= 3; ++r) {
    for (int c = 1; c <= 3; ++c) {
      board.cell(r, c)->setPiece(Piece::CROSS);
    }
  }
  naive.requestNextBestMoveOn(&board);
  assert(listener.calls == 2);

  std::cout.rdbuf(oldBuf);
  view->detachlistener();
  view->attachListener(GameController::instance());

  // 2. ConsoleView inherits default immediate execution
  ConsoleView consoleView;
  int syncCalls = 0;
  consoleView.scheduleDelayedAction(1000, [&syncCalls]() { ++syncCalls; });
  assert(syncCalls == 1);

  // 3. Deferred view contract: delay, fire, and cancel on reset/freeze
  DeferredTestView deferred;
  int fired = 0;
  deferred.scheduleDelayedAction(1000, [&fired]() { ++fired; });
  assert(deferred.lastDelayMs == 1000);
  assert(fired == 0);
  deferred.firePending();
  assert(fired == 1);

  deferred.scheduleDelayedAction(1000, [&fired]() { ++fired; });
  deferred.reset();
  deferred.firePending();
  assert(fired == 1);

  deferred.scheduleDelayedAction(1000, [&fired]() { ++fired; });
  deferred.freezeView();
  deferred.firePending();
  assert(fired == 1);
}

}  // namespace

int main(int argc, char **argv) {
  bool boardOnly = false;
  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == "--board-only") {
      boardOnly = true;
    }
  }

  char arg0[] = "tictactoe_tests";
  char arg1[] = "--console";
  char *initArgv[] = {arg0, arg1};
  ArgumentsParser::instance()->init(2, initArgv);
  GameController::instance();

  testCellAndUtils();
  testBoardBasicsAndObserver();
  testBoardIterator();
  testBoardWinningPatterns();
  testBoardAllWinningPatternsAndDraw();
  testNaiveStrategyAndDelayedScheduling();
  if (!boardOnly) {
    testMinimaxTakesWinAndBlocks();
    testMinimaxBoundedTactics();
    testMinimaxExhaustiveUnbeatable();
  }
  testPlayerAndArguments();

  GameController::nullify();
  ArgumentsParser::nullify();

  std::cout << "All tic-tac-toe tests passed!" << std::endl;
  return 0;
}
