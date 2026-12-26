#include <sys/resource.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>
#include <sstream>
#include <streambuf>
#include <string>

#include "ArgumentsParser.h"
#include "Board.h"
#include "Cell.h"
#include "GameController.h"
#include "IView.h"
#include "NaiveStrategy.h"
#include "Piece.h"
#include "UnbeatableStrategy.h"

namespace {

struct AllocStats {
  std::uint64_t total_allocs = 0;
  std::uint64_t total_bytes = 0;
  std::uint64_t live_allocs = 0;
  std::uint64_t live_bytes = 0;
  std::uint64_t peak_live_bytes = 0;
  bool tracked = false;
};

#ifndef TICTACTOE_NO_CUSTOM_ALLOC

struct AllocHeader {
  void *raw_ptr;
  std::size_t size;
  std::uint64_t epoch;
};

std::uint64_t g_next_epoch = 0;
std::uint64_t g_current_epoch = 0;
AllocStats g_stats;

void *tracked_alloc(std::size_t size, std::size_t req_align) noexcept {
  const std::size_t min_align =
      std::max(alignof(std::max_align_t), alignof(AllocHeader));
  const std::size_t align = std::max(req_align, min_align);
  const std::size_t alloc_size = (size == 0) ? 1 : size;

  if (alloc_size > std::numeric_limits<std::size_t>::max() -
                       sizeof(AllocHeader) - align) {
    return nullptr;
  }

  void *raw = std::malloc(sizeof(AllocHeader) + align + alloc_size);
  if (!raw) {
    return nullptr;
  }

  const std::uintptr_t base =
      reinterpret_cast<std::uintptr_t>(raw) + sizeof(AllocHeader);
  const std::uintptr_t aligned = (base + align - 1) & ~(align - 1);
  AllocHeader *hdr = reinterpret_cast<AllocHeader *>(aligned) - 1;
  hdr->raw_ptr = raw;
  hdr->size = size;
  hdr->epoch = g_current_epoch;

  if (g_current_epoch != 0) {
    ++g_stats.total_allocs;
    g_stats.total_bytes += size;
    ++g_stats.live_allocs;
    g_stats.live_bytes += size;
    if (g_stats.live_bytes > g_stats.peak_live_bytes) {
      g_stats.peak_live_bytes = g_stats.live_bytes;
    }
  }

  return reinterpret_cast<void *>(aligned);
}

void tracked_free(void *ptr) noexcept {
  if (!ptr) {
    return;
  }
  AllocHeader *hdr = reinterpret_cast<AllocHeader *>(ptr) - 1;
  void *raw = hdr->raw_ptr;
  const std::size_t sz = hdr->size;
  const std::uint64_t ep = hdr->epoch;
  if (ep != 0 && ep == g_current_epoch) {
    if (g_stats.live_allocs > 0) --g_stats.live_allocs;
    if (g_stats.live_bytes >= sz) {
      g_stats.live_bytes -= sz;
    } else {
      g_stats.live_bytes = 0;
    }
  }
  std::free(raw);
}

void begin_tracking() {
  ++g_next_epoch;
  if (g_next_epoch == 0) g_next_epoch = 1;
  g_stats = AllocStats{};
  g_stats.tracked = true;
  g_current_epoch = g_next_epoch;
}

AllocStats end_tracking() {
  g_current_epoch = 0;
  return g_stats;
}

#else

void begin_tracking() {}

AllocStats end_tracking() { return AllocStats{}; }

#endif  // TICTACTOE_NO_CUSTOM_ALLOC

class NullStreambuf : public std::streambuf {
 protected:
  int_type overflow(int_type c) override { return c; }
  std::streamsize xsputn(const char *, std::streamsize n) override { return n; }
};

void require(bool cond, const char *msg) {
  if (!cond) {
    std::cerr << "benchmark assertion failed: " << msg << std::endl;
    std::exit(1);
  }
}

double peak_rss_mib() {
  struct rusage ru {};
  if (getrusage(RUSAGE_SELF, &ru) != 0) {
    return 0.0;
  }
  return static_cast<double>(ru.ru_maxrss) / 1024.0;
}

void print_header() {
  std::cout << "| Case | Iters | Total (ms) | Per-iter (ms) | Allocs | "
               "Leaked Allocs | Leaked Bytes | Peak Live (KiB) | "
               "Peak RSS (MiB) | Notes |\n";
  std::cout << "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | "
               "--- |\n";
}

void print_row(const std::string &name, int iters, double total_ms,
               const AllocStats &stats, double rss_mib,
               const std::string &notes) {
  std::ostringstream out;
  out << std::fixed << std::setprecision(3);
  out << "| " << name << " | " << iters << " | " << total_ms << " | "
      << (iters > 0 ? total_ms / static_cast<double>(iters) : 0.0) << " | ";
  if (stats.tracked) {
    out << stats.total_allocs << " | " << stats.live_allocs << " | "
        << stats.live_bytes << " | " << std::setprecision(1)
        << (static_cast<double>(stats.peak_live_bytes) / 1024.0) << " | ";
  } else {
    out << "n/a | n/a | n/a | n/a | ";
  }
  out << std::setprecision(2) << rss_mib << " | " << notes << " |";
  std::cout << out.str() << std::endl;
}

void print_skipped_row(const std::string &name, double rss_mib,
                       const std::string &notes) {
  std::ostringstream out;
  out << std::fixed << std::setprecision(2);
  out << "| " << name << " | 0 | n/a | n/a | n/a | n/a | n/a | n/a | "
      << rss_mib << " | " << notes << " |";
  std::cout << out.str() << std::endl;
}

std::string format_move_note(int score, Cell *mv, std::uint64_t nodes) {
  std::ostringstream ss;
  ss << "score=" << score << " move=(" << (mv->x() + 1) << ","
     << (mv->y() + 1) << ") nodes=" << nodes;
  return ss.str();
}

int run_board_ops(int iters, bool check_zero_leaks) {
  begin_tracking();
  const auto t0 = std::chrono::steady_clock::now();

  for (int i = 0; i < iters; ++i) {
    Board board;
    board.placePiece(board.cell(1, 1), Piece::CROSS);
    board.placePiece(board.cell(2, 1), Piece::OH);
    board.placePiece(board.cell(1, 2), Piece::CROSS);
    board.placePiece(board.cell(2, 2), Piece::OH);
    board.placePiece(board.cell(1, 3), Piece::CROSS);
    require(board.hasWinner(), "board_ops expected winner");
    require(board.blankCellCount() == 4, "board_ops expected 4 blanks");
    require(board.hasBlankCell(), "board_ops expected blank cell");
    require(board.nextBlankCell() != nullptr,
            "board_ops expected nextBlankCell");
    board.reset();
    require(board.blankCellCount() == 9, "board_ops expected 9 blanks");
  }

  const auto t1 = std::chrono::steady_clock::now();
  const AllocStats stats = end_tracking();
  const double ms =
      std::chrono::duration<double, std::milli>(t1 - t0).count();
  print_row("board_ops", iters, ms, stats, peak_rss_mib(), "ok");

  if (check_zero_leaks && stats.tracked &&
      (stats.live_allocs != 0 || stats.live_bytes != 0)) {
    return 2;
  }
  return 0;
}

int run_minimax_case(const std::string &name, Board &board,
                     UnbeatableStrategy &strategy, int iters,
                     bool expect_draw_score, bool clear_before_iter,
                     bool check_zero_leaks) {
  UnbeatableStrategy::MoveResult last_res;

  begin_tracking();
  const auto t0 = std::chrono::steady_clock::now();

  for (int i = 0; i < iters; ++i) {
    if (clear_before_iter) {
      strategy.clearCache();
    }
    last_res = strategy.findBestMove(&board, true);
    require(last_res.cell != nullptr && last_res.cell->isBlank(),
            "minimax returned invalid move");
    if (expect_draw_score) {
      require(last_res.score == 0, "minimax expected draw score 0");
    }
  }

  const auto t1 = std::chrono::steady_clock::now();
  const AllocStats stats = end_tracking();
  const double ms =
      std::chrono::duration<double, std::milli>(t1 - t0).count();
  print_row(name, iters, ms, stats, peak_rss_mib(),
            format_move_note(last_res.score, last_res.cell, last_res.nodes));

  if (check_zero_leaks && stats.tracked &&
      (stats.live_allocs != 0 || stats.live_bytes != 0)) {
    return 2;
  }
  return 0;
}

int run_minimax_k9_warm(int iters, bool check_zero_leaks) {
  constexpr std::uint64_t kMaxWarmupLeakBytes = 100ULL * 1024ULL * 1024ULL;
  Board board;
  UnbeatableStrategy strategy;

  // Probe with one cold k=9 run first; skip second run if baseline leaks >100 MiB.
  begin_tracking();
  {
    const auto res = strategy.findBestMove(&board, true);
    require(res.cell != nullptr && res.cell->isBlank() && res.score == 0,
            "minimax_k9_warm warmup invalid");
  }
  const AllocStats probe = end_tracking();

  if (probe.tracked && probe.live_bytes > kMaxWarmupLeakBytes) {
    print_skipped_row("minimax_k9_warm", peak_rss_mib(),
                      "skipped (cold leaked >100 MiB; no cache)");
    return 0;
  }

  return run_minimax_case("minimax_k9_warm", board, strategy, iters, true,
                          false, check_zero_leaks);
}

int run_naive_turn(int iters, bool check_zero_leaks) {
  Board board;
  NaiveStrategy naive;
  NullStreambuf null_buf;
  IView *view = GameController::instance()->view();
  view->detachlistener();
  std::streambuf *old_buf = std::cout.rdbuf(&null_buf);

  begin_tracking();
  const auto t0 = std::chrono::steady_clock::now();

  for (int i = 0; i < iters; ++i) {
    naive.requestNextBestMoveOn(&board);
  }

  const auto t1 = std::chrono::steady_clock::now();
  const AllocStats stats = end_tracking();

  std::cout.rdbuf(old_buf);
  view->attachListener(GameController::instance());

  const double ms =
      std::chrono::duration<double, std::milli>(t1 - t0).count();
  print_row("naive_turn", iters, ms, stats, peak_rss_mib(),
            "headless listener detached");

  if (check_zero_leaks && stats.tracked &&
      (stats.live_allocs != 0 || stats.live_bytes != 0)) {
    return 2;
  }
  return 0;
}

void print_usage(const char *prog) {
  std::cerr << "usage: " << prog
            << " [--header] [--case <name>] [--iters <N>] "
               "[--check-zero-leaks]\n"
            << "cases: board_ops, minimax_k9_cold, minimax_k9_warm, "
               "minimax_k8, minimax_k5, naive_turn\n";
}

}  // namespace

