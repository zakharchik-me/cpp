# ITMO C++ Programming Labs

This repository contains my laboratory assignments in C++, covering programming fundamentals, algorithms, data structures, template-based abstractions, file processing, and asynchronous network programming.

Each lab is placed in a separate folder named after the main topic of the assignment. Below you can find a short overview of every lab included in this repository.

## [Loops_and_Conditionals](./Loops_and_Conditionals/)

Implemented basic algorithmic tasks using loops and conditional statements, including digit summation, prime counting, integer division without using multiplication or division operators, and Roman numeral conversion.

## [Arrays_and_Matrices](./Arrays_and_Matrices/)

Implemented core algorithms for arrays and matrices, including matrix trace computation, manual sorting, finding a unique array element, and detecting the largest square of ones in a binary matrix.

## [Matrix_Operations_CLI](./Matrix_Operations_CLI/)

Developed a command-line utility for reading matrices from files and applying matrix addition and multiplication in the order specified by command-line arguments.

## [Gaussian_Blur](./Gaussian_Blur/)

Built a BMP image processing program that reads an image, applies a Gaussian blur filter using standard C++ tools, and writes the processed result back to disk.

## [Huffman_Coding](./Huffman_Coding/)

Implemented a two-pass Huffman compression and decompression utility with command-line support, compression statistics output, and unit tests for boundary and large-file cases.

## [Lazy_String](./Lazy_String/)

Implemented a custom string library with lazy copying semantics, copy-on-write behavior, STL-like string operations, and support for case-insensitive comparisons.

## [Function_Binding](./Function_Binding/)

Implemented a custom version of `std::bind` using variadic templates, placeholders, perfect forwarding, and support for partial argument binding.

## [Async_Image_Server](./Async_Image_Server/)

Developed an asynchronous TCP server based on Boost.Asio, Protobuf, and OpenCV for processing incoming images and adding watermarks without blocking concurrent connections.
