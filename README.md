# EFI Loader

UEFI загрузчик, который устанавливает EFI Memory Driver перед загрузкой Windows.

## Как это работает

```
UEFI Firmware
     |
     v
Loader.efi (установлен как bootmgfw.efi)
     |
     ├── 1. Загружает EfiMemoryDriver.efi (не критично при ошибке)
     |
     ├── 2. Ждёт 1 секунду
     |
     └── 3. Загружает bootmgfw_orig.efi (оригинальный Windows загрузчик)
              |
              v
         Windows Boot
```

Loader заменяет стандартный Windows Boot Manager (`bootmgfw.efi`). При загрузке:
1. Загружает и запускает `EfiMemoryDriver.efi` - драйвер остаётся резидентным в памяти
2. Загружает оригинальный `bootmgfw_orig.efi` - Windows загружается как обычно
3. Если EfiMemoryDriver не найден - продолжает загрузку Windows (не критичная ошибка)
4. Если Windows загрузчик не найден - выводит ошибку и предлагает перезагрузку

## Связанные репозитории

| Репозиторий | Описание |
|---|---|
| [**efi-memory-driver**](https://github.com/aheartlessman/efi-memory-driver) | UEFI драйвер, который загружается Loader-ом |
| [**efi-loader**](https://github.com/aheartlessman/efi-loader) | UEFI загрузчик (этот репо) |
| [**efi-client**](https://github.com/aheartlessman/efi-client) | Windows клиент для взаимодействия с драйвером |

## Структура

```
Loader/
├── Loader.c      # Единственный исходный файл
└── Loader.inf    # EDK2 module definition
```

## Сборка

Loader собирается вместе с EfiMemoryDriver через общий `.dsc` файл.

```bash
cd edk2
git clone https://github.com/aheartlessman/efi-memory-driver.git EfiMemoryDriver
git clone https://github.com/aheartlessman/efi-loader.git Loader

edksetup.bat
cd EfiMemoryDriver
build_efi.bat
```

Результат: `Build/EfiMemoryDriver/RELEASE_VS2019/X64/Loader.efi`

## Установка

См. README в репозитории **efi-memory-driver** - там есть `install_efi.bat`, который устанавливает и Loader, и Driver.

## Пути на EFI разделе

```
S:\EFI\Microsoft\Boot\
├── bootmgfw.efi          # <- Loader.efi (заменяет оригинал)
├── bootmgfw_orig.efi     # <- Оригинальный Windows Boot Manager
└── EfiMemoryDriver.efi   # <- Драйвер
```
