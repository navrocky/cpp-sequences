# Signer

[![pipeline status](https://br.rnds.pro/smev/signer-cpp/badges/master/pipeline.svg)](https://br.rnds.pro/smev/signer-cpp/-/commits/master)

Криптографический сервис, реализующий следующие функции:

- подписание бинарных данных в форматах RAW, CMS, алгоритмами RSA256, ГОСТ 34.10-2012-256, ГОСТ 3410-2012-512;
- проверка подписи данных
- вычисление хэш суммы бинарных данных алгоритмом ГОСТ 34.11-2012
- подписание XML в формате XMLDSig с учетом специфики СМЭВ
- получение информации о хранимых сертификатах

## КриптоПро

Используемые функции:

* Разное:
  - CryptAcquireContext
  - CryptReleaseContext
  - CryptGetUserKey
  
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
  - CertFindCertificateInStore
  - CertSerializeCertificateStoreElement
