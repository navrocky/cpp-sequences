# Signer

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

### Запуск в docker

```sh
docker run -d --name signer \
  -p 8505:8505 \
  -v config.yml:/config.yml \
  harbor.rnds.pro/rnds/signer:smolensk-csp \
  -c /config.yml
```

### Переменные среды

Имеется возможность переопределить значения в конфиге для всех параметров используя специальный паттерн имени
переменной среды. Пример:

Для параметра `log.maxSize` имя переменной среды будет `SIGNER_LOG_MAX_SIZE`:

```
log:
  maxSize: 100
```

Используемые переменные среды:

* **SIGNER_PORT** - порт на котором запускается Signer (8505)
* **SIGNER_USERNAME** - пользователь для Basic авторизации
* **SIGNER_PASSWORD** - пароль пользователя для Basic авторизации
* **SIGNER_PROVIDER** - тип используемого криптопровайдера
* **SIGNER_CONFIG_RELOAD_INTERVAL** - интервал проверки изменения конфига в мсек. (5000)
* **SIGNER_MAX_REQUEST_SIZE** - максимальный размер запроса в байтах (не MultiPart)
* **SIGNER_MAX_MULTIPART_SIZE** - максимальный размер MultiPart запроса в байтах
* **SIGNER_LOG_LEVEL** - уровень логирования (debug)
* **SIGNER_LOG_DIR** - папка с логами
* **SIGNER_LOG_MAX_SIZE** - максимальный размер файла лога (1048576)
* **SIGNER_LOG_MAX_COUNT** - максимальное количество файлов логов (10)
* **SIGNER_LOG_BASE_NAME** - базовое имя файла лога (signer)
* **SIGNER_LOG_COLORS** - управление цветным выводом в консоль (on, off, auto)

## КриптоПро

Используемые функции:

* Разное:
  - CryptAcquireContext
  - CryptReleaseContext
  - CryptGetUserKey
  - CryptGetUserKey
  - CryptDestroyKey
  - CryptGetKeyParam
  - CryptSetProvParam
  - CryptImportPublicKeyInfo
  - GetLastError
  - FormatMessage
  - FileTimeToSystemTime

* Хеширование:
  - CryptCreateHash
  - CryptHashData
  - CryptGetHashParam
  - CryptDestroyHash

* RAW подпись:
  - CryptSignHash
  - CryptVerifySignature

* CMS подпись:
  - CryptSignMessage
  - CryptVerifyMessageSignature
  - CryptVerifyDetachedMessageSignature

* Работа с сертификатами
  - CertGetNameString
  - CertSetCertificateContextProperty
  - CertCreateCertificateContext
  - CertFreeCertificateContext
  - CertFindCertificateInStore
  - CertEnumCertificatesInStore
  - CertSerializeCertificateStoreElement
  - CertOpenStore
  - CertCloseStore

Перед unit-тестированием необходимо установить в систему контейнеры с ключами и сертификатами:
```
sudo cp -r scripts/keys/* /var/opt/cprocsp/keys/$USER/
```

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
  -v config.yml:/config.yml \
  harbor.rnds.pro/rnds/signer:smolensk-csp \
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
