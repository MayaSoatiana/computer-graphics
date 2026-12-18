# Лабораторная работа № 2 — «Камера и освещение»

Вариант 7: тор. C++20, Vulkan, GLFW, Dear ImGui, VMA, vk-bootstrap.
Основа — рабочая ЛР № 1 с тем же тором и [Vulkan Starter App](https://github.com/vladeemerr/vulkan-starter-app). Оригинальный README преподавателя находится в `README-starter.md`.

## Сборка на Windows 11

Если ЛР № 1 уже собиралась, ничего дополнительно устанавливать не нужно. Версии зависимостей и CMake preset сохранены. Распакуйте этот архив отдельно, например в `C:\CG\tor_lab2` (папка должна содержать `CMakeLists.txt`). Не переносите старую папку `build-debug`.

Откройте **Developer PowerShell for VS 2022** и выполните:

```powershell
cd C:\CG\tor_lab2
cmake --preset msvc-debug
cmake --build --preset msvc-debug --parallel
ctest --test-dir build-debug -C Debug --output-on-failure
cd build-debug\Debug
.\tor_lab2.exe
```

При первой конфигурации нужен интернет для скачивания зависимостей через FetchContent. Шейдеры `lab2.vert` и `lab2.frag` автоматически компилируются `glslc` в SPIR-V и копируются в `shaders` рядом с exe. Не нужно копировать шейдеры ЛР № 1. Запускайте приложение из каталога с exe.

### Если инструменты ещё не установлены

- Visual Studio 2022 Community или Build Tools 2022: https://visualstudio.microsoft.com/vs/older-downloads/ — Desktop development with C++, MSVC v143 x64/x86, Windows SDK, C++ CMake tools.
- Vulkan SDK x64: https://vulkan.lunarg.com/sdk/home#windows — стандартные компоненты, включая `glslc`.
- Git: https://git-scm.com/download/win; CMake 3.24+ (если отсутствует): https://cmake.org/download/.
- Драйвер видеокарты с Vulkan.

В новом терминале проверьте `cmake --version`, `git --version`, `$env:VULKAN_SDK` и `& "$env:VULKAN_SDK\Bin\glslc.exe" --version`.

Если сборка не удалась из-за старого CMake cache, из корня ЛР № 2 удалите `build-debug` (`Remove-Item -Recurse -Force build-debug`) и повторите конфигурацию и сборку. При ошибке загрузки зависимостей проверьте доступ к GitHub. При ошибках Vulkan проверьте драйвер и `vulkaninfo --summary`.

## Требования на оценку 3

- Один объект из ЛР № 1 (тор), одна камера и один направленный источник света.
- Все параметры камеры, направленного света, ambient и материала редактируются в ImGui в реальном времени.
- Нормаль каждой вершины вычисляется процедурно. Освещение Blinn-Phong вычисляется во фрагментном шейдере.
- Единственный descriptor set (set = 0, binding = 0, UBO). Точечных и прожекторных источников, SSBO, дополнительных наборов дескрипторов и визуализации источников нет — это дополнительные задания, не требуемые для оценки 3.

## Управление и демонстрация

| Раздел | Что показать |
|---|---|
| Camera | Camera Position XYZ, Yaw/Pitch/Roll, FOV; проекция, границы отсечения Near/Far. Reset Camera возвращает исходный вид. |
| Directional Light | Light Yaw/Pitch меняют направление параллельных лучей, Light Color — цвет, Light Intensity — яркость. Положение для направленного света не имеет смысла. |
| Ambient Light | Цвет и интенсивность постоянного фонового света. |
| Material (Blinn-Phong) | Albedo, Specular Color, Shininess (степень блика). Lab 1 vertex colors опционально умножает альбедо на прежний градиент. |
| Glazed teal / Copper / Matte | Три простых пресета материала: глазурь, медь, матовая керамика. Это стилизация в рамках Blinn-Phong, а не физически точная модель материала. |
| Lab 1: Transform / Trajectory Animation | Сохранённые преобразования и траектории из ЛР № 1. Анимация изначально на паузе. |
| Reset All | Сброс всех параметров. |

Порядок демонстрации: поверните камеру, поменяйте FOV и восстановите камеру; измените направление света и его цвет; установите Ambient Intensity в 0 и подвигайте источник; установите Light Intensity в 0, чтобы остался только ambient; восстановите параметры кнопкой Reset All. Поменяйте Shininess и Specular Color, затем переключите три пресета материала.

## Математика и код

### Тор и нормали

`source/tor_mesh.hpp`: 48 × 24 = 1152 вершин, 2304 треугольника, 6912 индексов. R = 0.72, r = 0.30.

```
p = ((R + r*cos(v))*cos(u), (R + r*cos(v))*sin(u), r*sin(v))
n = (cos(u)*cos(v), sin(u)*cos(v), sin(v))
```

Нормаль направлена от центра поперечного сечения трубки к её поверхности и имеет единичную длину. Вершина хранит position, color, normal. В pipeline атрибуты имеют location 0, 1, 2 соответственно.

### Камера

`source/lighting.hpp`: из yaw, pitch, roll формируется ортонормированный базис камеры. `lookAt(eye, eye + forward, up)` строит матрицу view. В перспективе `projection` зависит от FOV, aspect, near/far. Положение и ориентация камеры независимы от модели.

`shaders/lab2.vert`: мировая позиция `model * position`; нормаль переводится в мировое пространство `transpose(inverse(mat3(model))) * normal`. Обратная транспонированная матрица необходима при неравномерном растяжении. Позиция в clip space: `projection * view * model * position`.

### Blinn-Phong

`shaders/lab2.frag` вычисляет все компоненты освещения в мировых координатах:

```
N = normalize(world_normal)
L = normalize(-light_direction)
V = normalize(camera_position - world_position)  // перспектива
H = normalize(L + V)
ambient  = albedo * ambient_color * ambient_intensity
diffuse  = albedo * light_color * intensity * max(dot(N,L), 0)
specular = specular_color * light_color * intensity * max(dot(N,H),0)^shininess
result   = ambient + diffuse + specular
```

Блик учитывается только для освещённой и обращённой к наблюдателю поверхности. При ортографической проекции V = -camera_forward. Направленный источник имеет одинаковую интенсивность во всех точках, поэтому затухание по расстоянию не применяется. Ambient не имеет направления.

`source/lighting.hpp`: UBO std140 размером 304 байта, три mat4 и семь vec4. Для простоты интенсивности и коэффициент блика упакованы в w. Описание одинаково в C++ и обоих шейдерах. Буфер обновляется каждый кадр после ожидания fence, один descriptor set используется двумя стадиями.

`source/application.cpp`: интерфейс ImGui, передача параметров, vertex layout, pipeline и отрисовка. `graphics_internal.cpp`, `graphics_internal.hpp` и `math.hpp` сохранены из ЛР № 1. `main.cpp` отличается названием окна.

## Проверки

`tests/mesh_test.cpp` проверяет размеры и замкнутость сетки, индексы, ориентацию треугольников, RGB, единичные и направленные наружу нормали, ортонормированность базиса камеры и преобразование view, направление света, размер и offsets UBO. Тест успешно запущен с GCC/C++20. Также проверено совпадение деклараций UBO обоих шейдеров с C++.

Полная сборка Vulkan-приложения и компиляция GLSL не выполнялись в среде подготовки архива: здесь нет Vulkan SDK/glslc и Windows/MSVC. Команды выше предназначены для той же рабочей Windows-конфигурации, что и у ЛР № 1.
