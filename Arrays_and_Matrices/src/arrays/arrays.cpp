#include "arrays.h"

namespace mse {

[[nodiscard]] std::int32_t
trace(const std::vector<std::vector<std::int32_t>>& matrix) {
  const std::size_t n = matrix.size();
  std::int32_t sum = 0;
  for (std::size_t i = 0; i < n; ++i) {
    sum += matrix[i][i];
  }
  return sum;
}

// heapsort mem O 1, time (O nlogn)
static void heapsort(std::vector<std::int32_t>& a, std::size_t n, std::size_t i) {
  while (true) {
    std::size_t largest = i;
    std::size_t l = 2 * i + 1;
    std::size_t r = 2 * i + 2;

    if (l < n && a[l] > a[largest]) largest = l;
    if (r < n && a[r] > a[largest]) largest = r;

    if (largest == i) break;

    std::swap(a[i], a[largest]);

    i = largest;
  }
}

void sort(std::vector<std::int32_t>& elements) {
  const std::size_t n = elements.size();
  if (n < 2) return;

  for (std::int64_t i = static_cast<std::int64_t>(n)/2 - 1; i >= 0; --i) {
    heapsort(elements, n, i);
  }

  for (std::size_t end = n; end-- > 1;) {
    std::swap(elements[0], elements[end]);
    heapsort(elements, end, 0);
  }
}

// inplace
[[nodiscard]] std::int32_t
find_unique_element(const std::vector<std::int32_t>& elements) {
  std::int32_t x = 0;
  for (const auto v : elements) {
    x ^= v;
  }
  return x;
}

[[nodiscard]] std::size_t
find_max_square(const std::vector<std::vector<std::int8_t>>& matrix) {
  const std::size_t rows = matrix.size();
  if (rows == 0) return 0;
  const std::size_t cols = matrix[0].size();
  if (cols == 0) return 0;

  std::vector<std::size_t> dp(cols, 0);
  std::size_t best_side = 0;

  for (std::size_t i = 0; i < rows; ++i) {
    std::size_t prev_diag = 0;
    for (std::size_t j = 0; j < cols; ++j) {
      const std::size_t up = dp[j];
      const std::size_t left = (j == 0) ? 0 : dp[j - 1];
      const std::size_t diag = prev_diag;
      const std::size_t new_diag_for_next = up;

      if (matrix[i][j] == 1) {
        dp[j] = 1 + std::min(up, std::min(left, diag));
        if (dp[j] > best_side) best_side = dp[j];
      } else {
        dp[j] = 0;
      }

      prev_diag = new_diag_for_next;
    }
  }

  return best_side * best_side;
}

} // namespace mse
