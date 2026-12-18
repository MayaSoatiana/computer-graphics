# Лабораторная работа № 1 — вариант 7 «Тор»

C++20, Vulkan, GLFW, Dear ImGui, VMA, vk-bootstrap. Основа: предоставленная реализация варианта 1 и [Vulkan Starter App](https://github.com/vladeemerr/vulkan-starter-app). Оригинальный README сохранён в README-starter.md. Реализованы первые пять дополнительных заданий; шестое не требуется для оценки 4.

## Сборка с нуля на Windows 11 (x64)

1. Установите драйвер видеокарты с поддержкой Vulkan (NVIDIA, AMD или Intel).
2. Установите **Visual Studio 2022 Community** или Build Tools 2022: https://visualstudio.microsoft.com/vs/older-downloads/ . В Visual Studio Installer выберите «Разработка классических приложений на C++» (Desktop development with C++), MSVC v143 x64/x86, Windows 10/11 SDK и C++ CMake tools for Windows.
3. Установите **Vulkan SDK для Windows x64**: https://vulkan.lunarg.com/sdk/home#windows . Нужен именно SDK, а не только драйвер/runtime. Оставьте стандартные компоненты, включая glslc и validation layers.
4. Установите Git: https://git-scm.com/download/win . Если CMake недоступен, установите CMake 3.24 или новее с https://cmake.org/download/ и добавьте его в PATH.
5. Распакуйте архив, например в `C:\CG\tor_lab`. Не нужно клонировать преподавательский репозиторий: исходники и конфигурация уже в архиве. Интернет потребуется при первой конфигурации для скачивания зависимостей через FetchContent.
6. Откройте **Developer PowerShell for VS 2022** (из меню Пуск) и выполните:

```powershell
cd C:\CG\tor_lab
cmake --version
git --version
$env:VULKAN_SDK
& "$env:VULKAN_SDK\Bin\glslc.exe" --version
cmake --preset msvc-debug
cmake --build --preset msvc-debug --parallel
ctest --test-dir build-debug -C Debug --output-on-failure
cd build-debug\Debug
.\tor_lab.exe
```

Папка `C:\CG\tor_lab` должна непосредственно содержать CMakeLists.txt, CMakePresets.json и source/. Если программы не найдены, закройте терминал, установите недостающий компонент и откройте новый терминал.

Если не хочется использовать preset, эквивалентная конфигурация:

```powershell
cmake -S . -B build-debug -G "Visual Studio 17 2022" -A x64
cmake --build build-debug --config Debug --parallel
```

Release из корня: `cmake --build --preset msvc-release --parallel`, запуск из `build-debug\Release`.

### Шейдеры

CMake сам компилирует `shaders/tor.vert` и `shaders/tor.frag` в SPIR-V, сохраняет их в `build-debug/shaders` и копирует в `build-debug/Debug/shaders` (либо Release). Ручная компиляция обычно не нужна. Если нужна, из корня после сборки Debug:

```powershell
New-Item -ItemType Directory -Force build-debug\Debug\shaders | Out-Null
& "$env:VULKAN_SDK\Bin\glslc.exe" --target-env=vulkan1.1 shaders\tor.vert -o build-debug\Debug\shaders\tor.vert.spv
& "$env:VULKAN_SDK\Bin\glslc.exe" --target-env=vulkan1.1 shaders\tor.frag -o build-debug\Debug\shaders\tor.frag.spv
```

### Типичные ошибки

- `Could not find Vulkan` / отсутствует glslc: установите SDK и откройте новый терминал. Проверьте `$env:VULKAN_SDK`.
- `could not find any instance of Visual Studio`: установите VS 2022 с компонентом MSVC v143. Если используется другая версия VS, задайте подходящий генератор CMake вручную.
- Git clone / FetchContent failed: проверьте доступ к GitHub, прокси и Git. Удалите `build-debug` и повторите конфигурацию при необходимости.
- Ошибки `ImGui_ImplVulkan_InitInfo` / `PipelineInfoMain`: используйте именно зафиксированную в CMake версию ImGui, не смешивайте файлы разных версий.
- `Could not locate compiled shader`: соберите проект целиком, запускайте из папки с exe и shaders; проверьте наличие обоих `.spv`.
- Ошибки Vulkan при запуске: обновите драйвер GPU и проверьте `vulkaninfo --summary` в терминале.

## Что показать преподавателю

| № | Требование | Как проверить |
|---|---|---|
| 1 | Перспектива и ортографическая проекция | Perspective / Orthographic, FOV и Ortho Half-Height |
| 2 | Перенос, поворот, растяжение | Position, Rotation, Scale; по каждой из трёх осей |
| 3 | Сложная траектория и вращение | Play/Pause, Enable Trajectory, 3 траектории, скорость, радиус, амплитуда, частота и скорость вращения |
| 4 | Цвет из интерфейса | Color Tint (ColorEdit3) |
| 5 | Процедурный цвет каждой вершины | При белом Tint виден RGB-градиент; выбранный цвет умножается на него |

При старте анимация на паузе, чтобы было удобно показать форму. Нажмите Play для движения. Reset Animation сбрасывает время, Reset Transform — ручные преобразования, Reset Color — белый множитель. Enable Trajectory выключает и перемещение, и автоматическое вращение.

## Математика и исходники

`source/tor_mesh.hpp`: параметрический тор вокруг Z:

- x = (R + r cos(v)) cos(u)
- y = (R + r cos(v)) sin(u)
- z = r sin(v)

R = 0.72, r = 0.30; u и v от 0 до 2π (без дублирования конечной точки). 48 × 24 = 1152 вершин, 2304 треугольника, 6912 индексов uint16_t. Индексы по модулю замыкают обе окружности. Цвет берётся из локальных XYZ, нормализованных на соответствующий полуразмер, и хранится вместе с координатами.

`source/application.cpp`: загрузка вершин и индексов в Vulkan через VMA, UBO, pipeline, управление проекцией, аффинными преобразованиями, траекториями и цветом. Матрица модели T * Rz * Ry * Rx * S.

`source/math.hpp`: исходная математика матриц, включая Vulkan clip space (Y вниз, Z в [0,1]).

`shaders/tor.vert`: P * V * M * position, передача цвета в fragment shader. `tor.frag`: покомпонентное умножение интерполированного цвета на color_tint.

`source/graphics_internal.cpp`, `source/main.cpp`: стартовая Vulkan-инфраструктура и ImGui. Добавлены вызов ImGui Vulkan NewFrame, обработка свёрнутого окна, несколько проверок ошибок.

`tests/mesh_test.cpp`: независимый тест геометрии, проверяет размеры, уравнение тора, диапазон цветов, корректность индексов, замкнутость сетки и внешнее направление треугольников. Его можно также собрать напрямую любым C++20 компилятором без Vulkan.

## Статус проверки

Тест геометрии успешно выполнен с GCC/C++20. Полная сборка и графический запуск на Windows не проверены: в среде подготовки отсутствуют Vulkan SDK, Windows/MSVC и доступ к GitHub для FetchContent. Версии зависимостей взяты из CMakeLists.txt преподавательского репозитория и зафиксированы. После установки инструментов выполните команды выше для проверки сборки на своём ПК.
