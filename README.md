# Image Filters on a RISC-V FPGA Board

**Bare-metal C program that applies convolution image filters on the DTEK-V board (RISC-V soft-core on an FPGA), controlled with the board's switches and buttons.**

| Original | Edge detection | Ridge detection | Sharpen | Gaussian blur 5×5 |
|:---:|:---:|:---:|:---:|:---:|
| ![](docs/examples/original.png) | ![](docs/examples/edge_detect.png) | ![](docs/examples/ridge_detect.png) | ![](docs/examples/sharpen.png) | ![](docs/examples/gaussian_blur_5x5.png) |

<sub>Examples made with the same kernels as the program, applied to the test image `images/kth.ppm` (100×100) and upscaled for display.</sub>

Mini project in the course **IS1200 Computer Hardware Engineering** at KTH (autumn 2025), by Lukas Andersson and Alexander Tashkinov.

## What it does

1. An image in binary **PPM (P6)** format is uploaded into the board's memory over JTAG.
2. The user picks a filter with the **switches** and starts processing with **KEY1**. The 7-segment displays greet with `HELLO` and then show progress in percent.
3. The program runs a **2D convolution** over every pixel with the selected kernel. Two filters can be chained in one run.
4. The result is written back to memory as a new PPM image and downloaded to the computer.

No operating system or standard library is used. All I/O goes through memory-mapped hardware registers (switches, buttons, 7-segment displays, JTAG UART).

### Filters

| Switches 0–2 (first filter) / 7–9 (second filter) | Kernel |
|:---:|---|
| 0 | Identity |
| 1 | Ridge detection (3×3) |
| 2 | Edge detection (3×3) |
| 3 | Sharpen (3×3) |
| 4 | Box blur (3×3) |
| 5 | Gaussian blur (3×3) |
| 6 | Gaussian blur (5×5) |
| 7 | Unsharp masking (5×5) |

Turn on **switch 5** to apply a second filter after the first one.

Edges are handled with the *crop* strategy: pixels where the kernel would go outside the image are skipped, so an `m×n` image filtered with a `k×k` kernel becomes `(m−k+1)×(n−k+1)`. See [`docs/project-description.pdf`](docs/project-description.pdf).

## My contribution

- **Image output:** writing the processed image back to memory as a valid PPM file (header + pixel data), and calculating the output size needed for the download
- **Hardware user interface:** reading switches, edge detection and debouncing of the start button, and driving the 7-segment displays (`HELLO`, clearing)

Lukas Andersson wrote the PPM parsing, the kernel definitions and the convolution. Startup code, linker script and the `dtekv-lib` helpers are course-provided (see `COPYING`).

## Build and run

Requires the RISC-V toolchain (`riscv32-unknown-elf-gcc`) and the DTEK-V tools (`jtagd`, `dtekv-upload`, `dtekv-run`, `dtekv-download`).

```bash
# upload the image, build and run
jtagd --user-start && dtekv-upload ./images/kth.ppm 0x2000000 && make && dtekv-run main.bin

# when the program prints "New size: N", download the result
dtekv-download ./output.ppm 0x2000000 N
```

## Project structure

```
labmain.c          # the image processing program
dtekv-lib.c/.h     # JTAG UART print helpers (course-provided)
boot.S, hex2asc.S  # startup and helper assembly (course-provided)
dtekv-script.lds   # linker script
softfloat.a        # software floating point (the CPU has no FPU)
images/            # test images (PPM)
docs/              # project description and example outputs
```
