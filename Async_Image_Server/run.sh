#!/bin/sh
set -x
# Запустим сервер в фоне
./build/build/Release/bin/img_server 8888 &

# Получаем PID сервера
SERVER_PID=$!;

# Ждем пару секунд, если нужно дать серверу время на старт
sleep 2;

# Запускаем тесты
pytest test;

ret_code=$?;

# Убиваем сервер
kill $SERVER_PID;

exit $ret_code
