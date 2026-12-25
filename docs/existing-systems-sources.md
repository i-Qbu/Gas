# Existing-systems comparison: source list

Companion to `docs/existing-systems-comparison.md`.
Each entry is a primary source used for that note: paper, spec, manual, or official documentation.
`id` values are stable keys for the note. `kind` is one of: spec, manual, paper, official-docs, official-repo.

```yaml
sources:
  - id: posix-2017-defs
    title: "The Open Group Base Specifications Issue 7, 2018 edition — Definitions (XBD §3)"
    authors_or_org: "IEEE and The Open Group"
    year: 2018
    kind: spec
    identifier: "IEEE Std 1003.1-2017"
    url: "https://pubs.opengroup.org/onlinepubs/9699919799/basedefs/V1_chap03.html"
    used_for: "process, live process, address space, thread, process ID"

  - id: posix-2017-fork
    title: "fork — create a new process"
    authors_or_org: "IEEE and The Open Group"
    year: 2018
    kind: spec
    identifier: "POSIX.1-2017 fork()"
    url: "https://pubs.opengroup.org/onlinepubs/9699919799/functions/fork.html"
    used_for: "fork semantics, MAP_PRIVATE after fork, shared open file descriptions"

  - id: posix-2017-mmap
    title: "mmap — map pages of memory"
    authors_or_org: "IEEE and The Open Group"
    year: 2018
    kind: spec
    identifier: "POSIX.1-2017 mmap()"
    url: "https://pubs.opengroup.org/onlinepubs/9699919799/functions/mmap.html"
    used_for: "address space mapping, MAP_SHARED vs MAP_PRIVATE"

  - id: linux-fork2
    title: "fork(2) — Linux manual page"
    authors_or_org: "Michael Kerrisk and the Linux man-pages project"
    year: 2026
    kind: manual
    identifier: "man-pages 6.20, 2026-06-05"
    url: "https://man7.org/linux/man-pages/man2/fork.2.html"
    used_for: "Linux copy-on-write implementation of fork"

  - id: intel-sdm-v3a
    title: "Intel 64 and IA-32 Architectures Software Developer's Manual, Volume 3A: System Programming Guide, Part 1"
    authors_or_org: "Intel Corporation"
    year: 2026
    kind: manual
    identifier: "Intel SDM Volume 3A, Chapter 3 Memory Management"
    url: "https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html"
    used_for: "segmentation, paging, isolation of address spaces"

  - id: ritchie-thompson-1974
    title: "The UNIX Time-Sharing System"
    authors_or_org: "Dennis M. Ritchie and Ken Thompson"
    year: 1974
    kind: paper
    identifier: "DOI:10.1145/361011.361061"
    url: "https://doi.org/10.1145/361011.361061"
    used_for: "historical process and I/O model of UNIX"

  - id: criu-main
    title: "CRIU Main Page"
    authors_or_org: "CRIU project"
    year: 2026
    kind: official-docs
    identifier: "criu.org Main_Page, release 4.3.1"
    url: "https://criu.org/Main_Page"
    used_for: "Linux process and container checkpoint/restore purpose"

  - id: criu-checkpoint-restore
    title: "Checkpoint/Restore"
    authors_or_org: "CRIU project"
    year: 2017
    kind: official-docs
    identifier: "criu.org Checkpoint/Restore"
    url: "https://criu.org/Checkpoint/Restore"
    used_for: "dump via /proc and ptrace; restore by reconstructing the process tree"

  - id: criu-cannot
    title: "What cannot be checkpointed"
    authors_or_org: "CRIU project"
    year: 2022
    kind: official-docs
    identifier: "criu.org What_cannot_be_checkpointed"
    url: "https://www.criu.org/What_cannot_be_checkpointed"
    used_for: "devices, debugger, unsupported sockets, real X server"

  - id: criu-can-change
    title: "What can change after C/R"
    authors_or_org: "CRIU project"
    year: 2026
    kind: official-docs
    identifier: "criu.org What_can_change_after_C/R"
    url: "https://criu.org/What_can_change_after_C/R"
    used_for: "namespace IDs, socket inode, start time, vDSO may change"

  - id: criu-advanced
    title: "Advanced usage"
    authors_or_org: "CRIU project"
    year: 2026
    kind: official-docs
    identifier: "criu.org Advanced_usage"
    url: "https://criu.org/Advanced_usage"
    used_for: "leave-running inconsistency with files and TCP"

  - id: blcr-2006
    title: "Berkeley Lab Checkpoint/Restart (BLCR) for Linux Clusters"
    authors_or_org: "Paul H. Hargrove and Jason C. Duell"
    year: 2006
    kind: paper
    identifier: "DOI:10.1088/1742-6596/46/1/067"
    url: "https://doi.org/10.1088/1742-6596/46/1/067"
    used_for: "system-level vs application-level checkpoint; HPC Linux clusters"

  - id: elnozahy-2002
    title: "A Survey of Rollback-Recovery Protocols in Message-Passing Systems"
    authors_or_org: "E. N. Elnozahy, Lorenzo Alvisi, Yi-Min Wang, and David B. Johnson"
    year: 2002
    kind: paper
    identifier: "DOI:10.1145/568522.568525"
    url: "https://doi.org/10.1145/568522.568525"
    used_for: "checkpoint vs log rollback-recovery; consistent recovery"
    note: "survey; used for taxonomy, not as a substitute for CRIU/BLCR/POSIX"

  - id: rr-atc17
    title: "Engineering Record And Replay For Deployability"
    authors_or_org: "Robert O'Callahan, Chris Jones, Nathan Froyd, Kyle Huey, Albert Noll, and Nimrod Partush"
    year: 2017
    kind: paper
    identifier: "USENIX ATC 2017"
    url: "https://www.usenix.org/conference/atc17/technical-sessions/presentation/ocallahan"
    used_for: "deterministic replay boundary; recorded nondeterminism"

  - id: hewitt-1973
    title: "A Universal Modular ACTOR Formalism for Artificial Intelligence"
    authors_or_org: "Carl Hewitt, Peter Bishop, and Richard Steiger"
    year: 1973
    kind: paper
    identifier: "IJCAI-73, pp. 235-244"
    url: "https://www.ijcai.org/Proceedings/73/Papers/027B.pdf"
    used_for: "actor and message-passing model"

  - id: agha-1986
    title: "Actors: A Model of Concurrent Computation in Distributed Systems"
    authors_or_org: "Gul Agha"
    year: 1986
    kind: paper
    identifier: "DOI:10.7551/mitpress/1086.001.0001"
    url: "https://direct.mit.edu/books/monograph/4794/ActorsA-Model-of-Concurrent-Computation-in"
    used_for: "formal actor model"

  - id: shapiro-crdt-2011
    title: "Conflict-free Replicated Data Types"
    authors_or_org: "Marc Shapiro, Nuno Preguiça, Carlos Baquero, and Marek Zawirski"
    year: 2011
    kind: paper
    identifier: "INRIA RR-7687; HAL inria-00609399"
    url: "https://inria.hal.science/inria-00609399"
    used_for: "SEC, CvRDT/CmRDT, merge as join"

  - id: lamport-1978
    title: "Time, Clocks, and the Ordering of Events in a Distributed System"
    authors_or_org: "Leslie Lamport"
    year: 1978
    kind: paper
    identifier: "DOI:10.1145/359545.359563"
    url: "https://doi.org/10.1145/359545.359563"
    used_for: "process as totally ordered events; happened-before"

  - id: lamport-paxos-2001
    title: "Paxos Made Simple"
    authors_or_org: "Leslie Lamport"
    year: 2001
    kind: paper
    identifier: "ACM SIGACT News 32(4)"
    url: "https://lamport.azurewebsites.net/pubs/paxos-simple.pdf"
    used_for: "consensus safety properties"

  - id: raft-2014
    title: "In Search of an Understandable Consensus Algorithm"
    authors_or_org: "Diego Ongaro and John Ousterhout"
    year: 2014
    kind: paper
    identifier: "USENIX ATC 2014"
    url: "https://www.usenix.org/conference/atc14/technical-sessions/presentation/ongaro"
    used_for: "replicated log consensus"

  - id: schneider-1990
    title: "Implementing Fault-Tolerant Services Using the State Machine Approach: A Tutorial"
    authors_or_org: "Fred B. Schneider"
    year: 1990
    kind: paper
    identifier: "DOI:10.1145/98163.98167"
    url: "https://doi.org/10.1145/98163.98167"
    used_for: "replica coordination: agreement and order"

  - id: flp-1985
    title: "Impossibility of Distributed Consensus with One Faulty Process"
    authors_or_org: "Michael J. Fischer, Nancy A. Lynch, and Michael S. Paterson"
    year: 1985
    kind: paper
    identifier: "DOI:10.1145/3149.214121"
    url: "https://doi.org/10.1145/3149.214121"
    used_for: "asynchronous consensus may fail to terminate"

  - id: gray-leases-1989
    title: "Leases: An Efficient Fault-Tolerant Mechanism for Distributed File Cache Consistency"
    authors_or_org: "Cary G. Gray and David R. Cheriton"
    year: 1989
    kind: paper
    identifier: "DOI:10.1145/74851.74870"
    url: "https://doi.org/10.1145/74851.74870"
    used_for: "time-bounded rights"

  - id: chubby-2006
    title: "The Chubby Lock Service for Loosely-Coupled Distributed Systems"
    authors_or_org: "Mike Burrows"
    year: 2006
    kind: paper
    identifier: "OSDI 2006"
    url: "https://www.usenix.org/legacy/event/osdi06/tech/full_papers/burrows/burrows.pdf"
    used_for: "master lease and session lease"

  - id: sprite-1991
    title: "Transparent Process Migration: Design Alternatives and the Sprite Implementation"
    authors_or_org: "Fred Douglis and John Ousterhout"
    year: 1991
    kind: paper
    identifier: "DOI:10.1002/spe.4380210802"
    url: "https://doi.org/10.1002/spe.4380210802"
    used_for: "same-architecture process migration; residual dependencies; home machine"

  - id: v-system-1985
    title: "Preemptable Remote Execution Facilities for the V-System"
    authors_or_org: "Marvin M. Theimer, Keith A. Lantz, and David R. Cheriton"
    year: 1985
    kind: paper
    identifier: "DOI:10.1145/323627.323629"
    url: "https://doi.org/10.1145/323627.323629"
    used_for: "residual host dependencies"

  - id: mosix-1989
    title: "MOSIX: An Integrated Multiprocessor UNIX"
    authors_or_org: "Amnon Barak and Richard Wheeler"
    year: 1989
    kind: paper
    identifier: "USENIX Winter 1989, pp. 101-112"
    url: "https://www.cs.huji.ac.il/w~amnon/pub.html"
    used_for: "single-system image and process migration"

  - id: mosix-1993
    title: "The MOSIX Distributed Operating System: Load Balancing for UNIX"
    authors_or_org: "Amnon Barak, Shai Guday, and Richard G. Wheeler"
    year: 1993
    kind: paper
    identifier: "DOI:10.1007/3-540-56663-5"
    url: "https://doi.org/10.1007/3-540-56663-5"
    used_for: "MOSIX SSI, transparency, migration"

  - id: dennis-vanhorn-1966
    title: "Programming Semantics for Multiprogrammed Computations"
    authors_or_org: "Jack B. Dennis and Earl C. Van Horn"
    year: 1966
    kind: paper
    identifier: "DOI:10.1145/365230.365252"
    url: "https://doi.org/10.1145/365230.365252"
    used_for: "C-list, sphere of protection, capabilities"

  - id: saltzer-schroeder-1975
    title: "The Protection of Information in Computer Systems"
    authors_or_org: "Jerome H. Saltzer and Michael D. Schroeder"
    year: 1975
    kind: paper
    identifier: "Proceedings of the IEEE 63(9):1278-1308"
    url: "https://web.mit.edu/saltzer/www/publications/protection/"
    used_for: "capability as unforgeable ticket"

  - id: miller-capmyths-2003
    title: "Capability Myths Demolished"
    authors_or_org: "Mark S. Miller, Ka-Ping Yee, and Jonathan Shapiro"
    year: 2003
    kind: paper
    identifier: "SRL2003-02"
    url: "https://srl.cs.jhu.edu/pubs/SRL2003-02.pdf"
    used_for: "object-capability properties; POSIX capabilities distinguished"

  - id: popek-goldberg-1974
    title: "Formal Requirements for Virtualizable Third Generation Architectures"
    authors_or_org: "Gerald J. Popek and Robert P. Goldberg"
    year: 1974
    kind: paper
    identifier: "DOI:10.1145/361011.361073"
    url: "https://doi.org/10.1145/361011.361073"
    used_for: "VM as efficient isolated duplicate; VMM properties"

  - id: clark-live-migration-2005
    title: "Live Migration of Virtual Machines"
    authors_or_org: "Christopher Clark, Keir Fraser, Steven Hand, Jakob Gorm Hansen, Eric Jul, Christian Limpach, Ian Pratt, and Andrew Warfield"
    year: 2005
    kind: paper
    identifier: "NSDI 2005"
    url: "https://www.usenix.org/conference/nsdi-05/live-migration-virtual-machines"
    used_for: "pre-copy live migration of OS instances; LAN scope"

  - id: qemu-migration
    title: "Migration framework"
    authors_or_org: "QEMU Project"
    year: 2026
    kind: official-docs
    identifier: "qemu.org devel/migration/main.html"
    url: "https://www.qemu.org/docs/master/devel/migration/main.html"
    used_for: "save/restore requires matching guest configuration; live migration pause"

  - id: qemu-compat
    title: "Backwards compatibility"
    authors_or_org: "QEMU Project"
    year: 2026
    kind: official-docs
    identifier: "qemu.org devel/migration/compatibility.html"
    url: "https://www.qemu.org/docs/master/devel/migration/compatibility.html"
    used_for: "same machine type required for migration"

  - id: qemu-cpu-models
    title: "QEMU / KVM CPU model configuration"
    authors_or_org: "QEMU Project"
    year: 2026
    kind: official-docs
    identifier: "qemu.org system/qemu-cpu-models.html"
    url: "https://www.qemu.org/docs/master/system/qemu-cpu-models.html"
    used_for: "live migration needs a compatible CPU model across hosts"

  - id: oci-runtime
    title: "Open Container Initiative Runtime Specification"
    authors_or_org: "Open Container Initiative"
    year: 2026
    kind: spec
    identifier: "opencontainers/runtime-spec runtime.md"
    url: "https://github.com/opencontainers/runtime-spec/blob/main/runtime.md"
    used_for: "container id unique on a host, not across hosts; core operations exclude checkpoint"

  - id: runc-checkpoint
    title: "runc-checkpoint(8)"
    authors_or_org: "opencontainers/runc"
    year: 2026
    kind: official-repo
    identifier: "man/runc-checkpoint.8.md"
    url: "https://github.com/opencontainers/runc/blob/main/man/runc-checkpoint.8.md"
    used_for: "container checkpoint via CRIU"

  - id: runc-restore
    title: "runc-restore(8)"
    authors_or_org: "opencontainers/runc"
    year: 2026
    kind: official-repo
    identifier: "man/runc-restore.8.md"
    url: "https://github.com/opencontainers/runc/blob/main/man/runc-restore.8.md"
    used_for: "container restore from CRIU images"

  - id: temporal-durable
    title: "What is Durable Execution?"
    authors_or_org: "Temporal Technologies"
    year: 2026
    kind: official-docs
    identifier: "docs.temporal.io/durable-execution"
    url: "https://docs.temporal.io/durable-execution"
    used_for: "event history replay after worker failure"

  - id: temporal-workflows
    title: "Temporal Workflow"
    authors_or_org: "Temporal Technologies"
    year: 2026
    kind: official-docs
    identifier: "docs.temporal.io/workflows"
    url: "https://docs.temporal.io/workflows"
    used_for: "replay determinism; Activities for external effects including LLM invocations"

  - id: temporal-events
    title: "Events and Event History"
    authors_or_org: "Temporal Technologies"
    year: 2026
    kind: official-docs
    identifier: "docs.temporal.io/workflow-execution/event"
    url: "https://docs.temporal.io/workflow-execution/event"
    used_for: "append-only history; event count limits"

  - id: memgpt-2023
    title: "MemGPT: Towards LLMs as Operating Systems"
    authors_or_org: "Charles Packer, Sarah Wooders, Kevin Lin, Vivian Fang, Shishir G. Patil, Ion Stoica, and Joseph E. Gonzalez"
    year: 2023
    kind: paper
    identifier: "arXiv:2310.08560"
    url: "https://arxiv.org/abs/2310.08560"
    used_for: "high-level memory hierarchy only; no weight or KV-cache portability claim"

  - id: generative-agents-2023
    title: "Generative Agents: Interactive Simulacra of Human Behavior"
    authors_or_org: "Joon Sung Park, Joseph C. O'Brien, Carrie J. Cai, Meredith Ringel Morris, Percy Liang, and Michael S. Bernstein"
    year: 2023
    kind: paper
    identifier: "arXiv:2304.03442; DOI:10.1145/3586183.3606763"
    url: "https://arxiv.org/abs/2304.03442"
    used_for: "memory stream architecture only"
```
