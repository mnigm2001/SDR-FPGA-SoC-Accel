# Custom hardware milestones

The project includes three separate physical hardware milestones in addition to
software restoration, RTL/HLS acceleration, and interface demonstrations. All
three are planned. No PCB, component selection, fabrication, or physical
validation has been completed as part of this scope definition.

| Stage | Deliverable | Tracking |
| --- | --- | --- |
| E | Custom carrier/interface PCB around an existing FPGA/SoC module | [Milestone E](https://github.com/mnigm2001/SDR-FPGA-SoC-Accel/milestone/1), [issue #9](https://github.com/mnigm2001/SDR-FPGA-SoC-Accel/issues/9) |
| F | Custom RF front-end/receiver PCB with a defined processing boundary | [Milestone F](https://github.com/mnigm2001/SDR-FPGA-SoC-Accel/milestone/2), [issue #10](https://github.com/mnigm2001/SDR-FPGA-SoC-Accel/issues/10) |
| G | Custom processing PCB containing the FPGA/SoC device itself | [Milestone G](https://github.com/mnigm2001/SDR-FPGA-SoC-Accel/milestone/3), [issue #11](https://github.com/mnigm2001/SDR-FPGA-SoC-Accel/issues/11) |

## Sequencing and dependencies

E, F, and G are the intended implementation progression, with independent
completion evidence. Scope and interface studies can start before the full
receiver baseline is finished. Final receiver comparisons depend on the
reproducible software/hardware baseline tracked in #3 through #7.

Before moving a selected accelerator or interface to a custom PCB, prove that
path on an existing reference platform under Stages C/D. Completion of every
optional accelerator, full RDS, or the stretch PCIe demo is not a prerequisite.
The RF board can use an existing digitizer/processing platform; the processing
board can use generated samples or an existing RF source. Completing one custom
board does not require fabricating the other two.

## Shared design and release gates

Each milestone must pass these gates, with tasks split from its tracking issue
as decisions become concrete:

1. **Requirements and boundary freeze.** Define the useful application function,
   interfaces, sample format/rate, power budget, clock/reset ownership, mechanical
   constraints, prototype budget, equipment access, and numerical acceptance
   limits. Record selected parts and tool versions with the decision rationale.
2. **Design review.** Review schematic, layout, component/library provenance,
   BOM, electrical checks, routing constraints, test points, and manufacturing
   readiness. Resolve or document justified rule-check exceptions.
3. **Revisioned manufacturing release.** Publish the native sources and a release
   manifest tying the board revision to the source commit, BOM, fabrication and
   assembly files. Record assembly status and component substitutions.
4. **Physical bring-up.** Record power/clock/reset checks, programming or boot,
   interfaces, and milestone-specific measurements on an assembled prototype.
5. **System acceptance.** Run the agreed SDR workload, compare with the reference
   platform, and publish performance, observed errors, limitations, and changes
   needed for the next revision.

Numeric targets must be decided before fabrication and cannot be substituted
with unmeasured claims afterward. No delivery dates or component purchases are
committed by this scope document.

## E — Custom carrier/interface PCB

Reuse an existing FPGA/SoC module while owning its application-specific carrier.
Define the input supply and protection, required peripheral rails, reset/debug
access, host/RF/audio connections as selected, test points, and mechanical
integration. The module's actual power and I/O requirements govern the design.

Acceptance requires the five shared gates plus successful module operation,
power and reset behavior, and sustained operation of the selected SDR data and
control interfaces. The board must perform the frozen application function and
be demonstrated in the agreed receiver setup.

Open decisions: module, carrier function, connectors, interface transport,
power source, audio arrangement, CAD toolchain, prototype budget, and test limits.
No RF conversion circuitry or FPGA device-level board design is implied by
completion of this carrier milestone.

## F — Custom RF front-end/receiver PCB

Own a defined section of the analog/RF receive chain. The initial design review
must choose between an RF-conditioning board feeding an existing digitizer and
a receiver including tuning/downconversion/digitization. Name the design and
its acceptance scope accordingly; a conditioning board alone is not a complete
digitizing receiver.

Specify the receive band, input/output impedance, filtering, gain, dynamic-range
and noise requirements as applicable, power, and the boundary to the digitizer
or processing system. Record the sample format/rate where digital samples leave
the board. Choose the measurement setup and quantitative limits for that topology.

Acceptance requires the five shared gates plus controlled-input RF measurements,
power and output-interface checks, and reception or capture matching the agreed
scope on a validated processing platform. Compare against the baseline using
documented signal levels, settings, duration, and observed errors.

Open decisions: conditioning versus conversion boundary, topology, band and
performance limits, components, clocking, connector/impedance plan, measurement
equipment access, CAD toolchain, and prototype budget.

## G — Custom FPGA/SoC processing PCB

Own the board around the FPGA/SoC device itself: required rails, decoupling,
sequencing, clock/reset, configuration storage or boot, programming/debug,
selected I/O, and thermal/mechanical provisions. External memory is included
only when the selected architecture requires it.

Acceptance requires the five shared gates plus successful programming or boot,
verified support circuitry, memory/interface checks where applicable, and a
previously verified DSP accelerator running on the assembled custom board.
Compare output correctness, sustained throughput, and power/resource measurements
with the reference configuration. Record clock constraints and implementation
reports with the measured bitstream/build.

Open decisions: device/package, memory needs, configuration/boot strategy,
power/clock architecture, interface set, CAD toolchain, assembly/test capability,
prototype budget, and measurable performance limits.

## Source organization and verification evidence

[The hardware source guide](../hw/README.md) defines planned locations for native
PCB sources, shared libraries, manufacturing releases, RTL/HLS, constraints, and
firmware. Firmware/RTL must identify its compatible board revision and interface
contract. Generated tool work areas are excluded from version control.

Use the existing exact-reference FIR fixtures when the hardware boundary matches
that block. Freeze numeric representation and tolerance before adding fixed-point
or interface-specific vectors; do not reinterpret the existing float reference
silently. New board measurements must record revision, setup, input/capture
provenance, firmware/bitstream version, expected limits, duration, and results.
Software, FPGA simulation, and physical board validation remain separately
reported evidence.
