# Hardware sources and planned board milestones

This area currently contains planning documentation. Native designs will be
added when their requirements are frozen. The three separately tracked boards
are defined in [the custom hardware plan](../doc/custom-hardware.md).

| Planned location | Purpose |
| --- | --- |
| `pcb/carrier/` | Stage E carrier/interface PCB around an existing processing module |
| `pcb/rf-front-end/` | Stage F RF front-end/receiver PCB |
| `pcb/fpga-soc/` | Stage G PCB containing the FPGA/SoC device |
| `pcb/libraries/` | Shared symbols/footprints and their provenance |
| `rtl/`, `hls/` | Implemented DSP accelerators and wrappers |
| `constraints/` | Device pin, timing, clock, and board-specific constraints |
| `firmware/` | Implemented board control or boot/diagnostic support |
| `../dv/` | Implemented simulation testbenches and verification support |

These locations are a convention for future additions, not existing design
deliverables. CAD tools, parts, and hardware toolchains have not been selected.

Each board directory should contain the native design sources, a design README,
BOM and component/library provenance, and revision-specific bring-up records.
Use a `releases/<revision>/` directory or a linked immutable release artifact for
fabrication/assembly outputs, with a manifest identifying the source commit,
tool versions, board revision, and matching firmware/bitstream. Do not treat a
generated fabrication file as a substitute for the editable native design.

Keep temporary tool workspaces under `build/`, `generated/`, or `outputs/`.
Personal CAD state and lock files are ignored. Review release outputs explicitly
when adding them; the ignore rules permit common source formats and release
Gerber/drill files, and can be extended for the selected CAD tool.

Current CMake targets build software only. Hardware generation, programming,
electrical checks, and simulation commands will be documented as their
toolchains are introduced. Board completion requires the physical evidence in
the custom hardware plan; no schematics, PCB layouts, or measured prototypes
are present yet.