#ifndef TICTACTOE_NO_CUSTOM_ALLOC

void *operator new(std::size_t size) {
  void *p = tracked_alloc(size, alignof(std::max_align_t));
  if (!p) throw std::bad_alloc();
  return p;
}

void *operator new[](std::size_t size) {
  void *p = tracked_alloc(size, alignof(std::max_align_t));
  if (!p) throw std::bad_alloc();
  return p;
}

void *operator new(std::size_t size, const std::nothrow_t &) noexcept {
  return tracked_alloc(size, alignof(std::max_align_t));
}

void *operator new[](std::size_t size, const std::nothrow_t &) noexcept {
  return tracked_alloc(size, alignof(std::max_align_t));
}

void operator delete(void *ptr) noexcept { tracked_free(ptr); }
void operator delete[](void *ptr) noexcept { tracked_free(ptr); }
void operator delete(void *ptr, const std::nothrow_t &) noexcept {
  tracked_free(ptr);
}
void operator delete[](void *ptr, const std::nothrow_t &) noexcept {
  tracked_free(ptr);
}
void operator delete(void *ptr, std::size_t) noexcept { tracked_free(ptr); }
void operator delete[](void *ptr, std::size_t) noexcept { tracked_free(ptr); }

void *operator new(std::size_t size, std::align_val_t al) {
  void *p = tracked_alloc(size, static_cast<std::size_t>(al));
  if (!p) throw std::bad_alloc();
  return p;
}

