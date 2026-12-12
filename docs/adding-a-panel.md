[← Back to the start page](../README.md)

# Adding a panel

[`panels.yaml`](../panels.yaml) is the single source of truth. Both language
bindings are generated from it:

```
panels.yaml ──▶ src/LB_Panels.h        (Arduino)
            └─▶ micropython/lb_panels.py
```

Add one entry, then:

```bash
python3 tools/gen_panels.py
```

No code changes. Never hand-edit the generated files — CI runs
`gen_panels.py --check` and fails the build if they are stale, which is what
keeps the C++ and Python tables from quietly disagreeing.
