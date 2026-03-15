#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "operations.h"

namespace {
  void printUsage(const char* prog) {
    std::cerr
      << "Использование:\n  "
      << prog
      << " <matrix.txt> [--add <matrix.txt> | --mult <matrix.txt>] ...\n";
  }
}

int main(int argc, char** argv)
{
  if (argc < 2) {
    printUsage(argv[0]);
    return 1;
  }

  Matrix acc;
  if (!readFileWithMatrix(argv[1], acc)) {
    return 1;
  }
  if (acc.empty() || acc[0].empty()) {
    std::cerr << "Первая матрица пуста.\n";
    return 1;
  }

  for (int i = 2; i < argc; ) {
    const std::string op = argv[i];
    if (op != "--add" && op != "--mult") {
      std::cerr << "Ожидалась операция --add или --mult, получено: "
                << op << '\n';
      printUsage(argv[0]);
      return 1;
    }
    if (i + 1 >= argc) {
      std::cerr << "Ошибка после " << op << " ожидается имя файла матрицы.\n";
      printUsage(argv[0]);
      return 1;
    }

    Matrix rhs;
    if (!readFileWithMatrix(argv[i+1], rhs)) {
      return 1;
    }
    if (rhs.empty() || rhs[0].empty()) {
      std::cerr << "Матрица из файла " << argv[i+1] << " пуста.\n";
      return 1;
    }

    Matrix res = (op == "--add") ? addMatrices(acc, rhs) : multiplyMatrices(acc, rhs);
    if (res.empty()) return 1;
    acc.swap(res);
    i += 2;
  }

  printMatrix(acc);
  return 0;
}
