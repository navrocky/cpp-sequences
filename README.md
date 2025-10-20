#Signer

[![pipeline status](https://br.rnds.pro/smev/signer-cpp/badges/master/pipeline.svg)](https://br.rnds.pro/smev/signer-cpp/-/commits/master)

Криптографический сервис, реализующий следующие функции:

- подписание бинарных данных в форматах RAW, CMS, алгоритмами RSA256, ГОСТ 34.10-2012-256, ГОСТ 3410-2012-512;
- проверка подписи данных
- вычисление хэш суммы бинарных данных алгоритмом ГОСТ 34.11-2012
- подписание XML в формате XMLDSig с учетом специфики СМЭВ
- получение информации о хранимых сертификатах

## Запуск

Типичная строка запуска:

```sh
./signer --config config.yml
```

Краткая справка по параметрам командной строки `--help`:

```
Usage: signer [options]
Provides REST API for crypto operations (signature, hash, cert info)

Options:
  -h, --help             Displays help on commandline options.
  --help-all             Displays help including Qt specific options.
  -v, --version          Displays version information.
  -c, --config <config>  Specify YAML config. Default is: ./config.yml
  -o, --opt <value>      Specify option value. Example: -o exitAfterStart=true
```

### Конфигурирование

Основным источником настроек является конфигурационный файл, который необходимо указать в параметре `--config`. 

Пример конфигурационного файла находится в файле `config_example.yml`, в нем описаны все возможные параметры.

Также имеется возможность переопределить параметры конфигурационного файла следующими способами:

1. параметр командной строки `--opt key=value`. Например:
```
./signer-cpp -c ./config.yml -o exitAfterStart=true -o log.level=debug
```
2. переменная среды с префиксом `SIGNER_` в стиле SCREAMING_SNAKE_CASE. Например
для параметра `log.maxSize` имя переменной среды будет `SIGNER_LOG_MAX_SIZE`:
```
SIGNER_LOG_MAX_SIZE=100 ./signer -c ./config.yml
```

Некоторые используемые переменные среды:

|Имя| Тип| Описание|По умолчанию|
|----|---|---|---|
| SIGNER_PORT | int |порт на котором запускается Signer | 8505
| SIGNER_BASE_PATH | string | Базовая часть пути запроса. Может использоваться совместно с reverse proxy. | 
| SIGNER_USERNAME | string |пользователь для Basic авторизации |
| SIGNER_PASSWORD | string |пароль пользователя для Basic авторизации |
| SIGNER_PROVIDER | string |тип используемого криптопровайдера |
| SIGNER_CONFIG_RELOAD_INTERVAL | int |интервал проверки изменения конфига в мсек | 5000
| SIGNER_MAX_REQUEST_SIZE | int |максимальный размер запроса в байтах (не MultiPart) | 1048576
| SIGNER_MAX_MULTIPART_SIZE | int |максимальный размер MultiPart запроса в байтах | 10485760
| SIGNER_LOG_LEVEL | string |уровень логирования | debug
| SIGNER_LOG_DIR | string |папка с логами |
| SIGNER_LOG_MAX_SIZE | int |максимальный размер файла лога | 1048576
| SIGNER_LOG_MAX_COUNT | int |максимальное количество файлов логов | 10
| SIGNER_LOG_BASE_NAME | string |базовое имя файла лога | signer
| SIGNER_LOG_COLORS | string |управление цветным выводом в консоль (on, off, auto) | auto
| SIGNER_EXIT_AFTER_START | bool |произвести инициализацию и завершиться (необходимо для выделенного прогона миграций) | false
| SIGNER_DB_MIGRATIONS_ENABLED | bool | включить автомиграции БД при старте приложения | true
| SIGNER_CSP_LICENSE | string | Лицензия КриптоПРО CSP 5. Применим к docker-образам с постфиксом csp |

### Запуск в docker

```sh
docker run -d --name signer \
  -p 8505:8505 \
  -v ./config.yml:/config.yml \
  harbor.rnds.pro/rnds/signer-cpp:smolensk-csp \
  -c /config.yml
```

### Использование вместе с reverse proxy

Поддерживаемые HTTP заголовки:

| Имя | Описание |
|-----|----------|
| `Forwarded` | Стандартный заголовок, содержащий полную информацию, кто, куда, на какой порт |
| `X-Forwarded-Host` | Исходный хост запроса |
| `X-Forwarded-Proto` | Исходная схема (протокол) запроса |
| `X-Forwarded-Path` | Исходный путь запроса (в случае если reverse proxy изменяет путь). Это нестандартный заголовок, но часто используемый. |

Также можно статически задать базовую часть пути всех запросов, так называемый base path, в конфигурационном файле 
в параметре `basePath`, либо через переменную среды `SIGNER_BASE_PATH`.

Одновременное использование `X-Forwarded-Path` и статическое конфигурирование `basePath` не поддерживается.

## КриптоПро

Перед unit-тестированием необходимо установить в систему контейнеры с ключами и сертификатами:
```
sudo cp -r scripts/keys/* /var/opt/cprocsp/keys/$USER/
```

## Метрики

Список существующих метрик:

| Имя | Тип | Описание | 
|-----|-----|----------|
| api_v1_calc_cert_digest_requests | counter:uint64 | API V1: Количество запросов вычисления ХЭШ |
| api_v1_raw_sign_requests | counter:uint64 | API V1: Количество запросов сырой подписи |
| api_v1_raw_sign_verify_requests | counter:uint64 | API V1: Количество запросов проверки сырой подписи |
| api_v1_smime_sign_requests | counter:uint64 | API V1: Количество запросов CMS подписи |
| api_v1_xml_dsig_requests | counter:uint64 | API V1: Количество запросов XML подписи |
| api_v2_calc_digest_requests | counter:uint64 | API V2: Количество запросов вычисления ХЭШ |
| api_v2_cert_info_requests | counter:uint64 | API V2: Количество запросов получения информации о сертификате |
| api_v2_cms_sign_requests | counter:uint64 | API V2: Количество запросов CMS подписи |
| api_v2_cms_sign_verify_requests | counter:uint64 | API V2: Количество запросов проверки CMS подписи |
| api_v2_raw_sign_requests | counter:uint64 | API V2: Количество запросов сырой подписи |
| api_v2_raw_sign_verify_requests | counter:uint64 | API V2: Количество запросов проверки сырой подписи |
| api_v2_xml_sign_requests | counter:uint64 | API V2: Количество запросов XML подписи |
| api_v2_xml_sign_verify_requests | counter:uint64 | API V2: Количество запросов проверки XML подписи |
| api_v3_calc_digest_requests | counter:uint64 | API V3: Количество запросов вычисления ХЭШ |
| api_v3_cert_info_requests | counter:uint64 | API V3: Количество запросов получения информации о сертификате |
| api_v3_cms_sign_requests | counter:uint64 | API V3: Количество запросов CMS подписи |
| api_v3_cms_sign_verify_requests | counter:uint64 | API V3: Количество запросов проверки CMS подписи |
| api_v3_key_containers_upload | counter:uint64 | API V3: Количество запросов на загрузку ключевых контейнеров |
| api_v3_raw_sign_hash_requests | counter:uint64 | API V3: Количество запросов на сырую подпись ХЭШ |
| api_v3_raw_sign_hash_verify_requests | counter:uint64 | API V3: Количество запросов на проверки сырой подписи ХЭШ |
| api_v3_raw_sign_requests | counter:uint64 | API V3: Количество запросов сырой подписи |
| api_v3_raw_sign_verify_requests | counter:uint64 | API V3: Количество запросов проверки сырой подписи |
| api_v3_xml_sign_requests | counter:uint64 | API V3: Количество запросов XML подписи |
| api_v3_xml_sign_verify_requests | counter:uint64 | API V3: Количество запросов проверки XML подписи |
| http_server_heavy_requests_in_flight | gauge:uint64 | Количество запросов в очереди на обработку |
| http_server_request_duration_seconds | histogram:double | Гистограмма времени исполнения запросов |
| http_server_requests_failed | counter:uint64 | Общее количество ошибочных запросов с распределением по сертификату |
| http_server_requests_total | counter:uint64 | Общее количество обработанных запросов с распределением по сертификату |
| http_server_too_many_requests | counter:uint64 | Количество отклонённых запросов с ошибкой "TOO_MANY_REQUESTS" |
| sign_errors | counter:uint64 | Количество ошибок подписания с распределением по атрибуту 'alias_or_name_or_id' |
| valid_certificates | gauge:int64 | Валидность сертификатов с распределением по имени сертификата 'alias_or_name_or_id' (1 - валидный, 0 - не валидный) |
| cp_license_is_valid | gauge:int64 | Валидность лицензии (1 - валидна, 0 - не валидна или истекла) |
| cp_license_days_to_expire | gauge:int64 | Количество дней до истечения временной или демо лицензии. Этой метрики нет, если лицензия постоянная |

### Полезная информация

Документация по КриптоПро CSP доступна для скачивания на официальном сайте: https://cryptopro.ru/products/csp/downloads
в разделе "Документация".

Хранилища ключевых контейнеров: `/var/opt/cprocsp/keys/<username>`
Хранилища сертификатов: `/var/opt/cprocsp/users/stores`, `/var/opt/cprocsp/users/<username>/stores`

Запуск графической панели управления КриптоПро осуществляется командой:

```
/opt/cprocsp/bin/amd64/cptools
```

Инструкция по утилите certmgr находится в документации "Приложение командной строки
для работы с сертификатами (certmgr) ЖТЯИ.00102-02 93 02".

Хорошая статья по изготовлению тестового контейнера с ключом для подписи:
http://blog.pws.ru/2014/05/15/crypto-pro-test-cert/

### Отладка

Подробно описана [здесь](DEBUGGING.md).

### Криптоконтейнеры

Просмотр контейнеров:
```sh
/opt/cprocsp/bin/amd64/csptest -keyset -enum_cont -fqcn -verifyc
```

### Хранилище сертификатов

Добавление сертификата в хранилище:

```sh
/opt/cprocsp/bin/amd64/certmgr -install -store uMy -file test_gost12_256.der
```

Просмотр сертификатов в хранилище:

```sh
/opt/cprocsp/bin/amd64/certmgr -list -store uMy
```

### Работа со смарт-картами и считывателями

Просмотр списка активных считывателей:

```sh
/opt/cprocsp/bin/amd64/list_pcsc
```

#### Запуск в докере с поддержкой смарт-карт (rutoken, jacarta)

При данном запуске внутри контейнера запускается демон смарт-карт и захватывает
физические устройства. Важно: на хостовой машине демон смарт-карт не должен быть запущен.

```sh
docker run -d --name signer \
  --device=/dev/bus/usb \
  -p 8505:8505 \
  -v ./config.yml:/config.yml \
  harbor.rnds.pro/rnds/signer-cpp:smolensk-csp \
  -c /config.yml
```

#### Запуск в докере с поддержкой смарт-карт и использованием хостового демона смарткарт

Данный способ позволяет запустить несколько контейнеров сайнера (замасштабировать), использующих один демон смарткарт 
и одно физическое устройство.

```sh
docker run -d --name signer \
  -v /var/run/pcscd/pcscd.comm:/var/run/pcscd/pcscd.comm \
  -p 8505:8505 \
  -v ./config.yml:/config.yml \
  harbor.rnds.pro/rnds/signer-cpp:smolensk-csp \
  -c /config.yml
```

При вызове этой команды необходимо правильно указать путь к хостовому сокету `pcscd` (в примере указан 
`/var/run/pcscd/pcscd.comm`).

В случае использования `podman` вместо `docker` при запуске необходимо добавить ключ `--priveleged` для правильного 
монтирования сокета и конфига.

### Тестовые сертификаты

В тестах OpenSSL и КриптоПРО CSP используются сертификаты и ключевые контейнеры. 
Они генерируются скриптом `scripts/generate_csp_keys.sh`. В случае истечения срока годности сертификатов необходимо 
выполнить следующие шаги:

1. Выполнить скрипт, задать PIN код `123456`. Для успешного выполнения скрипта в системе должен быть корректно 
   установлен КриптоПРО CSP >=5.0.13000 и OpenSSL с Gost engine.
2. В тесте `cryptopro_text.cpp` необходимо обновить серийный номер сертификата `integration_tests/resources/test_gost12_256.der`. 
   Серийные номер можно узнать выполнив команду: 
   ```
   openssl x509 -text -in test_gost12_256.der | grep -A 1 "Serial Number"
   ````

3. Скопировать ключевые контейнеры КриптоПро в системную папку: 
   ```
   cp -R scripts/keys/* /var/opt/cprocsp/keys/$(id -un)
   ```
   
4. Установить тестовый сертификат в хранилище КриптоПро: 
   ```
   /opt/cprocsp/bin/amd64/certmgr -install -store uMy -file integration_tests/resources/test_gost12_256.der
   ```

