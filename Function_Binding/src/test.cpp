#include "bind.hpp"

struct Fn {
  void operator()(int) const {}
};

int main() {
  auto b = fn::bind(Fn{}, fn::_1);
  b(1);
}
