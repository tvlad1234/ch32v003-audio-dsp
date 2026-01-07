all : flash

ADDITIONAL_C_FILES += iir.c

TARGET := audio_dsp

TARGET_MCU?=CH32V003
CH32FUN:=ch32fun/ch32fun
MINICHLINK?=$(CH32FUN)/../minichlink

include $(CH32FUN)/ch32fun.mk

flash : cv_flash
clean : cv_clean