void *operator new[](std::size_t size, std::align_val_t al) {
  void *p = tracked_alloc(size, static_cast<std::size_t>(al));
  if (!p) throw std::bad_alloc();
  return p;
}

void *operator new(std::size_t size, std::align_val_t al,
                   const std::nothrow_t &) noexcept {
  return tracked_alloc(size, static_cast<std::size_t>(al));
}

void *operator new[](std::size_t size, std::align_val_t al,
                     const std::nothrow_t &) noexcept {
  return tracked_alloc(size, static_cast<std::size_t>(al));
}

void operator delete(void *ptr, std::align_val_t) noexcept {
  tracked_free(ptr);
}
void operator delete[](void *ptr, std::align_val_t) noexcept {
  tracked_free(ptr);
}
void operator delete(void *ptr, std::align_val_t,
                     const std::nothrow_t &) noexcept {
  tracked_free(ptr);
}
void operator delete[](void *ptr, std::align_val_t,
                       const std::nothrow_t &) noexcept {
  tracked_free(ptr);
}
void operator delete(void *ptr, std::size_t, std::align_val_t) noexcept {
  tracked_free(ptr);
}
void operator delete[](void *ptr, std::size_t, std::align_val_t) noexcept {
  tracked_free(ptr);
}

#endif  // TICTACTOE_NO_CUSTOM_ALLOC

