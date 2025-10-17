# Отладка

Отладка при помощи отладчика `lldb` поддерживается в образах с тэгом `debug`. 

> [!IMPORTANT]
> Перед отладкой необходимо убедиться, что отключен Request WatchDog (`SIGNER_WATCH_DOG_CHECK_INTERVAL_IN_MSECS="0"`) и
> выключены в оркестраторе хелсчеки.

Запуск отладчика, необоходимо выполнить внутри контейнера:
```
lldb --attach-name signer
```

## Полезные команды

Для приостановки выполнения нажмите комбинацию: `Ctrl+C`

Продолжить выполнение:
```
continue
```

Вывод текущего стектрейса:
```
bt
```

Вывод всех доступных переменных:
```
frame variable
```

Вывод значения конкретной переменной или выражения:
```
print filter.name
```

```
print 1+2
```

Поставить точку остановки:
```
breakpoint set --file lib/key_containers/redis/key_containers_repository.cpp --line 156
```

Список точек останова:
```
breakpoint list
```

Step-out: 
```
next
```

Step-into:
```
thread step-in
```
Step-out:
```
thread step-out
```
