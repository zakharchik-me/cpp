#include "numbers.h"

namespace mse {

std::size_t sum_digits(std::int32_t number) {
  std::int64_t n = static_cast<std::int64_t>(number);
  if (n < 0) n = -n;

  std::size_t sum = 0;
  while (n > 0) {
    sum += static_cast<std::size_t>(n % 10);
    n /= 10;
  }
  return sum;
}

std::size_t count_primes(std::uint32_t limit) {
  if (limit <= 2) return 0;

  auto is_prime = [](std::uint32_t x) -> bool {
    if (x < 2) return false;
    if (x == 2) return true;
    if ((x & 1U) == 0U) return false;

    for (std::uint32_t d = 3; d <= x / d; d += 2) {
      if (x % d == 0) return false;
    }
    return true;
  };

  std::size_t cnt = 0;
  for (std::uint32_t i = 2; i < limit; ++i) {
    if (is_prime(i)) ++cnt;
  }
  return cnt;
}

std::int32_t divide(std::int32_t a, std::int32_t b) {
  if (a == std::numeric_limits<std::int32_t>::min() && b == -1) {
    return std::numeric_limits<std::int32_t>::max();
  }

  bool neg = ( (a < 0) ^ (b < 0) );

  std::int64_t dividend = static_cast<std::int64_t>(a);
  std::int64_t divisor  = static_cast<std::int64_t>(b);
  if (dividend < 0) dividend = -dividend;
  if (divisor  < 0) divisor  = -divisor;

  if (divisor == 0) {
    return std::numeric_limits<std::int32_t>::max();
  }
  if (dividend < divisor) return 0;

  std::int64_t quotient = 0;
  while (dividend >= divisor) {
    std::int64_t temp = divisor;
    std::int64_t mult = 1;

    while ((temp << 1) > 0 && (temp << 1) <= dividend) {
      temp <<= 1;
      mult <<= 1;
    }

    dividend -= temp;
    quotient += mult;
  }

  if (neg) quotient = -quotient;

  return static_cast<std::int32_t>(quotient);
}

std::int32_t roman_to_integer(const std::string &number) {
  auto val = [](char c) -> int {
    switch (c) {
    case 'I': return 1;
    case 'V': return 5;
    case 'X': return 10;
    case 'L': return 50;
    case 'C': return 100;
    case 'D': return 500;
    case 'M': return 1000;
    default:  return 0;
    }
  };

  int total = 0;
  int prev = 0;

  for (std::size_t i = 0; i < number.size(); ++i) {
    char c = number[i];
    if (std::islower(static_cast<unsigned char>(c))) {
      c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }

    int cur = val(c);
    if (cur == 0) return 0;

    if (cur > prev) {
      total += cur - 2 * prev;
    } else {
      total += cur;
    }
    prev = cur;
  }

  return total;
}


} // namespace mse
