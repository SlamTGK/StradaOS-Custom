# Сборка оригинала на Windows

Цель — получить контрольную сборку до внесения изменений. Нужны Git, JDK 17 и Android SDK с платформой 35. Укажите расположение SDK через `ANDROID_HOME` или локальный файл `upstream/local.properties`.

В PowerShell из корня этого репозитория, если каталог `upstream` ещё не создан:

```powershell
git clone --depth 1 --single-branch --branch v2.56.0 https://github.com/lordnordic-debug/StradaOS.git upstream
cd upstream
git rev-parse HEAD
```

Проверьте, что получен коммит `4c72de3c06c2506d43eb3d1d66d62e73da98acf0`. При расхождении остановитесь и проверьте источник. Из каталога `upstream`:

```powershell
.\gradlew.bat :app:assembleDebug
Get-ChildItem .\app\build\outputs\apk\debug\*.apk
```

Это отладочный вариант оригинала с суффиксом `.debug`. Он может конфликтовать с установленной тестовой версией StradaOS Prueba. Для первой проверки используйте эмулятор. Инструкция основана на [требованиях проекта](https://github.com/lordnordic-debug/StradaOS/blob/v2.56.0/CONTRIBUTING.md); локальная сборка пока не проверена.
