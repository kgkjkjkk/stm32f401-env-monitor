#!/usr/bin/env bash
set -euo pipefail
mkdir -p build
cd build
get() {
  if [[ ! -d $3 ]]; then
    git clone --quiet --depth 1 --branch "$2" "https://github.com/$1.git" "$3"
  fi
  git -C "$3" rev-parse HEAD
}
get STMicroelectronics/stm32f4xx-hal-driver v1.8.3 hal
get STMicroelectronics/cmsis-device-f4 v2.6.10 device
get ARM-software/CMSIS_5 5.9.0 cmsis
get FreeRTOS/FreeRTOS-Kernel V11.1.0 kernel
cp hal/Inc/stm32f4xx_hal_conf_template.h stm32f4xx_hal_conf.h
flags=(-I. -I.. -I../port -Ihal/Inc -Idevice/Include -Icmsis/CMSIS/Core/Include -Ikernel/include -Ikernel/portable/GCC/ARM_CM4F -DSTM32F401xE -DUSE_HAL_DRIVER -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -std=c11 -Os -Wall -Werror)
arm-none-eabi-gcc "${flags[@]}" -c ../monitor.c ../industrial.c ../stm32_port.c ../port/tasks.c
arm-none-eabi-ld -r monitor.o industrial.o stm32_port.o tasks.o -o environment.o
arm-none-eabi-size environment.o
arm-none-eabi-nm -u environment.o
