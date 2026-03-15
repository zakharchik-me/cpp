[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/lOCEz38G)
# Домашнее задание 8

Разработайте асинхронный сервер на boost::asio, protobuf и opencv для добавления watermark'а на произвольное изображение.

## Требования к реализации

Сервер должен быть реализован с использованием протокола TCPv4 и должен запускаться с одним параметром - портом. Следующим образом:
```bash
./img_server <port>
```

Все подключения должны быть неблокирующими. Таким образом, сервер продолжает отвечать пока обрабатывает очередное изображение.

Понятно, что при таком подходе, мы упремся в железные возможности CI и детали реализацию asio, но реализация E2E-тестов этой домашней работы будет гарантировать приемлемую нагрузку.

### Протокол взаимодействия.

Сами параметры запроса передаются в следующем protobuf формате:
```c++
syntax = "proto3";

package img_server;

message WaterMark {
	int32 dx = 1;
	int32 dy = 2;
	string text = 3;
}

message Request {
	WaterMark watermark = 1;
	repeated bytes images = 2;
}
```

Ответом так же является proto-схема следующего содержимого:
```c++
syntax = "proto3";

package img_server;

message Response {
	repeated bytes images = 1;
}
```

### Наложение подписи

Для удобства тестирования и реализации функция для работы с изображением уже реализована внутри `image.h` и `image.cpp`.

Параметры функции:
- `img` - изображение во внутреннем представлении библиотеки opencv;
- `dx`, `dy` - смещение подписи;
- `text` - текст.

```c++
void add_watermark(cv::Mat &img, const std::int32_t dx, const std::int32_t dy,
                   const std::string &text) {
  const auto font_face = cv::FONT_HERSHEY_SIMPLEX;
  const auto font_scale = 1.0;
  const auto thickness = 2;
  auto baseline = 0;
  const auto text_size =
      cv::getTextSize(text, font_face, font_scale, thickness, &baseline);
  const auto x = img.cols - text_size.width - dx;
  const auto y = img.rows - text_size.height - dy;
  cv::putText(img, text, cv::Point(x, y), font_face, font_scale,
              cv::Scalar(255, 255, 255), thickness);
}
```

### Структура проекта

Решение необходимо оформить **в виде исполняемого файла**.

- Весь код должен быть внутри директории src в пространстве имен `mse`.
- Все необходимые вспомогательные классы и функции должны быть либо скрыты внутри классов, либо находиться в своем, возможно безымянном пространстве имен.
- Допускается нахождение в репозитории вспомогательных файлов, которые вы можете использовать для структурирования вашего кода и тестирования.

## Сборка проекта и запуск тестов

Чтобы упростить работу с зависимостями в проект уже предварительно добавлены и настроеные зависимости с помощью пакетного менеджера [conan2](https://conan.io).

### Сборка

Для сборки приложения из консоли следуют выполнить следующий набор инструкций:
```shell
# Подготовить сборочную директорию
mkdir build

# Установить дефолтный профиль сборки
conan profile detect --force

# Установить зависимые пакеты
conan install . --output-folder=build --build=missing -s build_type=Release

# Для cmake>=3.23
cmake --preset conan-release
cmake --build --preset conan-release
```

Детальная инструкция и примеры можно посмотреть в [документации](https://docs.conan.io/2/tutorial/consuming_packages/build_simple_cmake_project.html).

### Запуск тестов

Для установки зависимостей тестов
```bash
pip install -r requirements.txt
```

Для запуска автотестов выполнить следующую команду
```bash
pytest test
```
