/* Copyright (c) 2016 Armando Faz-Hernandez */
/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef _RANDOM_H_ /* _RANDOM_H_ */
#define _RANDOM_H_

#include <stdint.h>
void randomize();
void random_bytes(uint8_t *A, int length);

#endif /* _RANDOM_H_ */
