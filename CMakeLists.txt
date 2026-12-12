# Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
#              José Eduardo Constantino Nordemann (NUSP 16877738)
cmake_minimum_required(VERSION 3.20)

project(trabalhoed3 C)

set(CMAKE_C_STANDARD 11)

include_directories(Headers)
file(GLOB FUNCIONALIDADES CONFIGURE_DEPENDS Source/funcionalidades/*.c)
file(GLOB AUXILIARES CONFIGURE_DEPENDS Source/auxiliares/*.c)

add_executable(trabalhoed3 main.c ${FUNCIONALIDADES} ${AUXILIARES})
