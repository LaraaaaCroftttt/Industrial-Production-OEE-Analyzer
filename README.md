
# Industrial Production & OEE Analyzer | C Programming

## Project Overview

An independent C programming project designed to analyze manufacturing production performance using Overall Equipment Effectiveness (OEE).

The application processes simulated production data, calculates operational KPIs, compares machine and shift performance, and automatically generates structured analytical reports.

## Application Preview

![OEE Analyzer](Screenshot.png)

## Business Objectives

- Monitor equipment effectiveness and production efficiency.
- Identify machines with high downtime and low productivity.
- Compare manufacturing performance across shifts.
- Analyze production quality and rejected units.
- Support continuous improvement and Lean Manufacturing initiatives.

## Dataset

The simulated dataset contains 24 production records covering four machines, three shifts and two production days.

| Machine | Equipment |
|---|---|
| M01 | CNC machining station |
| M02 | Automated assembly station |
| M03 | Injection moulding machine |
| M04 | Packaging station |

## Key Performance Indicators

| KPI | Result |
|---|---:|
| Overall OEE | 80.39% |
| Equipment availability | 89.12% |
| Production performance | 93.24% |
| Quality - OEE factor | 96.74% |
| Quality - unit yield | 96.92% |
| Total units produced | 13,165 |
| Good units | 12,760 |
| Rejected units | 405 |
| Total downtime | 1,175 minutes |

## Machine Performance

| Machine | OEE | Downtime |
|---|---:|---:|
| M01 | 83.33% | 245 min |
| M02 | 71.42% | 470 min |
| M03 | 87.80% | 155 min |
| M04 | 79.00% | 305 min |

## Key Findings

- M03 achieved the highest OEE at 87.80%.
- M02 recorded the lowest OEE and accounted for 40% of total downtime.
- The morning shift achieved the highest OEE at 88.65%.
- The night shift accounted for approximately 49.4% of total downtime.

## Calculation Methodology

OEE combines availability, performance and quality.

- Availability = Run Time / Planned Production Time
- Performance = Ideal Cycle Time x Total Units / Run Time
- Quality = Good Units / Total Units (individual records)
- OEE = Availability x Performance x Quality

For aggregated results, OEE is calculated using fully productive time divided by total planned production time. The aggregated quality factor is weighted by ideal production time to account for different machine cycle times.

A 75% illustrative OEE threshold is used to flag machines for further review.

## Technical Features

- C structures and arrays
- Modular function-based programming
- CSV input processing
- Numerical input validation
- Machine and shift aggregation
- Automated KPI calculations
- CSV and text report generation
- Error handling

## How to Run

Compile the source code using GCC:

    gcc -std=c11 -Wall -Wextra main.c -o oee_analyzer.exe

Run on Windows PowerShell:

    .\oee_analyzer.exe

The application generates:

- oee_report.csv
- analysis_report.txt

## Tools

- C programming language
- GCC / MinGW compiler
- Windows PowerShell
- CSV
- GitHub

## Limitations

This educational project uses synthetic manufacturing data. It is not connected to actual production machinery and is not a real-time industrial control system.

## Author

Akshiti Patre

Business & Engineering
