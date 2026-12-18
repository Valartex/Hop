<div align="center">
  <img src="docs/hop/images/hop.png" alt="Hop" width="88" height="88">
  <h1>Hop</h1>
  <p><strong>Ваши VPN-подписки — в одном приложении для Windows и Android.</strong></p>
  <p>Подключайтесь через VLESS / Reality или AmneziaWG.<br>Выбирайте, какие сайты открывать через VPN, и держите под рукой резервные локации.</p>
  <p>
    <a href="#скачать"><img src="docs/hop/images/platforms.svg" alt="Windows и Android"></a>
    <a href="LICENSE"><img src="docs/hop/images/license.svg" alt="Лицензия GPLv3"></a>
  </p>
  <p><a href="README.md">English</a> · <strong>Русский</strong></p>
  <p><a href="https://github.com/Valartex/Hop/releases/download/v0.2.56/Hop-0.2.56-windows-x64.msi"><strong>Скачать для Windows</strong></a> · <a href="https://github.com/Valartex/Hop/releases/download/v0.3.0.10/Hop-0.3.0.10-android-arm64-v8a.apk"><strong>Скачать для Android</strong></a> · <a href="#возможности">Возможности</a> · <a href="CHANGELOG_RU.md">Журнал изменений</a> · <a href="https://github.com/Valartex/Hop/issues">Обратная связь</a></p>
</div>

<p align="center">
  <img src="docs/hop/images/hero-demo-en.webp" alt="Демонстрация Hop: выбор локации, подключение, время ответа и скорости загрузки и отдачи через VPN и напрямую" width="1000">
</p>

## Зачем Hop

- **Подписки в одном списке.** Соберите подключения разных VPN-сервисов
  в одном месте и находите нужные локации через поиск.
- **Свои правила для сайтов.** Выбирайте, какие сайты открывать через VPN,
  какие — напрямую, а какие блокировать.
- **Резерв на случай обрыва.** Закрепите нужную локацию или укажите,
  в каком порядке Hop должен пробовать другие серверы при потере связи.
- **Наглядная статистика.** Следите за временем ответа и скоростью загрузки
  и отдачи через VPN и напрямую. Смотрите, как менялась задержка
  за последние семь дней.

## Скачать

| Платформа | Загрузка |
| --- | --- |
| Windows x64 | [Установщик 0.2.56](https://github.com/Valartex/Hop/releases/download/v0.2.56/Hop-0.2.56-windows-x64.msi) |
| Android 9+ (ARM64) | [APK 0.3.0.10](https://github.com/Valartex/Hop/releases/download/v0.3.0.10/Hop-0.3.0.10-android-arm64-v8a.apk) |
| macOS, Linux, iOS | Пока недоступно |

[Журнал изменений](CHANGELOG_RU.md)

## Hop на Android

<table>
  <tr>
    <td width="33%" align="center" valign="top">
      <img src="docs/hop/images/android-connections-demo-en.webp" alt="Демонстрация Hop для Android: выбор локации, подключение, время ответа, скорости через VPN и напрямую, отключение" width="300">
      <p><strong>Подключение и статистика</strong></p>
    </td>
    <td width="33%" align="center" valign="top">
      <img src="docs/hop/images/android-pool-demo-en.webp" alt="Демонстрация Hop для Android: включение автовыбора, настройка смены сети и перетаскивание резервных локаций" width="300">
      <p><strong>Резервные локации</strong></p>
    </td>
    <td width="33%" align="center" valign="top">
      <img src="docs/hop/images/android-routes-demo-en.webp" alt="Демонстрация Hop для Android: добавление правила для прямого доступа к сайту, смена приоритета перетаскиванием, применение и удаление смахиванием" width="300">
      <p><strong>Правила для сайтов</strong></p>
    </td>
  </tr>
</table>

В версии для телефона — компактные карточки подключений и управление жестами.
Подписки, резервные локации и правила для сайтов можно расставлять
перетаскиванием, а смахивание влево открывает кнопку удаления.
В карточке подключения видны время ответа и скорость
загрузки и отдачи через VPN и напрямую.

Можно включить выбор локации при переходе между Wi-Fi и мобильным интернетом:
по Wi-Fi Hop использует обычные локации, а в мобильной сети — профили,
которые вы отметили для работы в ограниченных сетях. Эта настройка действует
при автовыборе; в ручном режиме выбранная локация сохраняется.

## Возможности

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/hop/images/connections-demo-en.webp" alt="Быстрый поиск" width="440">
      <p><strong>Быстрый поиск</strong><br>Найдите сервер по названию или подписке и выберите локацию для подключения.</p>
    </td>
    <td width="50%" valign="top">
      <img src="docs/hop/images/pool-demo-en.webp" alt="Резервные локации" width="440">
      <p><strong>Резервные локации</strong><br>Расставьте серверы в нужном порядке — Hop будет использовать их при потере связи.</p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/hop/images/routes-demo-en.webp" alt="Правила для сайтов" width="440">
      <p><strong>Правила для сайтов</strong><br>Настройте исключения: какие сайты открывать через VPN, а какие — напрямую.</p>
    </td>
    <td width="50%" valign="top">
      <img src="docs/hop/images/history-demo-en.webp" alt="История соединения" width="440">
      <p><strong>История соединения</strong><br>График задержки и неудачных проверок помогает оценить стабильность локации.</p>
    </td>
  </tr>
</table>

Интерфейс доступен на русском, английском и китайском языках.

## С чего начать

В разделе **Подключения** добавьте подписку, ключ доступа или файл
конфигурации и выберите локацию. Исключения для сайтов настраиваются
в разделе **Маршруты**, а резервные серверы — в **Автопереключении**.

## Частые вопросы

<details>
<summary><strong>Нужна ли отдельная VPN-подписка?</strong></summary>

Да, либо конфигурация собственного сервера. Hop работает с вашими подключениями
и сам по себе не предоставляет доступ к VPN.

</details>

<details>
<summary><strong>Hop сам переключает серверы?</strong></summary>

В ручном режиме Hop использует только выбранную локацию. В автоматическом —
переключается по заданным вами правилам. Работающее соединение сохраняется,
даже если появился более быстрый сервер.

</details>

<details>
<summary><strong>Что происходит при обрыве VPN?</strong></summary>

В Windows трафик, который должен идти через VPN, блокируется до восстановления
связи. Сайты с прямым доступом продолжают работать. Если вы сами отключаете VPN
или закрываете Hop, защита снимается; до запуска приложения она не действует.

В Android блокировку можно включить в системных настройках VPN.
При остановке VPN Android перекрывает доступ и к сайтам, для которых
настроено прямое подключение.

IPv6 во время VPN-сессии блокируется. Его передача через туннель пока
не поддерживается.

</details>

## Обратная связь

[Сообщить об ошибке или предложить улучшение](https://github.com/Valartex/Hop/issues).
Не публикуйте ссылки на подписки, ключи доступа и пароли.

## Лицензия

Hop создан на основе [Amnezia VPN](https://github.com/amnezia-vpn/amnezia-client)
и распространяется под лицензией [GPLv3](LICENSE).
[Сведения о сторонних компонентах](THIRD_PARTY_LICENSES.md).

<details>
<summary>Сборка из исходников</summary>

[Windows](docs/hop/build.md) · [Android](platforms/android/README.md) ·
[Архитектура](docs/hop/architecture.md)

</details>
