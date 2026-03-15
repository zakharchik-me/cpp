#!/bin/sh
# Подготовить сборочную директорию
mkdir -p build

pip install -r requirements.txt

# Установить дефолтный профиль сборки
conan profile detect --force

# Установить зависимые пакеты
conan install . --output-folder=build --build=missing -s build_type=Release -c tools.system.package_manager:mode=install -c tools.system.package_manager:sudo=True

# Для cmake>=3.23
cmake --preset conan-release
cmake --build --preset conan-release

