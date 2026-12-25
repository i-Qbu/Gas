# GAS project context

Status: research handoff received 2026-12-25. Hypotheses are unverified.

## Purpose

GAS (Generalized Agent System, working name) studies a computing and OS architecture for an AI existence mode the user calls Gas. Independent of Singul.

Human = Solid. Current AI = Liquid. Desired Gas: "beside me, and also wherever I want to use it."

Goals: same AI from any managed device, parallel activity on other devices, work movable to needed compute. Ideal: independent of a specific LLM, OS, device, or session.

## Research questions

- What is AIdentity, defined without presupposing human personality or consciousness?
- After execution subjects with the same past branch and accumulate different experience, how can information be shared and merged?
- May agent inference, experience, learning, and memory be identified with a conventional process?
- Across different CPUs, OSes, inference models, and devices, what must be saved and inherited for continuity of activity?
- Under what conditions do multiple activities function as one AIdentity?

Do not assume consciousness or personality exists, that internal state or weights are compatible across models, or that arbitrary process migration already works.

## Environment (do not assume unconfirmed hardware)

- G11 PLUS: Ryzen 5 3500U, RAM 16GB, SSD 512GB, 2-port LAN (purchase spec, machine unconfirmed). Primary experiment machine. First steps would be Windows boot, auth, hardware check. No OS wipe or network change without permission.
- Raspberry Pi: monitoring, recording, future other-architecture node. External SSD. Model and connection unconfirmed.
- Mac: development, operation, QEMU OS study.
- yukikaze: existing Forgejo, if source control is needed later.
- yamato: Singul validation in progress. Do not depend on it for early GAS experiments. Possible future heavy LLM node.
- Keep the production LAN under existing RTX1300. Experiment LAN only when needed, and separately.

This Project run has no access to those machines. GAS-001 must run without them, without external communication, and without an LLM.

## Two tracks

A. OS fundamentals: CPU, registers, stack, memory hierarchy, MMU, interrupts, context switch, processes, IPC, device abstraction, GPU/NUMA, distributed processing. Small C/C++/Assembly experiments in QEMU where needed.

B. Practical GAS prototype on existing Linux, mainly C/C++ and shell, testing execution state, memory, authority, and resource hypotheses. Do not wait for a custom OS. Reuse existing OSS and standard facilities where sufficient.

Run A and B in parallel and feed findings both ways. Do not build a large distributed OS or harness first.

## GAS-001: save, branch, resume of execution state

A small deterministic C++ program. No external communication, no LLM.

1. Save state at a defined processing point.
2. Resume the saved state as two separate processes A and B.
3. With the same input, results match an uninterrupted control run.
4. With different inputs, expected branch results, without either run corrupting the other's state.
5. Reject checkpoints taken under different inputs, and reject corrupted saved data.
6. Next: observe one running task from two operator terminals; switching terminals must not duplicate the work.

This is application-state save and reconstruction. Distinct from full live migration of an OS process and from migration of LLM thought itself.

Set success criteria before running. Keep logs, reproduction commands, failure cases, and measurements.

Do not treat mechanism or a giant design document as completion. Report experiment results and the next questions they raise.

## Roadmap (provisional; revise as each phase succeeds or fails)

- Phase 0: principles of OS and hardware
- Phase 1: minimal HAL and abstraction of execution state
- Phase 2: processes and scheduling
- Phase 3: AI execution state and memory management
- Phase 4: coordination, branching, resource allocation
- Phase 5: state movement and distributed execution across heterogeneous hosts
- Phase 6: conditions for AIdentity; inheritance and integration of experience
- Phase 7: GAS across multiple devices and interfaces

## Research rules

- Check existing files and rules first. Do not add an unnecessary harness.
- Hypothesis → control → minimal experiment → measurement → falsification → next hypothesis. Implementation completion or an AI self-report is not a pass.
- Independent investigation and implementation may run in parallel. Prevent shared-resource conflicts. Persist results per task.
- Do not stop unrelated work because a person has not replied or a model quota is limited. Save the resume point and the next task.
- Small Git commits. Research records keep hypothesis, experimental conditions, code version, results, limits, and the next decision.
- Explain the principle, the constraints of existing designs, and the GAS hypothesis clearly each time. Deepening the user's own technical understanding is also a result.
- Use only equipment, data, and functions explicitly permitted under the user's control. Authority, isolation, audit, and stop must not depend on an LLM's judgment. Do not casually share personal data or credentials.
- Extra billing, external publication, OS erase, hardware purchase, and privilege expansion require prior consultation.

## Related existing work (not GAS)

- Singul and singul-harness are separate. GAS must not depend on yamato during Singul validation.
- Educational OS study material exists as i-Qbu/mikanos. It is not the GAS repository.
