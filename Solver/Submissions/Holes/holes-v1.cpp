#include "nqueens.h"

#include <algorithm>
#include <cstdint>

namespace {
using Mask = std::uint64_t;
using Solutions = std::vector<std::vector<int>>;

struct Search {
  int n;
  std::vector<Mask> allowed;
  std::vector<int> path;
  Solutions results;
  bool reverse;

  void emit(int row, Mask bit) {
    path[reverse ? n - 1 - row : row] = __builtin_ctzll(bit);
    results.emplace_back(path.begin(), path.end());
  }

  // Attacks are projected onto the current row. Holes only filter candidates.
  // Handle two adjacent rows per call and recurse only on a nonempty domain.
  void visit(int row, Mask candidates, Mask cols, Mask left, Mask right) {
    while (candidates) {
      const Mask a = candidates & -candidates;
      candidates -= a;
      if (row == n - 1) { emit(row, a); continue; }
      const Mask used = cols | a, l = (left | a) << 1, r = (right | a) >> 1;
      Mask next = allowed[row + 1] & ~(used | l | r);
      path[reverse ? n - 1 - row : row] = __builtin_ctzll(a);
      while (next) {
        const Mask b = next & -next;
        next -= b;
        if (row + 2 == n) { emit(row + 1, b); continue; }
        const Mask used2 = used | b, l2 = (l | b) << 1, r2 = (r | b) >> 1;
        const Mask safe = allowed[row + 2] & ~(used2 | l2 | r2);
        if (safe) {
          path[reverse ? n - 2 - row : row + 1] = __builtin_ctzll(b);
          visit(row + 2, safe, used2, l2, r2);
        }
      }
    }
  }

  // Absolute diagonal IDs allow these rows to be assigned in any order.
  // This path is used only when 2*n-1 diagonal IDs fit in one word.
  void constrained(Mask rows, Mask cols, Mask down, Mask up, int threshold) {
    int best = threshold + 1, chosen = __builtin_ctzll(rows);
    Mask choices = allowed[chosen] & ~(cols | (down >> chosen) | (up >> (n-1-chosen)));
    for (Mask scan = rows; scan; scan &= scan - 1) {
      const int i = __builtin_ctzll(scan);
      const Mask safe = allowed[i] & ~(cols | (down >> i) | (up >> (n-1-i)));
      if (!safe) return;
      const int size = __builtin_popcountll(safe);
      if (size < best) { best = size; chosen = i; choices = safe; }
    }
    rows &= ~(Mask{1} << chosen);
    while (choices) {
      const Mask a = choices & -choices;
      choices -= a;
      path[chosen] = __builtin_ctzll(a);
      if (!rows) results.emplace_back(path.begin(), path.end());
      else constrained(rows, cols | a, down | (a << chosen), up | (a << (n-1-chosen)), threshold);
    }
  }
};
}  // namespace

std::vector<std::vector<int>> solveHoles(int n, const std::vector<std::string>& grid) {
  if (n < 1 || n > 64 || static_cast<int>(grid.size()) != n) return {};
  Search s{n, std::vector<Mask>(n), std::vector<int>(n), {}, false};
  int smallest = n;
  for (int r = 0; r < n; ++r) {
    if (static_cast<int>(grid[r].size()) != n) return {};
    for (int c = 0; c < n; ++c) {
      if (grid[r][c] == '.') s.allowed[r] |= Mask{1} << c;
      else if (grid[r][c] != 'H') return {};
    }
    if (!s.allowed[r]) return {};
    smallest = std::min(smallest, __builtin_popcountll(s.allowed[r]));
  }
  constexpr int threshold = 4;
  if (smallest < n && smallest <= threshold && n <= 32) {
    s.constrained((Mask{1} << n) - 1, 0, 0, 0, threshold);
  } else {
    // Start at the more restricted end; output positions keep original row IDs.
    for (int r = 0; r < n / 2; ++r) {
      const int a = __builtin_popcountll(s.allowed[r]);
      const int b = __builtin_popcountll(s.allowed[n-1-r]);
      if (a != b) { s.reverse = b < a; break; }
    }
    if (s.reverse) std::reverse(s.allowed.begin(), s.allowed.end());
    s.visit(0, s.allowed.front(), 0, 0, 0);
  }
  return std::move(s.results);
}
