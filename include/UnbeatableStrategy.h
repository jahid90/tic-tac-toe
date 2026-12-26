#ifndef __UNBEATABLESTRATEGY_H__
#define __UNBEATABLESTRATEGY_H__

#include <cstdint>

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

    void requestNextBestMoveOn(Board *) override;
    std::string toString() override;

    MoveResult findBestMove(Board * board, bool maximize = true);

  private:
    Cell * minimax(Board *, bool);
};

#endif  // __UNBEATABLESTRATEGY_H__
