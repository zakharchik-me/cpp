#pragma once

#include <vector>
#include <iostream>
#include <fstream>
#include <limits>
#include <filesystem>
#include <system_error>
#include <string>

using Matrix = std::vector<std::vector<double>>;

Matrix addMatrices(const Matrix& A, const Matrix& B);

Matrix multiplyMatrices(const Matrix& A, const Matrix& B);

bool readFileWithMatrix(const std::string& fileName, Matrix& matrix);

void printMatrix(const Matrix& matrix);
