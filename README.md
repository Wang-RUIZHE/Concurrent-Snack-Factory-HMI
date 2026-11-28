# Concurrent Snack Factory & HMI

## Overview

An academic project developed for the Systems Programming course of the Master's Degree in Automation and Industrial Informatics at Universitat Politècnica de València (UPV), 2026–2027.

The project implements a concurrent food production simulation in C on Linux, covering extrusion, frying, seasoning, quality control and finished product output.

## Project Architecture

### Basic Version

Based on classroom exercises and course concepts, adapted to the final project requirements.

- 11 POSIX worker threads and 8 production stations.
- Producer–consumer architecture.
- FIFO circular buffers with a capacity of 10 products per station.
- Mutexes and condition variables for synchronization.
- Production periods and minimum processing times.
- Product classification and routing.
- Terminal-based production status inspection.

### Extended HMI Version

Developed incrementally with guidance and assistance from ChatGPT to improve system observability and usability.

- Real-time production flow visualization.
- Station occupancy monitoring and production parameter display.
- Buffer capacity and FIFO validation.
- Product count conservation checks.
- Production period measurements and product type distribution.
- Randomized corn product type generation.

## Technology Stack

| Technology | Purpose |
|---|---|
| C / Linux | Core simulation and runtime environment |
| POSIX Threads | Concurrent execution |
| Mutexes and condition variables | Shared resource protection and synchronization |
| Circular buffers / FIFO | Product storage and ordering |
| SDL2 / FreeType | Graphical HMI and text rendering |
| GCC | Compilation |
| Git / GitHub | Version control |

## Industrial Automation Perspective

The project explores how an HMI can transform complex concurrent software into an understandable production process. Visual monitoring helps engineers identify abnormal conditions and allows operators without programming experience to understand system status.

## System Validation

The extended version includes checks for buffer capacity, FIFO ordering, minimum processing times, product count conservation and production periods, together with product distribution statistics. These are software simulation checks, not certification or validation against physical industrial equipment.

## Repository Contents

- Basic version source code.
- Extended HMI version source code.
- Technical report in Spanish.
- Demonstration video.

## Future Improvements

- Online production parameter configuration.
- Industrial alarms and fault diagnostics.
- Production data logging and export.
- Graceful thread shutdown.
- OPC UA and MQTT integration.
- PLC and SCADA integration.

These are proposed improvements, not implemented features.

## Author

**Ruizhe Wang**  
Universitat Politècnica de València (UPV)  
Master's Degree in Automation and Industrial Informatics  
Academic Year 2026–2027

## Acknowledgments and AI Disclosure

The project draws on the Systems Programming course materials and classroom exercises. The HMI extension was developed step by step with ChatGPT assistance, including code development, interface design, feature implementation and debugging.

This project is intended for academic learning, technical exploration and engineering portfolio demonstration.
