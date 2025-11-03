# Hdns-Benchmark

<img src="Hdns-Benchmark-pic1.png" width="500">

## Overview
**Hdns-Benchmark** is a high-performance DNS benchmarking tool written in C. It measures the query-per-second (QPS) performance of DNS resolvers by generating high-volume UDP traffic using multi-threading and core affinity.

It provides two benchmarking versions:
- **V1:** Basic fixed-domain DNS query generator.
- **V2:** Advanced random-domain generator (hybrid DNS domains).

The project also includes an automated installer script (`HdnsBenchmark.sh`) that sets up the environment and compiles both binaries.

---

## Features
- Multi-threaded UDP DNS query sender.
- Optimized using `sendmmsg()` for batching queries.
- CPU affinity per thread for even load distribution.
- Adaptive send buffer and socket reuse for performance.
- Random domain name generation (V2) using realistic base domains.
- Supports all common DNS query types (A, AAAA, PTR, MX, TXT, NS, CNAME, SOA).

---

## Repository Structure
```
HdnsBenchmark/
├── HdnsBenchmarkV1.c   # Basic version with static domain list
├── HdnsBenchmarkV2.c   # Advanced version with random domain generator
├── HdnsBenchmark.sh    # Build and setup script
```

---

## Installation
Run the installer script with root privileges:

```bash
# bash HdnsBenchmark.sh
```

The script will:
- Verify current directory (`/opt/Hdns-Benchmark`)
- Check for root privileges
- Verify supported OS (Ubuntu 24.04 LTS - noble)
- Install GCC if missing
- Compile both `V1` and `V2` binaries

After successful compilation:
```
/opt/Hdns-Benchmark/HdnsBenchmarkV1
/opt/Hdns-Benchmark/HdnsBenchmarkV2
```

---

## Usage
Run either version with the following syntax:

```bash
# ./HdnsBenchmarkV1 <server_ip> <threads> <duration_sec>
# ./HdnsBenchmarkV2 <server_ip> <threads> <duration_sec>
```

### Example:
```bash
# ./HdnsBenchmarkV2 192.168.1.1 16 10
```

This sends multi-threaded DNS queries to the target server (`192.168.1.1`) using **16 threads** for **10 seconds**.

---

## Output Example
```
[>] ---------------------------------------------------------------------------------- [<]
[>] Starting HdnsBenchmarkV2 to 192.168.1.1 with 16 threads for 10s...
[>] Threads            : 16
[>] Total queries sent : 2456320
[>] Avg rate           : 245632.00 query/sec
[>] ---------------------------------------------------------------------------------- [<]
```

---

## Difference Between Versions
| Feature | V1 | V2 |
|----------|----|----|
| Domain generation | Static predefined list | Random hybrid domains |
| Domain count | 8 | 100+ safe base domains |
| Query diversity | Medium | High |
| Realism of test | Basic | Production-like |
| Use case | Basic load testing | Enterprise-grade DNS stress test |

---

## Internal Logic
- Each thread runs an independent UDP socket bound to a core.
- DNS queries are constructed manually (header + QNAME section).
- Queries are grouped in batches of 64 per `sendmmsg()` call.
- Performance metrics are aggregated at the end of the run.

---

## Supported Query Types
| Type | Code | Description |
|------|------|-------------|
| A | 1 | IPv4 Address |
| AAAA | 28 | IPv6 Address |
| PTR | 12 | Reverse lookup |
| MX | 15 | Mail exchange |
| TXT | 16 | Text record |
| NS | 2 | Name server |
| CNAME | 5 | Canonical name |
| SOA | 6 | Start of authority |

---

## Disclaimer
This software is intended **solely for research and benchmarking purposes**.  
Do **not** use it against public servers or networks without proper authorization.  
The author and contributors assume **no liability** for misuse.

---

## License

The Hand Project is licensed under the GNU General Public License v3.0 (GPL‑3.0).

You are free to use, modify, and distribute this software, provided that:
- All redistributions must include the same license and attribution.
- Any derivative work must be released under GPL‑3.0 as well.
- There is no warranty; this software is provided “as is”.

For full license terms, see: [https://www.gnu.org/licenses/gpl-3.0.txt](https://www.gnu.org/licenses/gpl-3.0.txt)

---

## Author Notes
This script is part of the **Homayouni.info Infrastructure Toolkit**, a collection of deployment and observability automation utilities designed for reliability and minimal user intervention.

---

## Credits
- **Solution design & algorithms** – *Iman Homayouni*  
- **Documentation** – *ChatGPT (OpenAI)*  
© 2025 Homayouni.info
