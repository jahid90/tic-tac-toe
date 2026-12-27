#include "UnbeatableStrategy.h"

#include <algorithm>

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

constexpr int kMoveOrder[9] = {4, 0, 2, 6, 8, 1, 3, 5, 7};
constexpr int kPow3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};

constexpr std::uint8_t kTTExact = 1;
constexpr std::uint8_t kTTLower = 2;
constexpr std::uint8_t kTTUpper = 3;

constexpr int kAlphaInit = -100;
constexpr int kBetaInit = 100;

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

}  // namespace

UnbeatableStrategy::UnbeatableStrategy()
    : _tt(kTableSize)
    , _gen(1)
{
}

void
UnbeatableStrategy::clearCache()
{
  ++_gen;
  if (_gen == 0)
  {
    std::fill(_tt.begin(), _tt.end(), TTEntry{});
    _gen = 1;
  }
}

int
UnbeatableStrategy::alphabeta(std::uint16_t firstMask, std::uint16_t secondMask,
                              int blanks, bool maximize, int alpha, int beta,
                              int key, std::uint64_t & nodes)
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

  const int alphaOrig = alpha;
  const int betaOrig = beta;
  TTEntry & entry = _tt[static_cast<std::size_t>(key * 2 + (maximize ? 1 : 0))];
  if (entry.gen == _gen)
  {
    if (entry.flag == kTTExact)
    {
      return entry.score;
    }
    if (entry.flag == kTTLower)
    {
      if (entry.score > alpha)
      {
        alpha = entry.score;
      }
    }
    else if (entry.flag == kTTUpper)
    {
      if (entry.score < beta)
      {
        beta = entry.score;
      }
    }
    if (alpha >= beta)
    {
      return entry.score;
    }
  }

  const std::uint16_t occupied = static_cast<std::uint16_t>(firstMask | secondMask);
  int best = maximize ? kAlphaInit : kBetaInit;
  int bestMove = -1;

  for (const int i : kMoveOrder)
  {
    const std::uint16_t bit = static_cast<std::uint16_t>(1u << i);
    if ((occupied & bit) != 0)
    {
      continue;
    }

    if (maximize)
    {
      const int s = alphabeta(static_cast<std::uint16_t>(firstMask | bit),
                              secondMask, blanks - 1, false, alpha, beta,
                              key + kPow3[i], nodes);
      if (s > best)
      {
        best = s;
        bestMove = i;
      }
      if (best > alpha)
      {
        alpha = best;
      }
      if (alpha >= beta)
      {
        break;
      }
    }
    else
    {
      const int s = alphabeta(firstMask,
                              static_cast<std::uint16_t>(secondMask | bit),
                              blanks - 1, true, alpha, beta,
                              key + 2 * kPow3[i], nodes);
      if (s < best)
      {
        best = s;
        bestMove = i;
      }
      if (best < beta)
      {
        beta = best;
      }
      if (alpha >= beta)
      {
        break;
      }
    }
  }

  const std::uint8_t flag = (best <= alphaOrig)
      ? kTTUpper
      : ((best >= betaOrig) ? kTTLower : kTTExact);
  entry = TTEntry{_gen, flag, static_cast<std::int8_t>(best),
                  static_cast<std::int8_t>(bestMove)};
  return best;
}

UnbeatableStrategy::MoveResult
UnbeatableStrategy::findBestMove(Board * board, bool maximize)
{
  const Piece firstPiece = GameController::instance()->firstPlayer()->piece();
  const Piece secondPiece = GameController::instance()->secondPlayer()->piece();

  std::uint16_t firstMask = 0;
  std::uint16_t secondMask = 0;
  int blanks = 0;
  int key = 0;

  for (int i = 0; i < 9; ++i)
  {
    const Piece p = board->cell(1 + i / 3, 1 + i % 3)->piece();
    const std::uint16_t bit = static_cast<std::uint16_t>(1u << i);
    if (p == firstPiece)
    {
      firstMask = static_cast<std::uint16_t>(firstMask | bit);
      key += kPow3[i];
    }
    else if (p == secondPiece)
    {
      secondMask = static_cast<std::uint16_t>(secondMask | bit);
      key += 2 * kPow3[i];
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

  TTEntry & rootEntry = _tt[static_cast<std::size_t>(key * 2 + (maximize ? 1 : 0))];
  if (rootEntry.gen == _gen && rootEntry.flag == kTTExact && rootEntry.bestMove >= 0)
  {
    result.score = rootEntry.score;
    result.cell = board->cell(1 + rootEntry.bestMove / 3, 1 + rootEntry.bestMove % 3);
    return result;
  }

  const std::uint16_t occupied = static_cast<std::uint16_t>(firstMask | secondMask);
  int alpha = kAlphaInit;
  int beta = kBetaInit;
  int bestScore = maximize ? kAlphaInit : kBetaInit;
  int bestIdx = -1;

  for (const int i : kMoveOrder)
  {
    const std::uint16_t bit = static_cast<std::uint16_t>(1u << i);
    if ((occupied & bit) != 0)
    {
      continue;
    }

    if (maximize)
    {
      const int s = alphabeta(static_cast<std::uint16_t>(firstMask | bit),
                              secondMask, blanks - 1, false, alpha, beta,
                              key + kPow3[i], result.nodes);
      if (s > bestScore)
      {
        bestScore = s;
        bestIdx = i;
      }
      if (bestScore > alpha)
      {
        alpha = bestScore;
      }
    }
    else
    {
      const int s = alphabeta(firstMask,
                              static_cast<std::uint16_t>(secondMask | bit),
                              blanks - 1, true, alpha, beta,
                              key + 2 * kPow3[i], result.nodes);
      if (s < bestScore)
      {
        bestScore = s;
        bestIdx = i;
      }
      if (bestScore < beta)
      {
        beta = bestScore;
      }
    }
  }

  rootEntry = TTEntry{_gen, kTTExact, static_cast<std::int8_t>(bestScore),
                      static_cast<std::int8_t>(bestIdx)};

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
