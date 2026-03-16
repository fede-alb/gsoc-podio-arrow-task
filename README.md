# PODIO to Apache Arrow Converter

This repository contains my solution for the evaluation task: "Apache Arrow interface for PODIO", applying for the Google Summer of Code (GSoC) program.

## Overview

This tool is a C++ executable that reads a simulated ROOT file containing EDM4hep data (using `podio::ROOTReader`), extracts the `EventHeader` collection, and converts the data into a columnar format using Apache Arrow. The final output is serialized as a `.parquet` file.

The codebase strictly follows the EDM4hep YAML specifications, utilizing appropriate data types (e.g., `uint64_t` for event numbers and timestamps, and `double` for weights) to prevent precision loss.

## Prerequisites

This project is designed to be built and executed seamlessly inside the official EIC software environment ([eicweb/eic](https://hub.docker.com/r/eicweb/eic)), which provides all the necessary dependencies (PODIO, EDM4hep, Arrow, Parquet) via Spack.

## Build Instructions

1. **Enter the EIC environment:**
    Launch the EIC shell on your host machine:
    ``` bash
    ./eic-shell
    ```

2. **Configure CMake:**
    Inside the `eic-shell`, all the paths for `podio`, `edm4hep`, `Arrow` and `Parquet` should be automatically resolved:
    ``` bash
    mkdir build && cd build
    cmake ..
    ````

3. **Compile**
    ``` bash
    make
    ```
    This will generate the `converter` executable.

## Execution and Testing
To test the converter, you can download a sample simulation file via XRootD:
``` bash
xrdcp root://dtn-eic.jlab.org//volatile/eic/EPIC/FULL/26.02.0/epic_craterlake/DIS/NC/10x100/minQ2=1/pythia8NCDIS_10x100_minQ2=1_beamEffects_xAngle=-0.025_hiDiv_1.0000.edm4hep.root input.root
```
Run the converter:
``` bash
./converter input.root output.parquet
```
The resulting `output.parquet` correctly preserves the data fidelity, perfectly matching the original simulation data.

---

### Bonus Questions

- _Have you considered alternative schema’s for representation in Arrow?_
    Yes, I considered a few alternatives based on memory optimization and data access patterns:

    1. **Data Locality and Page Faults:** The current flat schema (separate columns for `eventNumber`, `runNumber`, etc.) is excellent for statistical analysis. By keeping identical data types in contiguous memory blocks, we minimize CPU cache misses and page faults during read-heavy operations.
    2. **Dictionary Encoding:** As an optimization to reduce memory footprint (similar to the concept of `std::set` or `std::map` in C++), we could use Arrow's native **Dictionary Encoding**. Since some fields may often contain repeated values across millions of events, Dictionary Encoding would store the unique values only once in a dictionary and use small integers as indices in the main array.

- _How would you go about supporting arbitrary PODIO Data Models?_
    To support arbitrary PODIO Data Models without writing manual conversion code for every single collection, we would need some sort of automated approach. I'm not sure how we could do this, but I think something with Python/C++ code generations.
