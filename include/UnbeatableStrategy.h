#ifndef __UNBEATABLESTRATEGY_H__
#define __UNBEATABLESTRATEGY_H__

#include <cstddef>
#include <cstdint>
#include <vector>

#include "IStrategy.h"

class Board;
class Cell;

class UnbeatableStrategy : public IStrategy
{
  public:
    struct MoveResult
    {
      Cell * cell = nullptr;
      int score = 0;
      std::uint64_t nodes = 0;
    };

    UnbeatableStrategy();

    void requestNextBestMoveOn(Board *) override;
    std::string toString() override;

    MoveResult findBestMove(Board * board, bool maximize = true);
    void clearCache();

  private:
    struct TTEntry
    {
      std::uint8_t gen = 0;       // valid when gen == _gen
      std::uint8_t flag = 0;      // 1 = EXACT, 2 = LOWER, 3 = UPPER
      std::int8_t score = 0;      // [-10, +10]
      std::int8_t bestMove = -1;  // 0..8 or -1
    };
    static_assert(sizeof(TTEntry) == 4, "TTEntry must remain compact");

    static constexpr std::size_t kTableSize = 19683 * 2;  // 3^9 boards * 2 turns

    int alphabeta(std::uint16_t firstMask, std::uint16_t secondMask, int blanks,
                  bool maximize, int alpha, int beta, int key,
                  std::uint64_t & nodes);
    Cell * minimax(Board *, bool);

    std::vector<TTEntry> _tt;
    std::uint8_t _gen = 1;
};

#endif  // __UNBEATABLESTRATEGY_H__
