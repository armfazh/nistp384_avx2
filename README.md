# NIST P-384 AVX2 Implementation (`nistp384_avx2`)

[![DOI](https://img.shields.io/badge/DOI-10.5753%2Fsbseg.2016.19306-blue)](https://doi.org/10.5753/sbseg.2016.19306)

High-performance SIMD implementation of elliptic curve cryptography over the **NIST P-384** curve using **Intel AVX2** vector instructions.

This repository accompanies the research paper **"Speeding up Elliptic Curve Cryptography on the P-384 Curve"** by Armando Faz-Hernández and Julio López (SBSeg 2016).
If you use this code or reference its techniques in academic work, please cite the SBSeg 2016 paper:

```bibtex
@inproceedings{FazLopez_p384,
  author    = {Armando Faz-Hern{\'a}ndez and Julio L{\'o}pez},
  title     = {Speeding up Elliptic Curve Cryptography on the P-384 Curve},
  booktitle = {Anais do XVI Simp{\'o}sio Brasileiro em Seguran{\c{c}}a da Informa{\c{c}}{\~a}o e de Sistemas Computacionais (SBSeg 2016)},
  pages     = {170--183},
  year      = {2016},
  publisher = {Sociedade Brasileira de Computa{\c{c}}{\~a}o -- SBC},
  doi       = {10.5753/sbseg.2016.19306}
}
```

For details, [know more info](https://armfazh.github.io/publications/faz_sbseg2016/).

---

## Overview

The **P-384** elliptic curve is standardized by ANSI and NIST and operates over the prime field GF($p_{384}$), where:

$$p_{384} = 2^{384} - 2^{128} - 2^{96} + 2^{32} - 1$$

While widely used in cryptographic protocols, P-384 arithmetic is often slower than needed in standard implementations. This project explores 

* Vectorizing field and curve operations with AVX2 instructions, 
* Two-way complete addition formulas
* Faster tnan OpenSSL and BoringSSL
* Speedups on Skylake microarchitecture over OpenSSL for 
** ECDSA signatures ~15% faster 
** ECDH ~40% faster.

---

## Building & Running

> **Requirements:** An x86_64 processor supporting **AVX2** instructions, along with a C/C++ compiler toolchain, `make`, and `cmake`.

Clone the repository:

```bash
git clone [https://github.com/armfazh/nistp384_avx2.git](https://github.com/armfazh/nistp384_avx2.git)
cd nistp384_avx2

```

Build using `make` or `cmake` depending on your target configuration:

```bash
# Standard Make build
make

# Or CMake build
mkdir -p build && cd build
cmake ..
make

```

---

## Repository Structure

* `apps/` — Benchmarking utilities (such as point addition and point doubling benchmarks).
* `include/` — Public and internal header files.
* `src/` — Core C/C++ implementation of field and elliptic curve operations.
* `doc/` — Documentation and mathematical notes.
* `Makefile`, `common.mk`, `CMakeLists.txt` — Build system configuration.
* `get_omega.sh` — Helper script for selecting optimal $\omega$-NAF parameters.

---

## License

Licensed under BSD-3-clause. See the [LICENSE](./LICENSE) file in the repository for licensing details.