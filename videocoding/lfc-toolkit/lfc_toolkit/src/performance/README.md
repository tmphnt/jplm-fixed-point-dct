# Performance Analysis Documentation

This document explains how to generate the execution time and memory plots and tables, speedup plots and tables, or both using the provided scripts.

---

## 1. Generating Execution Time and Memory Plots and Tables

To generate the execution time plots from the log files of the executions, use the following command:

```sh
python3 measure_time_and_memory.py ${path to configuration.json file}
```

Replace `${path to configuration.json file}` with the path to your configuration file.

---

## 2. Generating Speedup Plots

To generate the speedup plots, use the following command:

```sh
python3 speedup_performance.py ${path to configuration.json file}
```

---

## 3. Generating Both Execution Time and Speedup Plots

To generate both execution time and speedup plots in a single step, use the `execute_all.py` script:

```sh
python3 execute_all.py ${path to configuration.json file}
```

This script will:
1. Generate the execution time and memory plots and tables.
2. Generate the speedup plots and tables.

---

## Notes

- Ensure that the configuration file is properly set up with the required paths and settings.
- For additional details about the configuration file format, refer to the project documentation.