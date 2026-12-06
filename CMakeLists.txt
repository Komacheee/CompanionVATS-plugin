# CompanionVATS.dll, the xNVSE plugin of the Companion VATS mod. Copyright (C) 2026 Komacheee
# SPDX-License-Identifier: GPL-3.0-or-later
#
# 32-bit only, like FalloutNV.exe. Build with build.cmd (x86 MSVC + Ninja).
cmake_minimum_required(VERSION 3.20)
project(CompanionVATS LANGUAGES C CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
	message(FATAL_ERROR "Build 32-bit (x86): FalloutNV.exe is a 32-bit program")
endif()

set(MINHOOK ${CMAKE_SOURCE_DIR}/third_party/minhook)
if(NOT EXISTS ${MINHOOK}/src/hook.c)
	message(FATAL_ERROR "MinHook is missing: run  git submodule update --init  (or clone with --recursive)")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# static runtime: no Visual C++ redistributable needed on players' machines
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(CompanionVATS SHARED
	src/main.cpp
	${MINHOOK}/src/buffer.c
	${MINHOOK}/src/hook.c
	${MINHOOK}/src/trampoline.c
	${MINHOOK}/src/hde/hde32.c
)
target_include_directories(CompanionVATS PRIVATE ${MINHOOK}/include)
target_compile_definitions(CompanionVATS PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(CompanionVATS PRIVATE /W3 /O2)
