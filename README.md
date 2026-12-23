OpenOrienteering Mapper (Android BLE Altimeter Edition)

Неофициальная модификация (форк) оригинального проекта OpenOrienteering Mapper, адаптированная для полевой рисовки спортивных карт на Android с использованием внешнего Bluetooth-альтиметра (BLE-ровера).
Unofficial fork of OpenOrienteering Mapper, customized for field orienteering mapping on Android with external BLE altimeter / rover support.

Основные доработки / Key Modifications


🇷🇺 На русском

• Поддержка внешнего BLE-альтиметра (ровера): реализован прием и обработка данных о высоте, дельте превышений, качестве RTK-сигнала и количестве спутников по протоколу Bluetooth Low Energy (BLE Notify).
• Оптимизация мобильного интерфейса (Android UI): убраны дублирующие и лишние кнопки с главного экрана для увеличения рабочей области карты на экране смартфона.
• Сборка под современные устройства (arm64-v8a): проект настроен и скомпилирован под 64-битную архитектуру Android (aarch64).

🇬🇧 In English

• External BLE Altimeter / Rover Support: added Bluetooth Low Energy (BLE Notify) integration to receive real-time altitude, elevation delta, RTK quality status, and satellite count.
• Streamlined Mobile UI: removed redundant buttons in the mobile edition to maximize map canvas space on smartphone screens.
• Modern Android Architecture (arm64-v8a): configured and built for 64-bit Android devices (aarch64).

Скачивание и установка / Download & Installation

Готовые установочные файлы (.apk) для Android доступны во вкладке Releases.
1. Перейдите в раздел Releases и скачайте актуальный .apk файл из блока Assets.
2. На Android-устройстве разрешите установку приложений из неизвестных источников.
3. Установите приложение.
(Pre-built .apk packages for Android are available on the Releases page.)

Обратная связь / Issues & Support

Эта сборка является самостоятельной модификацией и не поддерживается разработчиками оригинального OpenOrienteering Mapper.
• По вопросам, связанным с работой BLE-альтиметра и этой версии, создавайте обращения в разделе Issues данного репозитория.
• Оригинальная документация и руководство пользователя доступны на официальном сайте OpenOrienteering.

Сборка из исходного кода / Building from Source

Базовые инструкции по сборке проекта для различных платформ приведены в файле INSTALL.md. Для сборки под Android требуется Qt5 for Android, Android SDK и NDK.

Лицензия / License

Данный проект, как и оригинальный OpenOrienteering Mapper, распространяется на условиях лицензии GNU General Public License v3.0 (GPL-3.0). Полный текст лицензии находится в файле COPYING.
• Original Copyright © 2012–2025 OpenOrienteering contributors (Thomas Schöps, Kai Pastor, and others).
• Modifications Copyright © 2026 Ernst Sultanbekov (SultanInUfa).
