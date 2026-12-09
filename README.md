# Системное и сетевое программирование

Исходные коды практических и лабораторных работ по курсам **«Системное программирование»** и **«Сетевое программирование»**.

* **Студент:** Бабаян Эдгар Артемович
* **Группа:** 9/3-РПО-24/2
* **Учебное заведение:** Колледж Цифровых Технологий «Академия ТОП» (Санкт-Петербург)
* **Преподаватель:** Штейнберг Э.Э.
* **Среда разработки:** Visual Studio 2022 / Visual Studio Code
* **Язык и компилятор:** C++17 / C++20 (MSVC / MinGW-W64, `ws2_32`)

---

## Выполненные задания

| № | Задание | Папка в репозитории | Протокол / Технология |
| :-: | :--- | :--- | :--- |
| 1 | ООП-обёртка для работы с сокетами (`TcpSocket.hpp`) | [[`01_oop_socket/`](https://github.com)](https://github.com/Edgar777730/TOPCollege-SysNet/tree/master/01_oop_socket) | TCP, RAII, Winsock2 |
| 2 | Сетевая игра «Камень, ножницы, бумага» на 2 игроков | [[`02_rps_game/`](https://github.com)](https://github.com/Edgar777730/TOPCollege-SysNet/tree/master/02_rps_game) | TCP, `network_common.hpp`|
| 3 | Многопользовательский чат (вывод сообщений на сервере) | [[`03_server_chat/`](https://github.com)](https://github.com/Edgar777730/TOPCollege-SysNet/tree/master/03_server_chat) | TCP, `std::thread`, `std::mutex` |
| 4 | Полноценный чат с рассылкой сообщений всем клиентам | [[`04_broadcast_chat/`](https://github.com)](https://github.com/Edgar777730/TOPCollege-SysNet/tree/master/04_broadcast_chat) | TCP, многопоточность (клиент/сервер) |
| 5 | Сетевая игра «Крестики-нолики» с валидацией ходов | [[`client_server/`](https://github.com)](https://github.com/Edgar777730/TOPCollege-SysNet/tree/master/client_server) | UDP, фильтрация по `sockaddr_in` |
| 6 | HTTP/1.1-сервер для отображения `.txt` и `.log` файлов | [[`http_server/`](https://github.com)](https://github.com/Edgar777730/TOPCollege-SysNet/tree/master/http_server) | TCP, HTTP GET, статус `404` |
| 7 | Сетевая игра «Крестики-нолики» с валидацией ходов | [`client_server/`](client_server/) | UDP, фильтрация по `sockaddr_in` |
---

## Базовые шаблоны с лекций

* [[`include/`](https://github.com)](https://github.com/Edgar777730/TOPCollege-SysNet/tree/master/include) — кроссплатформенный заголовок `network_common.hpp` и сериализация `serialized_data.hpp`.
* [[`serialization/`](https://github.com)](https://github.com/Edgar777730/TOPCollege-SysNet/tree/master/serialization) — передача пользовательских структур по сети в виде потока байт.
* [[`async_connections/`](https://github.com)](https://github.com/Edgar777730/TOPCollege-SysNet/tree/master/async_connections) — асинхронная обработка клиентов в отдельных потоках (`std::thread`).

---

## Сборка проектов

### Вариант 1: Через CMake (Visual Studio / CLI)
```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### Вариант 2: Быстрая компиляция в MinGW / Git Bash
```bash
g++ -std=c++17 -Iinclude server.cpp -o server.exe -lws2_32
g++ -std=c++17 -Iinclude client.cpp -o client.exe -lws2_32
```
