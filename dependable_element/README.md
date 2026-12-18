# Dependable element prototype: baselibs / bitmanipulation

Uses the `*_spn` macros of rules_score that read requirements from Sphinx-Needs
([tooling#586](https://github.com/eclipse-score/tooling/pull/586), released in
score_tooling 3.2.1).

Proof of concept for using the rules_score `dependable_element` of
[score_tooling](https://github.com/eclipse-score/tooling) with requirements written as
Sphinx-Needs in score_docs_as_code. This prototype covers **requirements traceability
only**; the safety analysis (FMEA, fault trees) and the return of test cases to the
documentation are out of scope.

## Data flow

```mermaid
flowchart LR
  classDef src fill:#FFF2CC,stroke:#B7950B,color:#000000
  classDef gen fill:#E8E8E8,stroke:#777,stroke-dasharray: 4 3,color:#000000
  classDef rs fill:#D5E8D4,stroke:#82B366,color:#000000
  classDef chk fill:#F8CECC,stroke:#B85450,color:#000000

  PLAT["@score_platform<br/>needs.json (stkh_req, feat_req)"]:::gen
  DOCS["//:needs_json_file<br/>needs.json (comp_req)"]:::gen
  PUML["PlantUML<br/>architecture, public API,<br/>unit design"]:::src
  CPP["C++ code + gtest<br/>(lobster-tracing)"]:::src

  ASR["assumed_system_requirements_spn"]:::rs
  FR["feature_requirements_spn<br/>feat_id = feat__baselibs"]:::rs
  CR["component_requirements_spn<br/>comp_id = comp__baselibs_bit_manipulation"]:::rs
  DE["dependable_element baselibs<br/>component, units, architecture"]:::rs
  LOB["LOBSTER<br/>traceability report"]:::chk
  VAL["Validators<br/>design ↔ code ↔ Bazel"]:::chk

  PLAT --> ASR --> FR
  PLAT --> FR --> DE
  DOCS --> CR --> DE
  PUML --> DE
  CPP --> DE
  DE --> LOB
  DE --> VAL
```

* `feature_requirements_spn` / `component_requirements_spn` convert the `feat_req` /
  `comp_req` needs whose `satisfied_by` names `feat__baselibs` /
  `comp__baselibs_bit_manipulation` into LOBSTER items, like `lobster-trlc` does for TRLC.
* `derived_from` links become traces (`feat_req` → `stkh_req`, `comp_req` → `feat_req`);
  `covers` links are not traced. `assumed_system_requirements_spn` provides the `stkh_req`
  targets of the feature requirements (`deps`).
* The gtest cases call `RecordProperty("lobster-tracing", "<comp_req id>")`.
* `dependability_analysis = []` and `maturity = "development"`: traceability gaps are
  reported as warnings.

## Build

```bash
bazel build //dependable_element:baselibs_index
```

## Known gaps

* `assumed_system_requirements_spn` has no `satisfied_by` filter: all platform `stkh_req`
  become ASRs of the element, most of them are reported as not covered (warning).
* Source locations in the LOBSTER report use the mounted docnames of `//:docs`
  (`docs/baselibs/components/...`), not the source paths under `score/`.
* The interfaces are maintained twice: `real_arc_int(_op)` in `architecture/index.rst` and
  `public_api.puml`. The `comp_arc_sta` holding `public_api.puml` links the operations via
  `uses`, but nothing checks that they match the diagram.
