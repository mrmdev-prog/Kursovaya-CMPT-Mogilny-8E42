


```powershell
Set-Location "C:\Users\Михаил\Desktop\Курсовая ЦМПТ\CAN_Receiver"
mingw32-make SHELL=cmd.exe -j4
```

Продолжать только после успешной сборки. Файл программы: build/CAN_Receiver.elf. ELF содержит машинный код, адреса переменных и сведения для отладки. При изменении исходников сборку нужно повторить.

Скопировать файл в путь без кириллицы, поскольку используемый GDB некорректно обрабатывал исходный путь:

```powershell
New-Item -ItemType Directory -Path "C:\Users\Public\Documents\CAN_Debug" -Force
Copy-Item -LiteralPath ".\build\CAN_Receiver.elf" -Destination "C:\Users\Public\Documents\CAN_Debug\CAN_Receiver.elf" -Force
```


## 3. Запустить OpenOCD — первый терминал PowerShell

Плата подключена через USB ST-LINK.

```powershell
Set-Location "C:\Users\Михаил\Desktop\Курсовая ЦМПТ\CAN_Receiver"
openocd -f openocd-can.cfg
```

Файл openocd-can.cfg задаёт SWD 100 кГц и сохраняет эту скорость при сбросе. Это скорость отладки, а не CAN. OpenOCD обеспечивает связь GDB с аппаратным отладчиком ST-LINK.

Дождаться Listening on port 3333 for gdb connections. Оставить терминал открытым, второй экземпляр OpenOCD не запускать.


Открыть второй терминал кнопкой «+»:

```powershell
Set-Location "C:\Users\Public\Documents\CAN_Debug"
arm-none-eabi-gdb -q -ex "set pagination off" CAN_Receiver.elf
```


Вводить по одной команде, дожидаясь результата:

```gdb
target extended-remote localhost:3333
monitor reset halt
load
compare-sections .text
```

* target подключает GDB к OpenOCD на том же компьютере.
* monitor передаёт следующую команду OpenOCD.
* reset halt сбрасывает микроконтроллер и останавливает выполнение.
* load записывает открытый ELF в микроконтроллер.
* compare-sections .text проверяет совпадение машинного кода в памяти контроллера и в ELF.

```gdb
monitor reset halt
tbreak main
continue
continue
```

