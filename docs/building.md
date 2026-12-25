# Локальная сборка на Windows

Нужны Git, JDK 17 и Android SDK (платформа 35 и Build Tools 34.0.0 для сборки v2.56.0). Скрипт ищет инструменты в `%LOCALAPPDATA%\StradaOS-Custom\jdk` и `%LOCALAPPDATA%\StradaOS-Custom\sdk`, затем использует `JAVA_HOME` и `ANDROID_HOME`. Параметры `-JavaHome` и `-SdkRoot` позволяют явно указать пути.

В PowerShell из корня `StradaOS-Custom`:

```powershell
.\scripts\build.ps1 -Variant Original
.\scripts\build.ps1 -Variant Custom
```

Скрипт сверяет, что тег `v2.56.0` указывает на `4c72de3c06c2506d43eb3d1d66d62e73da98acf0`. Он экспортирует чистые исходники во временный каталог и применяет патчи только для Custom. Локальный `upstream/` используется как кэш Git; незакоммиченные изменения в нём не входят в сборку. APK появляются в `out\v2.56.0\Original\` и `out\v2.56.0\Custom\`.

| Вариант | Пакет | Назначение |
| --- | --- | --- |
| Original | `com.stradaos.launcher.debug` | Контрольная сборка. Может конфликтовать с официальной тестовой версией StradaOS Prueba. |
| Custom | `com.stradaos.launcher.custom.preview` | Отдельная тестовая сборка с обычной отладочной подписью и отключённой проверкой официальных обновлений. |

Для варианта Custom ещё не настроен выпуск с постоянной подписью. Первую проверку выполняйте на эмуляторе.
