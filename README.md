# Barsy

Aplicativo desktop para Windows em C++17 com Qt 6 (Widgets) e CMake.

## Estrutura

- `src/main.cpp` — ponto de entrada; cria a `QApplication` e abre a `MainWindow`.
- `src/gui/MainWindow.h` / `src/gui/MainWindow.cpp` — janela principal.
- `CMakeLists.txt` — configuração do build.

## Pré-requisitos

- Qt 6 com o módulo Widgets (kit MSVC ou MinGW)
- CMake 3.16 ou superior
- Compilador C++17 compatível com o kit escolhido (Visual Studio ou MinGW)

## Compilar

Abra o terminal do kit do Qt (ou informe o caminho do Qt em `CMAKE_PREFIX_PATH`):

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"
cmake --build build --config Debug
```

Para MinGW:

```sh
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/mingw_64"
cmake --build build
```

O executável fica em `build/Debug/Barsy.exe` (ou `build/Release/Barsy.exe`).

## Executar / distribuir

O CMake já executa `windeployqt` como passo pós-build no Windows, copiando as DLLs do Qt, plugins e runtime do compilador para a pasta de build. Basta executar `build\Barsy.exe` (ou `build\Debug\Barsy.exe` / `build\Release\Barsy.exe` em builds multi-config).

Para redistribuir, copie a pasta de build ou rode manualmente:

```sh
windeployqt build/Barsy.exe
```
