# Vendored MIR

The C front end (`c2mir`) and the parts of MIR it needs, for parsing C in Ccoup.

- Source: https://github.com/MysticalUnicat/mir (fork of vnmakarov/mir)
- Commit: `03441375660a08c51bd75d0b4d99968cd0d33d16` ("deplist api", not pushed
  when vendored)
- Left out: the JIT (`mir-gen*`), tools, tests, benchmarks and docs.

The files were first committed unmodified, in `third_party/mir`. To see Ccoup's
changes, run `git diff 70c45a9:third_party/mir HEAD:src/unmanaged/mir`.