int main(int argc, char **argv) {
  bool header_only = false;
  bool check_zero_leaks = false;
  std::string case_name;
  int iters_override = 0;

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--header") {
      header_only = true;
    } else if (arg == "--check-zero-leaks") {
      check_zero_leaks = true;
    } else if (arg == "--case" && i + 1 < argc) {
      case_name = argv[++i];
    } else if (arg == "--iters" && i + 1 < argc) {
      iters_override = std::atoi(argv[++i]);
      if (iters_override <= 0) {
        std::cerr << "--iters must be positive\n";
        return 1;
      }
    } else {
      print_usage(argv[0]);
      return 1;
    }
  }

  if (header_only && case_name.empty()) {
    print_header();
    return 0;
  }

  if (case_name.empty()) {
    print_usage(argv[0]);
    return 1;
  }

  char arg0[] = "perf_bench";
  char arg1[] = "--console";
  char *init_argv[] = {arg0, arg1};
  ArgumentsParser::instance()->init(2, init_argv);
  GameController::instance();

  int rc = 0;
  if (case_name == "board_ops") {
    rc = run_board_ops(iters_override > 0 ? iters_override : 10000,
                       check_zero_leaks);
  } else if (case_name == "minimax_k9_cold") {
    Board board;
    UnbeatableStrategy strategy;
    rc = run_minimax_case("minimax_k9_cold", board, strategy,
                          iters_override > 0 ? iters_override : 1, true, true,
                          check_zero_leaks);
  } else if (case_name == "minimax_k9_warm") {
    rc = run_minimax_k9_warm(iters_override > 0 ? iters_override : 1,
                             check_zero_leaks);
  } else if (case_name == "minimax_k8") {
    Board board;
    UnbeatableStrategy strategy;
    board.cell(1, 1)->setPiece(Piece::OH);
    rc = run_minimax_case("minimax_k8", board, strategy,
                          iters_override > 0 ? iters_override : 1, true, true,
                          check_zero_leaks);
  } else if (case_name == "minimax_k5") {
    Board board;
    UnbeatableStrategy strategy;
    board.cell(1, 1)->setPiece(Piece::CROSS);
    board.cell(1, 2)->setPiece(Piece::OH);
    board.cell(2, 2)->setPiece(Piece::CROSS);
    board.cell(3, 3)->setPiece(Piece::OH);
    rc = run_minimax_case("minimax_k5", board, strategy,
                          iters_override > 0 ? iters_override : 10, false, true,
                          check_zero_leaks);
  } else if (case_name == "naive_turn") {
    rc = run_naive_turn(iters_override > 0 ? iters_override : 1,
                        check_zero_leaks);
  } else {
    print_usage(argv[0]);
    rc = 1;
  }

  GameController::nullify();
  ArgumentsParser::nullify();
  return rc;
}
