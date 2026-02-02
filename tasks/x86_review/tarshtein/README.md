# TarShtein

Реализуйте на языке ассемблера функцию `size_t tarshtein(char* tar)`.

Функция принимает `tar` - указатель на архив в [формате tar](https://www.gnu.org/software/tar/manual/html_node/Standard.html).

Функция должна посчитать количество файлов с именем `caos.eml`.

Например, строит посчитать файлы с полными именами `caos.eml`, `a/caos.eml`, `a/b/c/caos.eml`,
но не стоит считать файлы `caos`, `caos.eml/a`, `caos.eml.sum`, `gorilla.eml`.

Гарантируется, что длина полных имён файлов не превосходит 99.

Запрещено использовать функции из стандартной библиотеки C.

## Примеры

Архивы были получены с помощью утилиты [tar](https://man7.org/linux/man-pages/man1/tar.1.html).

```shell
tar cf secret.tar secret/
```

Распаковать архив можно командой:

```shell
tar xf secret.tar
```
