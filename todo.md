# Orchestrator AI - Project Roadmap

## Phase 1: Robust Input Layer
- [ ] **Universal JSON Parser**
    - [x] Basic parsing (Objects, Arrays, Strings, Numbers, Booleans, Null)
    - [ ] Handle escape sequences in strings (e.g., `\n`, `\"`, `\\`)
    - [ ] Support scientific notation in numbers (e.g., `1.2e10`)
    - [ ] Robust error reporting (Line/column numbers on failure)
    - [ ] Deep nesting support (Prevent stack overflow)
    - [ ] Unicode support (UTF-8)
- [ ] **Command Schema Validation**
    - [ ] Define internal command structure
    - [ ] Map JSON to internal C structs

## Phase 2: Security & Validation Layer
- [ ] **AI-Based Security Audit**
    - [ ] Integration point for "Security AI"
- [ ] **Heuristic Safety Checks**
    - [ ] Command allowlist/denylist
    - [ ] Resource limit checks
- [ ] **Pre-execution Simulation**
    - [ ] "Dry run" mode

## Phase 3: Execution Layer
- [ ] **Command Dispatcher**
- [ ] **Sandboxing/Virtualization**
    - [ ] `seccomp` syscall filtering
    - [ ] Namespacing / `chroot` environment
- [ ] **Result Capture** (stdout/stderr) and feedback loop to AI

## Phase 4: CLI & Integration
- [ ] Main orchestrator loop
- [ ] Configuration management
