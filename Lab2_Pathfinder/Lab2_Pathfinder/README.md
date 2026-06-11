# PathfinderCpp

C++ порт лабораторной **Pathfinder — Поиск пути по стрелкам**.  
GUI — SFML (то же, что в galaxy generator). OpenCV не нужен.

---

## Структура

```
PathfinderCpp/
├── CMakeLists.txt
└── src/
    ├── main.cpp                      ← SFML окно + кнопки
    ├── ObjectInfo.h                  ← структуры данных
    ├── CustomCv.h / .cpp             ← image processing (pure C++)
    └── PathfinderProcessor.h / .cpp  ← алгоритм поиска пути
```

---

## Зависимости

- **SFML 2.5+** или **SFML 3.x** (Graphics, Window, System)
- **CMake 3.16+**
- Компилятор C++20 (GCC 10+, Clang 12+, MSVC 2019+)

---

## Сборка (Windows — тот же SFML что в galaxy generator)

Открой CMakeLists.txt в CLion / VS Code и укажи путь к SFML:

```cmake
set(SFML_DIR "C:/SFML-3.0.2/lib/cmake/SFML")  # добавь эту строку вверху
```

Затем в терминале:
```bash
mkdir build && cd build
cmake .. -DSFML_DIR="C:/SFML-3.0.2/lib/cmake/SFML"
cmake --build . --config Release
```

EXE будет в build/Release/PathfinderCpp.exe  
Рядом с EXE должны лежать SFML DLL (скопируй из SFML/bin/).

---

## Сборка (Linux)

```bash
sudo apt install libsfml-dev cmake g++
mkdir build && cd build
cmake ..
cmake --build .
./PathfinderCpp
```

---

## Использование

| Кнопка | Действие |
|--------|----------|
| **Загрузить** | Открыть JPG/PNG из папки Samples/ |
| **Найти клад!** | Запустить обработку |
| **Дальше >>** | Следующий промежуточный шаг |
| **Сохранить** | Сохранить итоговое изображение |

Начинай с `Samples/simple`.
