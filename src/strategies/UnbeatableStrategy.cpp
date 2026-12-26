#include "UnbeatableStrategy.h"

#include "Board.h"
#include "CommonIncludes.h"
#include "GameController.h"
#include "IView.h"
#include "Piece.h"
#include "Player.h"
#include "Utils.h"

namespace {

constexpr std::uint16_t kWinMasks[8] = {
    0b000000111,  // row 1 (0, 1, 2)
    0b000111000,  // row 2 (3, 4, 5)
    0b111000000,  // row 3 (6, 7, 8)
    0b001001001,  // col 1 (0, 3, 6)
    0b010010010,  // col 2 (1, 4, 7)
    0b100100100,  // col 3 (2, 5, 8)
    0b100010001,  // main diag (0, 4, 8)
    0b001010100,  // anti diag (2, 4, 6)
};

inline bool hasWinMask(std::uint16_t mask)
{
  for (const std::uint16_t win : kWinMasks)
  {
    if ((mask & win) == win)
    {
      return true;
    }
  }
  return false;
}

int dfs(std::uint16_t firstMask, std::uint16_t secondMask, int blanks,
        bool maximize, std::uint64_t & nodes)
{
  ++nodes;

  if (hasWinMask(firstMask))
  {
    return 1 + blanks;
  }
  if (hasWinMask(secondMask))
  {
    return -(1 + blanks);
  }
  if (blanks == 0)
  {
    return 0;
  }

  const std::uint16_t occupied = static_cast<std::uint16_t>(firstMask | secondMask);
  if (maximize)
  {
    int best = INT_MIN;
    for (int i = 0; i < 9; ++i)
    {
      const std::uint16_t bit = static_cast<std::uint16_t>(1u << i);
      if ((occupied & bit) == 0)
      {
        const int s = dfs(static_cast<std::uint16_t>(firstMask | bit),
                          secondMask, blanks - 1, false, nodes);
        if (s > best)
        {
          best = s;
        }
      }
    }
    return best;
  }

  int best = INT_MAX;
  for (int i = 0; i < 9; ++i)
  {
    const std::uint16_t bit = static_cast<std::uint16_t>(1u << i);
    if ((occupied & bit) == 0)
    {
      const int s = dfs(firstMask, static_cast<std::uint16_t>(secondMask | bit),
                        blanks - 1, true, nodes);
      if (s < best)
      {
        best = s;
      }
    }
  }
  return best;
}

}  // namespace

UnbeatableStrategy::MoveResult
UnbeatableStrategy::findBestMove(Board * board, bool maximize)
{
  const Piece firstPiece = GameController::instance()->firstPlayer()->piece();
  const Piece secondPiece = GameController::instance()->secondPlayer()->piece();

  std::uint16_t firstMask = 0;
  std::uint16_t secondMask = 0;
  int blanks = 0;

  for (int i = 0; i < 9; ++i)
  {
    const Piece p = board->cell(1 + i / 3, 1 + i % 3)->piece();
    const std::uint16_t bit = static_cast<std::uint16_t>(1u << i);
    if (p == firstPiece)
    {
      firstMask = static_cast<std::uint16_t>(firstMask | bit);
    }
    else if (p == secondPiece)
    {
      secondMask = static_cast<std::uint16_t>(secondMask | bit);
    }
    else
    {
      ++blanks;
    }
  }

  MoveResult result;
  ++result.nodes;

  if (hasWinMask(firstMask))
  {
    result.score = 1 + blanks;
    return result;
  }
  if (hasWinMask(secondMask))
  {
    result.score = -(1 + blanks);
    return result;
  }
  if (blanks == 0)
  {
    result.score = 0;
    return result;
  }

  const std::uint16_t occupied = static_cast<std::uint16_t>(firstMask | secondMask);
  int bestScore = maximize ? INT_MIN : INT_MAX;
  int bestIdx = -1;

  for (int i = 0; i < 9; ++i)
  {
    const std::uint16_t bit = static_cast<std::uint16_t>(1u << i);
    if ((occupied & bit) == 0)
    {
      const int s = maximize
          ? dfs(static_cast<std::uint16_t>(firstMask | bit), secondMask,
                blanks - 1, false, result.nodes)
          : dfs(firstMask, static_cast<std::uint16_t>(secondMask | bit),
                blanks - 1, true, result.nodes);
      if (maximize ? (s > bestScore) : (s < bestScore))
      {
        bestScore = s;
        bestIdx = i;
      }
    }
  }

  result.score = bestScore;
  if (bestIdx >= 0)
  {
    result.cell = board->cell(1 + bestIdx / 3, 1 + bestIdx % 3);
  }
  return result;
}

Cell *
UnbeatableStrategy::minimax(Board * board, bool maximize)
{
  const MoveResult res = findBestMove(board, maximize);

  if ( DEBUG )
    std::cerr << "best score achievable: " << res.score << std::endl;

  return res.cell;
}

void
UnbeatableStrategy::requestNextBestMoveOn(Board * board)
{
  if ( DEBUG )
    std::cerr << "Thinking..." << std::endl;

  Cell * bestMove = minimax(board, true);
  if (bestMove == nullptr)
  {
    return;
  }

  std::string msg = "AI's move is: ";
  msg += (char)( '0' + bestMove->x() + 1 );
  msg += " ";
  msg += (char)( '0' + bestMove->y() + 1 );
  GameController::instance()->view()->setStatusMessage( msg );

  GameController::instance()->view()->notify( bestMove->x() + 1, bestMove->y() + 1 );
}

std::string
UnbeatableStrategy::toString()
{
  std::stringstream ss;
  ss << "[" << this << "] UnbeatableStrategy - Powered by Minimax";
  return ss.str();
}
