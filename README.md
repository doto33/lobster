# Песочница — Windows 11

Нативный прототип на чистом C++17, CMake и Win32/GDI. Движки Unity и Unreal не используются.

## Сборка

Откройте PowerShell в этой папке:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Готовый файл:

```text
build\Release\Sandbox.exe
```

Управление: WASD — движение камеры, левая кнопка мыши — поставить блок, правая — удалить, 1–5 — выбрать блок, Esc — выход.

## Сборка через GitHub Actions

Загрузите папку в GitHub-репозиторий. Workflow `.github/workflows/build-windows.yml` запустится после push, pull request или вручную через `Actions → Build Sandbox for Windows → Run workflow`.

После успешной сборки откройте workflow и скачайте artifact `Sandbox-Windows-x64`. Внутри находится `Sandbox.exe`.
