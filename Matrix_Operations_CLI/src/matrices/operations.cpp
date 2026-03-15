#include "operations.h"
#include <iomanip>


Matrix addMatrices(
  const Matrix &A,
  const Matrix &B)
{
  const size_t rows = A.size();
  const size_t rowsB = B.size();
  const size_t cols = rows ? A[0].size() : 0;
  const size_t colsB = rowsB ? B[0].size() : 0;

  if (rows == 0 || rowsB == 0) {
    std::cerr << "Одна из матриц пуста.\n";
    return {};
  }
  if (cols == 0 || colsB == 0) {
    std::cerr << "Матрица имеет 0 столбцов.\n";
    return {};
  }

  if (rows != B.size() || cols != B[0].size()) {
    std::cerr << "Размеры матриц не совпадают!\n";
    return {};
  }

  Matrix C(rows, std::vector<double>(cols));
  for (size_t i = 0; i < rows; ++i)
    for (size_t j = 0; j < cols; ++j)
      C[i][j] = A[i][j] + B[i][j];

  return C;
}


Matrix multiplyMatrices(
  const Matrix& A,
  const Matrix& B)
{
  const size_t n = A.size();
  const size_t m = A[0].size();
  const size_t p = B.size();
  const size_t q = B[0].size();

  if (m != p) {
    std::cerr << "Число столбцов A должно равняться числу строк B";
    return {};
  }

  if (n == 0 || p == 0) {
    std::cerr << "Одна из матриц пуста.\n";
    return {};
  }
  if (m == 0 || q == 0) {
    std::cerr << "Матрица имеет 0 столбцов.\n";
    return {};
  }

  Matrix C(n, std::vector<double>(q, 0));

  for (size_t i = 0; i < n; ++i) {
    for (size_t k = 0; k < m; ++k) {
      const double aik = A[i][k];
      for (size_t j = 0; j < q; ++j) {
        C[i][j] += aik * B[k][j];
      }
    }
  }
  return C;
}


void printMatrix(const Matrix& matrix)
{
  if (matrix.empty() || matrix[0].empty()) {
    std::cout << "0 0\n";
    return;
  }

  const size_t rows_num = matrix.size();
  const size_t cols_num = matrix[0].size();
  std::cout << rows_num << " " << cols_num << "\n";
  for (size_t i = 0; i < rows_num; ++i) {
    for (size_t j = 0; j < cols_num; ++j) {
      if (j) std::cout << ' ';
      std::cout << matrix[i][j];
    }
    std::cout << '\n';
  }
}


bool readFileWithMatrix(
  const std::string& fileName,
  Matrix& matrix) {
  namespace fs = std::filesystem;

  std::error_code ec;
  if (!fs::exists(fileName, ec) || ec) {
    std::cerr << "Файл не существует или ошибка чтения: " << fileName
              << (ec ? (", " + ec.message()) : "") << "\n";
    return false;
  }
  if (!fs::is_regular_file(fileName, ec) || ec) {
    std::cerr << "Это не обычный файл: " << fileName
              << (ec ? (", " + ec.message()) : "") << "\n";
    return false;
  }

  std::ifstream in(fileName);
  if (!in) {
    std::cerr << "Не удалось открыть файл: " << fileName << '\n';
    return false;
  }

  size_t rows = 0, cols = 0;
  if (!(in >> rows >> cols)) {
    std::cerr << "Не удалось прочитать размеры матрицы из файла: " << fileName << "\n";
    return false;
  }
  if (rows == 0 || cols == 0) {
    std::cerr << "Некорректные размеры матрицы в файле: " << fileName << "\n";
    return false;
  }

  const size_t max = std::numeric_limits<size_t>::max();
  if (rows > max / cols) {
    std::cerr << "Слишком большие размеры матрицы в файле: "
              << fileName << "\n";
    return false;
  }

  Matrix tmp(rows, std::vector<double>(cols));
  for (size_t i = 0; i < rows; ++i) {
    for (size_t j = 0; j < cols; ++j) {
      if (!(in >> tmp[i][j])) {
        std::cerr << "Недостаточно данных файле: "
                  << fileName << "\n";
        return false;
      }
    }
  }

  {
    double extra = 0.0;
    if (in >> extra) {
      std::cerr << "Есть лишние данные в файле: "
                << fileName << "\n";
      return false;
    }
  }

  matrix.swap(tmp);
  return true;
}

