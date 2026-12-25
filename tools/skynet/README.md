# SKYNET reference material (vendored for SAPIE porting)

This folder contains reference material copied from
`Hackerprod/-SKYNET-Steam-Emulator` (MIT License) to guide/verify SAPIE's
Steam API compatibility work. It is **not** a runtime sidecar DLL; SAPIE ports
the relevant coverage into the shipped Goldberg-derived C++ DLL (`client/dll/`).

## Contents

- `specs/` — 247 Steamworks interface vtable spec files (one per interface
  version) copied from `SKYNET.Hook/specs/`. Used as an oracle for interface
  version coverage / vtable layout auditing and for porting missing versions
  into SAPIE's C++ implementation.

## Provenance / license

Source: https://github.com/Hackerprod/-SKYNET-Steam-Emulator  
Commit referenced at copy time: `61fe7bd` (local workspace snapshot).

Upstream license (MIT), reproduced below as required:

```
MIT License

Copyright (c) 2022 Hackerprod

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

SAPIE's client remains LGPLv3 (Goldberg fork). SKYNET-derived material ported
into SAPIE is attributed here and in commit/PR notes.
